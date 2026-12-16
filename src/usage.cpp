#include "usage.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <cmath>

static QString planLabel(QString name)
{
    name = name.toLower();
    if (name == "prolite" || name == "pro100") return "Pro100";
    if (name == "pro" || name == "pro200") return "Pro200";
    if (name == "promax") return "Pro Max";
    if (name.isEmpty() || name == "unknown") return "Codex";
    name[0] = name[0].toUpper();
    return name;
}

static WindowUsage readWindow(const QJsonObject &obj)
{
    const auto value = obj.value("usedPercent").toDouble(-1);
    if (value < 0 || value > 100)
        return {};
    return {obj.value("windowDurationMins").toInt(), value, obj.value("resetsAt").toInteger()};
}

std::optional<Reading> readUsage(const QJsonObject &result, const QJsonObject &account)
{
    auto bucket = result.value("rateLimitsByLimitId").toObject().value("codex").toObject();
    const auto single = result.value("rateLimits").toObject();
    if (bucket.isEmpty()) bucket = single;
    if (bucket.isEmpty()) return {};
    Reading r;
    const auto id = result.value("accountId").toString();
    const auto email = account.value("email").toString();
    if (!id.isEmpty() || !email.isEmpty()) {
        const QStringList scope{id, email, account.value("workspaceName").toString(),
                                bucket.value("limitId").toString()};
        r.scope = QCryptographicHash::hash(scope.join(QChar(0)).toUtf8(), QCryptographicHash::Sha256);
    }
    r.plan = planLabel(bucket.value("planType").toString(account.value("planType").toString()));
    r.windows[0] = readWindow(bucket.value("primary").toObject());
    r.windows[1] = readWindow(bucket.value("secondary").toObject());
    auto c = bucket.value("credits").toObject();
    if (c.isEmpty() && single.value("limitId").toString("codex") == "codex")
        c = single.value("credits").toObject();
    if (c.value("unlimited").toBool()) {
        r.credits = "Unlimited";
    } else {
        auto balance = c.value("balance").toVariant().toString().trimmed();
        bool ok = false;
        auto number = balance.toDouble(&ok);
        if (ok && std::isfinite(number) && balance.size() <= 32) r.credits = balance;
    }
    r.banked = result.value("rateLimitResetCredits").toObject().value("availableCount").toInt(-1);
    const auto allowed = result.value("ordinaryUsageAllowed");
    r.exhausted = allowed.isBool() ? !allowed.toBool()
        : (r.windows[0].used >= 100 || r.windows[1].used >= 100 ||
           bucket.value("rateLimitReachedType").toString() == "rate_limit_reached");
    if (!r.exhausted && r.windows[0].used < 0 && r.windows[1].used < 0)
        return {};
    return r;
}

QVariantMap Reading::display() const
{
    QVariantList rows;
    for (auto &w : windows) {
        if (w.used < 0) continue;
        QString title;
        if (w.minutes > 0) {
            if (w.minutes % 1440 == 0) title = QString::number(w.minutes / 1440) + "d";
            else if (w.minutes % 60 == 0) title = QString::number(w.minutes / 60) + "h";
            else title = QString::number(w.minutes) + "m";
        }
        rows << QVariantMap{{"label", title}, {"value", QString::number(100 - w.used, 'g', 5) + "%"}};
    }
    return {{"plan", plan}, {"rows", rows}, {"exhausted", exhausted},
            {"empty", exhausted && !credits.isEmpty() && credits != "Unlimited" && credits.toDouble() <= 0.005},
            {"credits", credits.isEmpty() ? QStringLiteral("--") : credits}, {"banked", banked}};
}

Reward compareUsage(const Reading &old, const Reading &current)
{
    Reward reward;
    if (old.scope.isEmpty() || old.scope != current.scope || old.plan != current.plan)
        return reward;
    bool a = false, b = false;
    const double before = old.credits.toDouble(&a);
    const double after = current.credits.toDouble(&b);
    reward.coffee = a && b && after > before;
    reward.reset = old.banked >= 0 && current.banked > old.banked;
    if (old.exhausted && current.exhausted && a && b && before > after) {
        reward.inCredits = true;
        reward.spent = before - after;
    }
    for (int i = 0; i < 2; ++i) {
        const auto &p = old.windows[i], &q = current.windows[i];
        if (p.minutes != q.minutes || p.used < 0 || q.used < 0)
            continue;
        // The same request can advance both windows. Prefer the first that moved
        // within the same period and never count a rollover as a charge.
        if (!old.exhausted && !reward.spent && q.used > p.used && p.reset == q.reset)
            reward.spent = q.used - p.used;
        if (q.used >= p.used) continue;
        if (q.used == 0 || (p.reset > 0 && q.reset > p.reset))
            reward.reset = true;
        else
            reward.coffee = true;
    }
    return reward;
}

QVariantMap readForecast(const QJsonObject &result, qint64 now)
{
    const auto data = result.value("data").toObject();
    const auto scheduled = data.value("scheduled_reset").toObject();
    const auto watch = data.value("active_watch").toObject();
    auto epoch = [](const QJsonValue &v) {
        auto t = QDateTime::fromString(v.toString(), Qt::ISODate);
        return t.isValid() ? t.toSecsSinceEpoch() : qint64(0);
    };
    if (scheduled.value("status").toString() == "scheduled") {
        const auto at = epoch(scheduled.value("scheduled_for"));
        return {{"kind", "scheduled"}, {"until", at}};
    }
    const auto end = epoch(watch.value("expires_at"));
    if (end > now)
        return {{"kind", "watch"}, {"until", end}};
    return {};
}
