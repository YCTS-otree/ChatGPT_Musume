#include <QBitmap>
#include <QGuiApplication>
#include <QImageReader>
#include <QQuickView>
#include <QScreen>
#include <QTimer>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    app.setApplicationVersion(MUSUME_VERSION);
    const bool check = app.arguments().contains("--check-ui");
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
    const QRegion hit(QBitmap::fromImage(dragon.createAlphaMask()));
    view.setMask(hit);
    auto place = [&view] {
        const QRect area = view.screen()->availableGeometry();
        const int gap = view.width() / 10;
        view.setPosition(area.bottomRight() - QPoint(view.width() + gap, view.height() + gap));
    };
    place();
    QObject::connect(&view, &QWindow::screenChanged, &view, [&] (QScreen *screen) {
        if (screen && !screen->availableGeometry().intersects(view.geometry()))
            place();
    });
    view.show();
    if (app.arguments().contains("--measure")) {
        QTimer::singleShot(30000, &app, [&] { app.exit(view.isExposed() ? 0 : 4); });
    }
    if (check) {
        QTimer::singleShot(1000, &app, [&] {
            const QImage frame = view.grabWindow();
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
