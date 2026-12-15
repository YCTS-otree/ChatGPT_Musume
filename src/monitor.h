#pragma once
#include "usage.h"
#include <QNetworkAccessManager>
#include <QProcess>
#include <QTimer>

class Monitor final : public QObject {
    Q_OBJECT
public:
    explicit Monitor(QObject *panel);
    ~Monitor() override;
    void start();
    void refresh();
    bool quotaReady = false, siteReady = false;
private:
    void requestUsage();
    void finishUsage(bool ok);
    void receive();
    void requestStatus();
    void send(const QJsonObject &request);

    QObject *root;
    QProcess cli;
    QTimer timeout, poll, sitePoll;
    QNetworkAccessManager net;
    QByteArray pending, etag;
    QJsonObject account;
    std::optional<Reading> previous;
    QString latest;
    int step = 0, failures = 0;
    qint64 statusAt = 0;
    qint64 lastRead = 0;
};
