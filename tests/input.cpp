#include <QGuiApplication>
#include <QQuickItem>
#include <QQuickView>
#include <QTest>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QQuickView view;
    view.setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    view.setColor(Qt::transparent);
    view.setSource(QUrl::fromLocalFile(app.arguments().at(1)));
    if (!view.rootObject())
        return 1;
    view.show();
    if (!QTest::qWaitForWindowExposed(&view))
        return 2;
    auto screen = view.rootObject()->findChild<QQuickItem *>("tablet");
    if (!screen || screen->property("showDate").toBool())
        return 3;
    const QPoint p = screen->mapToScene(screen->boundingRect().center()).toPoint();
    QTest::mouseDClick(&view, Qt::LeftButton, {}, p);
    if (!screen->property("showDate").toBool())
        return 4;
    QTest::mouseClick(&view, Qt::RightButton, {}, p);
    return view.isVisible() ? 5 : 0;
}
