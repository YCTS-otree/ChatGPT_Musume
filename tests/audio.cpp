#include "effects.h"
#include <QGuiApplication>
#include <QTest>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    Effects sounds(0.0f); // Exercise the real audio path at zero application gain.
    if (sounds.play("unknown") || sounds.playing()) return 1;
    if (!sounds.play("hit") || !sounds.playing()) return 2;
    if (!QTest::qWaitFor([&] { return !sounds.playing(); }, 1000)) return 3;
    if (!sounds.play("feed") || !sounds.play("hit")) return 4;
    QTest::qWait(350);
    if (!sounds.playing()) return 5;
    if (!QTest::qWaitFor([&] { return !sounds.playing(); }, 1800)) return 6;
    if (!sounds.play("feed")) return 7;
    sounds.stop();
    return sounds.playing() ? 8 : 0;
}
