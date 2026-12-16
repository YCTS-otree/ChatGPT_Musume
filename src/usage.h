#pragma once
#include <QJsonObject>
#include <QVariantMap>
#include <optional>

struct WindowUsage {
    int minutes = 0;
    double used = -1;
    qint64 reset = 0;
};

struct Reading {
    QByteArray scope;
    QString plan;
    WindowUsage windows[2];
    QString credits;
    int banked = -1;
    bool exhausted = false;
    QVariantMap display() const;
};

struct Reward {
    bool coffee = false;
    bool reset = false;
    double spent = 0;
    bool inCredits = false;
};

std::optional<Reading> readUsage(const QJsonObject &result, const QJsonObject &account);
Reward compareUsage(const Reading &old, const Reading &current);
QVariantMap readForecast(const QJsonObject &result, qint64 now);
