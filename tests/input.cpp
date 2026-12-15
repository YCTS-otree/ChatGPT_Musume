#include "docking.h"
#include <QGuiApplication>
#include <QImageReader>
#include <QQuickItem>
#include <QQuickView>
#include <QScreen>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#define CHECK(expr) do { if (!(expr)) { qCritical() << __LINE__ << #expr; return 1; } } while (false)

static void drag(QQuickView &view, QPoint target)
{
    const auto grab = view.geometry().center() - view.position();
    const auto end = target + grab;
    QTest::mousePress(&view, Qt::LeftButton, {}, grab);
    QTest::mouseMove(&view, view.mapFromGlobal(end));
    QTest::mouseRelease(&view, Qt::LeftButton, {}, view.mapFromGlobal(end));
    QTest::qWait(360);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);

    // Negative origins, taskbar insets, strict quarter boundaries and corners.
    const QRect work(-1920, 40, 1920, 1000);
    const QSize size(480, 320);
    auto drop = [&](int x, int y) {
        return DockPosition::fromDrop(work.topLeft() + QPoint(x, y), size, work);
    };
    CHECK(drop(240, 90).edges == Qt::Edges());
    CHECK(drop(1200, 590).edges == Qt::Edges());
    CHECK(drop(239, 89).resolve(size, work) == work.topLeft());
    CHECK(drop(1201, 591).resolve(size, work) == QPoint(-480, 720));
    CHECK(drop(1201, 300).resolve(size, work) == QPoint(-480, 340));
    CHECK(drop(650, 89).resolve(size, work) == QPoint(-1270, 40));
    CHECK(drop(650, 591).resolve(size, work) == QPoint(-1270, 720));
    CHECK(drop(-900, 900).resolve(size, work) == QPoint(-1920, 720));
    CHECK(drop(1201, 591).resolve(size, QRect(0, 0, 1280, 720)) == QPoint(800, 400));

    QTemporaryDir temp("input-XXXXXX");
    CHECK(temp.isValid());
    QSettings settings(temp.filePath("dock.ini"), QSettings::IniFormat);
    const auto source = QUrl::fromLocalFile(app.arguments().at(1));
    QQuickView view;
    view.setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    view.setColor(Qt::transparent);
    view.setSource(source);
    CHECK(view.rootObject());
    QImageReader reader(source.resolved(QUrl("../assets/gpt.png")).toLocalFile());
    reader.setScaledSize(view.size());
    const QImage art = reader.read();
    CHECK(!art.isNull());
    PetDock docking(view, art, &settings);
    view.show();
    CHECK(QTest::qWaitForWindowExposed(&view));
    auto *tablet = view.rootObject()->findChild<QQuickItem *>("tablet");
    CHECK(tablet && !tablet->property("showDate").toBool());
    auto mirrored = [&] { return view.rootObject()->property("mirror").toBool(); };
    auto tabletCenter = [&] { return tablet->mapToScene(tablet->boundingRect().center()).toPoint(); };
    const QRect area = view.screen()->availableGeometry();
    const QPoint center = area.topLeft() + QPoint((area.width()-view.width())/2, (area.height()-view.height())/2);
    const auto at = [&](QPoint p) { return (view.position() - p).manhattanLength() <= 2; };
    const auto right = area.x() + area.width() - view.width();
    const auto bottom = area.y() + area.height() - view.height();
    CHECK(at(QPoint(right, bottom)) && mirrored());
    CHECK(tablet->rotation() > 0 && tabletCenter().x() < view.width()/2);
    const auto mirroredHit = view.mask();
    CHECK(mirroredHit.contains(tabletCenter()));
    QTest::mouseDClick(&view, Qt::LeftButton, {}, tabletCenter());
    CHECK(tablet->property("showDate").toBool());
    drag(view, center);
    CHECK(at(center) && !mirrored());
    CHECK(tablet->rotation() < 0 && tabletCenter().x() > view.width()/2);
    CHECK(view.mask() != mirroredHit);
    CHECK(QTransform(-1, 0, 0, 1, view.width(), 0).map(view.mask()) == mirroredHit);
    // Release inside each quarter, without touching the boundary where space permits.
    const int insetX = qMax(0, (area.width() - 2 * view.width()) / 8);
    const int insetY = qMax(0, (area.height() - 2 * view.height()) / 8);
    drag(view, QPoint(area.x() + insetX, center.y()));
    CHECK(at(QPoint(area.x(), center.y())) && !mirrored());
    CHECK(view.grabWindow().save("left-date.png"));
    drag(view, QPoint(center.x(), area.y() + insetY));
    CHECK(at(QPoint(center.x(), area.y())) && !mirrored());
    drag(view, QPoint(right - insetX, bottom - insetY));
    CHECK(at(QPoint(right, bottom)) && mirrored());
    drag(view, QPoint(right - insetX, center.y()));
    CHECK(at(QPoint(right, center.y())) && mirrored());
    CHECK(view.mask() == mirroredHit);
    CHECK(tablet->property("showDate").toBool());
    CHECK(view.grabWindow().save("mirrored-date.png"));

    settings.sync();
    QSettings reloaded(settings.fileName(), QSettings::IniFormat);
    QQuickView restored;
    restored.setSource(source);
    PetDock restoredDock(restored, art, &reloaded);
    CHECK(restored.rootObject()->property("mirror").toBool());
    CHECK((restored.position() - view.position()).manhattanLength() <= 2);
    auto *pet = view.rootObject();
    tablet->setProperty("showDate", false);
    QVariantList rows;
    rows << QVariantMap{{"label","5h"},{"value","78%"}} << QVariantMap{{"label","7d"},{"value","55%"}};
    QVariantMap usage{{"plan","Pro100"},{"rows",rows},{"credits","35.75"},{"exhausted",false}};
    pet->setProperty("usageData", usage);
    pet->setProperty("usageState", "online");
    pet->setProperty("forecast", QVariantMap{{"kind","scheduled"},{"until",QDateTime::currentSecsSinceEpoch()+3785}});
    QTest::qWait(520);
    CHECK(pet->property("hasNote").toBool());
    CHECK(view.mask().contains(pet->findChild<QQuickItem *>("gap")->mapToScene(QPointF(67,55)).toPoint()));
    CHECK(view.grabWindow().save("forecast-test.png"));
    pet->setProperty("dockRight", false);
    QTest::qWait(90);
    CHECK(pet->property("flipping").toBool());
    CHECK(std::abs(pet->property("face").toReal()) < 1);
    CHECK(view.grabWindow().save("flip-test.png"));
    QTest::qWait(300);
    CHECK(!mirrored() && !pet->property("flipping").toBool());
    usage["exhausted"] = true;
    pet->setProperty("usageData", usage);
    CHECK(QMetaObject::invokeMethod(pet, "showReset"));
    CHECK(QMetaObject::invokeMethod(pet, "dropCoffee"));
    QTest::qWait(1120);
    CHECK(pet->property("localReset").toBool() && !pet->property("external").toBool());
    CHECK(pet->findChild<QQuickItem *>("coffee")->isVisible());
    CHECK(view.grabWindow().save("coffee-test.png"));
    QTest::mouseClick(&view, Qt::RightButton, {}, tabletCenter());
    CHECK(!view.isVisible());
    return 0;
}
