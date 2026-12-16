#include "monitor.h"
#include <QCoreApplication>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif
#include <QDateTime>
#include <QDir>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QSslSocket>
#include <QStandardPaths>

namespace {
QString codexPath()
{
    const QString configured = qEnvironmentVariable("MUSUME_CODEX_EXE");
    if (!configured.isEmpty())
        return QFileInfo(configured).isAbsolute() && QFileInfo(configured).isExecutable()
               ? configured : QString();
    const QDir dir(qEnvironmentVariable("LOCALAPPDATA") + "/OpenAI/Codex/bin");
    for (const auto &folder : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Time)) {
        const auto path = dir.filePath(folder + "/codex.exe");
        if (QFileInfo(path).isExecutable()) return path;
    }
    return QStandardPaths::findExecutable("codex.exe");
}

qint64 now() { return QDateTime::currentSecsSinceEpoch(); }
}

Monitor::Monitor(QObject *panel) : root(panel)
{
    cli.setStandardErrorFile(QProcess::nullDevice());
#ifdef Q_OS_WIN
    cli.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
        args->flags |= CREATE_NO_WINDOW;
    });
#endif
    for (auto *timer : {&timeout, &poll, &sitePoll}) timer->setSingleShot(true);
    connect(&poll, &QTimer::timeout, this, &Monitor::requestUsage);
    connect(&sitePoll, &QTimer::timeout, this, &Monitor::requestStatus);
    connect(&timeout, &QTimer::timeout, this, [this] { finishUsage(false); });
    connect(&cli, &QProcess::readyReadStandardOutput, this, &Monitor::receive);
    connect(&cli, &QProcess::errorOccurred, this, [this] { if (step) finishUsage(false); });
    connect(&cli, &QProcess::finished, this, [this] { if (step) finishUsage(false); });
    connect(&cli, &QProcess::started, this, [this] {
        const QJsonObject info{{"name","musume"},{"title","Musume"},{"version",QCoreApplication::applicationVersion()}};
        send({{"id",1},{"method","initialize"},{"params",QJsonObject{
            {"clientInfo",info},{"capabilities",QJsonObject{{"experimentalApi",true}}}}}});
    });
}

Monitor::~Monitor()
{
    step = 0;
    if (cli.state() != QProcess::NotRunning) {
        cli.closeWriteChannel();
        if (!cli.waitForFinished(500)) cli.kill();
    }
}

void Monitor::start()
{
#ifdef Q_OS_WIN
    // Use Windows' certificate store and TLS implementation on the desktop.
    QSslSocket::setActiveBackend("schannel");
#endif
    requestUsage();
    requestStatus();
}

void Monitor::send(const QJsonObject &request)
{
    cli.write(QJsonDocument(request).toJson(QJsonDocument::Compact) + '\n');
}

void Monitor::refresh()
{
    if (!step && now() - lastRead >= 5) requestUsage();
}

void Monitor::requestUsage()
{
    if (step || cli.state() != QProcess::NotRunning) return;
    poll.stop();
    lastRead = now();
    const auto exe = codexPath();
    pending.clear();
    step = 1;
    if (exe.isEmpty()) return finishUsage(false);
    timeout.start(25000);
    cli.start(exe, {"app-server","--listen","stdio://"});
}

void Monitor::receive()
{
    pending += cli.readAllStandardOutput();
    while (step) {
        const auto end = pending.indexOf('\n');
        if (end > 1024 * 1024 || (end < 0 && pending.size() > 1024 * 1024))
            return finishUsage(false);
        if (end < 0) return;
        const auto msg = QJsonDocument::fromJson(pending.first(end)).object();
        pending.remove(0, end+1);
        if (msg.value("id").toInt() != step || msg.contains("method")) continue;
        if (!msg.value("result").isObject()) return finishUsage(false);
        const auto result = msg.value("result").toObject();
        if (step == 1) {
            step = 2;
            send({{"method","initialized"},{"params",QJsonObject{}}});
            send({{"method","account/read"},{"id",2},{"params",QJsonObject{{"refreshToken",false}}}});
        } else if (step == 2) {
            account = result.value("account").toObject();
            if (account.value("type").toString() != "chatgpt") {
                previous.reset();
                root->setProperty("usageData", QVariantMap{});
                return finishUsage(false);
            }
            step = 3;
            send({{"method","account/rateLimits/read"},{"id",3}});
        } else {
            auto current = readUsage(result, account);
            if (!current) return finishUsage(false);
            const auto reward = previous ? compareUsage(*previous, *current) : Reward{};
            root->setProperty("usageData", current->display());
            if (reward.spent > 0)
                QMetaObject::invokeMethod(root, "showHit", Q_ARG(QVariant, reward.spent),
                                          Q_ARG(QVariant, reward.inCredits));
            if (reward.reset) QMetaObject::invokeMethod(root, "showReset");
            if (reward.coffee) QMetaObject::invokeMethod(root, "dropCoffee");
            previous = current;
            return finishUsage(true);
        }
    }
    pending.clear();
}

void Monitor::finishUsage(bool ok)
{
    step = 0;
    timeout.stop();
    account = {};
    pending.clear();
    if (cli.state() != QProcess::NotRunning) {
        cli.closeWriteChannel();
        QTimer::singleShot(1800, this, [this] {
            if (!step && cli.state() != QProcess::NotRunning) cli.kill();
        });
    }
    quotaReady = ok;
    root->setProperty("usageState", ok ? "online" : previous ? "stale" : "offline");
    failures = ok ? 0 : qMin(3, failures + 1);
    int seconds = 60 << failures;
    if (ok)
        for (auto &w : previous->windows)
            if (w.reset > now()) seconds = qMin(seconds, int(qBound(5LL, w.reset - now() + 1, 60LL)));
    poll.start(seconds * 1000);
}

void Monitor::requestStatus()
{
    QNetworkRequest req(QUrl("https://codex-resets.com/api/v1/status"));
    req.setRawHeader("Accept", "application/json");
    req.setRawHeader("User-Agent", "Musume/" + QCoreApplication::applicationVersion().toLatin1());
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    req.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    if (!etag.isEmpty()) req.setRawHeader("If-None-Match", etag);
    req.setTransferTimeout(15000);
    auto *reply = net.get(req);
    reply->setReadBufferSize(131073);
    connect(reply, &QNetworkReply::readyRead, this, [reply] {
        if (reply->bytesAvailable() > 131072) reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this,reply] {
        reply->deleteLater();
        const auto code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto obj = QJsonDocument::fromJson(reply->readAll()).object();
        const auto data = obj.value("data").toObject();
        siteReady = false;
        if (code == 200 && reply->error() == QNetworkReply::NoError &&
            data.contains("scheduled_reset") && data.contains("active_watch")) {
            etag = reply->rawHeader("ETag");
            root->setProperty("forecast", readForecast(obj, now()));
            const auto id = data.value("latest_reset").toObject().value("id").toString();
            if (!id.isEmpty()) {
                if (!latest.isEmpty() && id != latest) {
                    QMetaObject::invokeMethod(root, "showNews");
                    if (!step) poll.start(5000);
                }
                latest = id;
            }
            siteReady = true;
        } else if (code == 304 && !etag.isEmpty()) {
            siteReady = true;
        }
        if (siteReady) statusAt = now();
        else if (now() - statusAt > 300) {
            root->setProperty("forecast", QVariantMap{});
            etag.clear();
        }
        const auto retry = qBound(0, reply->rawHeader("Retry-After").toInt(), 86400);
        sitePoll.start(1000 * qMax(retry, siteReady ? 60 : 120));
    });
}
