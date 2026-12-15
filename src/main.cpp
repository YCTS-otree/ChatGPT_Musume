#include "docking.h"
#include <QGuiApplication>
#include <QImageReader>
#include <QQuickView>
#include <QSettings>
#include <QTimer>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    app.setApplicationVersion(MUSUME_VERSION);
    const bool check = app.arguments().contains("--check-ui");
    const bool measure = app.arguments().contains("--measure");
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QQuickView view;
    view.setTitle("Musume");
    view.setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    view.setColor(Qt::transparent);
    view.setSource(QUrl("qrc:/qml/Pet.qml"));
    if (view.status() != QQuickView::Ready)
        return 1;

    // Build the input region in logical pixels from the same silhouette as the view.
    QImageReader reader(":/assets/gpt.png");
    reader.setScaledSize(view.size());
    const QImage dragon = reader.read();
    if (dragon.isNull() || dragon.size() != view.size())
        return 2;
    QSettings preferences(QSettings::IniFormat, QSettings::UserScope, "ChatGPT_Musume", "Musume");
    PetDock docking(view, dragon, check || measure ? nullptr : &preferences);
    view.show();
    if (measure) {
        QTimer::singleShot(30000, &app, [&] { app.exit(view.isExposed() ? 0 : 4); });
    }
    if (check) {
        QTimer::singleShot(1000, &app, [&] {
            const QImage frame = view.grabWindow();
            const auto hit = view.mask();
            const auto center = dragon.rect().center();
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
