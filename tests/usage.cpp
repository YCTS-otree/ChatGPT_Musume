#include "usage.h"
#include <QJsonDocument>
#include <QDebug>

#define CHECK(expr) do { if (!(expr)) { qCritical() << __LINE__ << #expr; return 1; } } while (false)

int main()
{
    auto sample = QJsonDocument::fromJson(R"({
      "accountId":"fixture",
      "rateLimits":{"planType":"free"},
      "rateLimitsByLimitId":{"codex":{
        "planType":"prolite",
        "primary":{"windowDurationMins":300,"usedPercent":22,"resetsAt":1500},
        "secondary":{"windowDurationMins":10080,"usedPercent":45,"resetsAt":3000},
        "credits":{"balance":"5.25","hasCredits":true}
      }},
      "rateLimitResetCredits":{"availableCount":0}
    })").object();
    const auto base = readUsage(sample, {});
    CHECK(base && base->plan == "Pro100" && base->credits == "5.25" && !base->exhausted);
    CHECK(base->display()["rows"].toList().size() == 2);
    CHECK(!compareUsage(*base, *base).reset && !compareUsage(*base, *base).coffee);
    auto next = *base;
    next.windows[0].reset += 18000;
    CHECK(!compareUsage(*base,next).reset);
    next.windows[0].used = 1;
    CHECK(compareUsage(*base,next).reset);
    next = *base;
    next.windows[0].used = 12;
    CHECK(compareUsage(*base,next).coffee && !compareUsage(*base,next).reset);
    next = *base;
    next.credits = "7.20";
    CHECK(compareUsage(*base,next).coffee);
    next.banked = 1;
    CHECK(compareUsage(*base,next).reset);
    next.scope = "different";
    CHECK(!compareUsage(*base,next).reset && !compareUsage(*base,next).coffee);
    sample.remove("rateLimitsByLimitId");
    sample["rateLimits"] = QJsonObject{{"planType","pro"},{"primary",QJsonObject{{"usedPercent",100}}}};
    auto exhausted = readUsage(sample, {});
    CHECK(exhausted && exhausted->plan == "Pro200" && exhausted->exhausted);
    CHECK(exhausted->display()["credits"] == "--");
    sample["rateLimits"] = QJsonObject{{"planType","plus"},{"secondary",QJsonObject{{"usedPercent",30}}}};
    sample["ordinaryUsageAllowed"] = false;
    CHECK(readUsage(sample, {})->exhausted && readUsage(sample, {})->plan == "Plus");
    sample["ordinaryUsageAllowed"] = true;
    CHECK(!readUsage(sample, {})->exhausted);
    CHECK(!readUsage({}, {}));
    auto site = QJsonDocument::fromJson(R"({"data":{
        "active_watch":{"expires_at":"2030-01-01T00:00:00.000Z"}}})").object();
    CHECK(readForecast(site,1000)["kind"] == "watch");
    CHECK(readForecast(site,1893456000).isEmpty());
    site = QJsonDocument::fromJson(R"({"data":{"scheduled_reset":{
        "status":"scheduled","scheduled_for":"2030-01-01T00:00:00Z"}}})").object();
    CHECK(readForecast(site,1000)["until"].toLongLong() == 1893456000);
    CHECK(readForecast(site,1893456001)["kind"] == "scheduled");
    CHECK(readForecast({},1000).isEmpty());
    return 0;
}
