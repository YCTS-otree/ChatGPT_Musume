#include "docking.h"
#include "desktop.h"
#include "effects.h"
#include <QIcon>
#include "monitor.h"
#include <QQuickItem>
#include <QGuiApplication>
#include <QQuickView>
#include <QSettings>
#include <QTimer>
#include <QDateTime>

// Exercise the same display and event rules without a Codex session or network.
static void preview(QQuickItem *root)
{
    Reading start;
    start.scope = "demo";
    start.plan = "DEMO";
    start.windows[0] = {300, 22, 0};
    start.windows[1] = {10080, 45, 0};
    start.credits = "35.75";
    root->setProperty("usageData", start.display());
    root->setProperty("usageState", "demo");
    root->setProperty("forecast", QVariantMap{{"kind","scheduled"},{"until",QDateTime::currentSecsSinceEpoch()+10}});
    QTimer::singleShot(1500, root, [=] {
        auto changed = start;
        changed.windows[0].used += 3;
        root->setProperty("usageData", changed.display());
        QMetaObject::invokeMethod(root, "showHit", Q_ARG(QVariant, 3), Q_ARG(QVariant, false));
    });
    QTimer::singleShot(4500, root, [=] {
        Reading spent = start;
        spent.windows[0].used = 100;
        spent.exhausted = true;
        root->setProperty("usageData", spent.display());
    });
    QTimer::singleShot(10000, root, [=] {
        root->setProperty("forecast", QVariantMap{});
        Reading restored = start;
        restored.windows[0].used = 0;
        restored.windows[1].used = 0;
        restored.credits = "50.00";
        root->setProperty("usageData", restored.display());
        QMetaObject::invokeMethod(root, "showReset");
        QMetaObject::invokeMethod(root, "dropCoffee");
    });
    QTimer::singleShot(17000, root, &QCoreApplication::quit);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    app.setApplicationVersion(MUSUME_VERSION);
    app.setWindowIcon(QIcon(":/assets/ChatGPT.png"));
    const bool check = app.arguments().contains("--check-ui");
    const bool measure = app.arguments().contains("--measure");
    const bool liveCheck = app.arguments().contains("--live-check");
    const bool demo = app.arguments().contains("--demo");
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QQuickView view;
    view.setTitle("Musume");
    view.setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    view.setColor(Qt::transparent);
    view.setSource(QUrl("qrc:/qml/Pet.qml"));
    if (view.status() != QQuickView::Ready)
        return 1;

    // Build the input region in logical pixels from the same silhouette as the view.
    QImage dragon(":/assets/gpt.png");
    if (dragon.isNull()) return 2;
    QSettings preferences(QSettings::IniFormat, QSettings::UserScope, "ChatGPT_Musume", "Musume");
    PetDock docking(view, dragon, check || measure || liveCheck || demo ? nullptr : &preferences);
    dragon = {};
    Effects sounds(check || measure || liveCheck || app.arguments().contains("--silent") ? 0.f : 0.8f);
    QObject::connect(view.rootObject(), SIGNAL(playEffect(QString)), &sounds, SLOT(play(QString)));
    QObject::connect(view.rootObject(), SIGNAL(stopEffects()), &sounds, SLOT(stop()));
    view.show();
    DesktopControls desktop(view, docking, !check && !liveCheck);
    if (!desktop.menuWindow().rootObject()) return 5;
    QObject::connect(&desktop, &DesktopControls::exitRequested, &app, &QCoreApplication::quit);
    Monitor monitor(view.rootObject());
    if (demo) preview(view.rootObject());
    else if (!check) {
        QObject::connect(&desktop, &DesktopControls::refreshRequested, &monitor, &Monitor::refresh);
        monitor.start();
    }
    if (liveCheck) {
        QTimer::singleShot(27000, &app, [&] {
            const auto *tablet = view.rootObject()->findChild<QQuickItem *>("tablet");
            const bool displayed = tablet && tablet->property("hasUsage").toBool()
                                   && view.rootObject()->property("usageState").toString() == "online";
            app.exit((monitor.quotaReady && displayed ? 0 : 8) | (monitor.siteReady ? 0 : 16));
        });
    }
    if (measure) {
        QTimer::singleShot(30000, &app, [&] { app.exit(view.isExposed() ? 0 : 4); });
    }
    if (check) {
        QTimer::singleShot(1000, &app, [&] {
            const QImage frame = view.grabWindow();
            const auto hit = view.mask();
            const auto center = QRect(QPoint(), view.size()).center();
            const QString path = QString("preview-%1.png").arg(view.devicePixelRatio());
            if (frame.isNull() || frame.size() != view.size() * view.devicePixelRatio()
                || !frame.save(path) || !hit.contains(center) || hit.contains({0, 0})
                || frame.pixelColor(0, 0).alpha() != 0
                || frame.pixelColor(frame.rect().center()).alpha() < 250) {
                app.exit(3);
                return;
            }
            app.exit(0);
        });
    }
    return app.exec();
}
