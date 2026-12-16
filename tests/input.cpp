#include "docking.h"
#include "desktop.h"
#include <qt_windows.h>
#include <shellapi.h>
#include <QGuiApplication>
#include <QImageReader>
#include <QJSValue>
#include <QQuickItem>
#include <QQuickView>
#include <QScreen>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); return 1; } } while (false)

static QQuickItem *action(QQuickItem *item, const QString &name)
{
    if (item->objectName() == "action_" + name) return item;
    for (auto *child : item->childItems())
        if (auto *match = action(child, name)) return match;
    return nullptr;
}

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
    CHECK(PetDock::fitSize(1200, QSize(3840,2160)) == QSize(810,540));
    CHECK(PetDock::fitSize(1200, QSize(800,1000)) == QSize(300,200));
    CHECK(PetDock::fitSize(512, QSize(1280,400)) == QSize(150,100));
    CHECK(PetDock::fitSize(320, QSize(1920,1080), QSize(1920,1040)) == QSize(405,270));
    CHECK(PetDock::fitSize(320, QSize(1083,1920)) == QSize(405,270));
    CHECK(PetDock::fitSize(320, QSize(1200,1600), QSize(900,220)) == QSize(330,220));
    CHECK(PetDock::fitSize(320, QSize(2560,1440)) == QSize(480,320));
    for (const QSize display : {QSize(1920,1080), QSize(1080,1920), QSize(1366,768), QSize(1440,2560)}) {
        const auto maximum = PetDock::fitSize(1200, display);
        const int quarter = qMin(display.width(), display.height()) / 4;
        CHECK(qMin(maximum.width(), maximum.height()) == quarter);
        CHECK(qMax(maximum.width(), maximum.height()) > quarter);
    }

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
    auto *testGap = pet->findChild<QQuickItem *>("gap");
    CHECK(view.mask().contains(testGap->mapToScene(testGap->boundingRect().center()).toPoint()));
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
    DesktopControls controls(view, docking, true);
    auto &menu = controls.menuWindow();
    CHECK(menu.rootObject() && controls.trayAvailable());
    QSignalSpy quit(&controls, &DesktopControls::exitRequested);
    QSignalSpy refresh(&controls, &DesktopControls::refreshRequested);
    auto open = [&] {
        QTest::mouseClick(&view, Qt::RightButton, {}, tabletCenter());
        QTest::qWait(110);
        return view.isVisible() && menu.isVisible() && area.contains(menu.geometry());
    };
    auto click = [&](const QString &name) {
        auto *item = action(menu.rootObject(), name);
        if (!item || !item->isEnabled()) return false;
        QTest::mouseClick(&menu, Qt::LeftButton, {}, item->mapToScene(item->boundingRect().center()).toPoint());
        QTest::qWait(60);
        return !menu.isVisible();
    };
    auto shell = [&](UINT event) {
        SendMessageW(reinterpret_cast<HWND>(view.winId()), WM_APP+173, 0, MAKELPARAM(event,1));
        QTest::qWait(100);
    };
    CHECK(open() && quit.isEmpty());
    CHECK(menu.grabWindow().save(QString("menu-%1.png").arg(menu.devicePixelRatio())));
    QTest::keyClick(&menu, Qt::Key_Escape);
    CHECK(!menu.isVisible() && view.isVisible());
    const auto screenSize = view.screen()->size();
    const int limit = docking.heightLimit();
    CHECK(limit <= qMin(screenSize.width(), screenSize.height()) / 4);
    const auto verifySize = [&](int h) {
        const QSize wanted = PetDock::fitSize(h, screenSize, area.size());
        auto *gap = pet->findChild<QQuickItem *>("gap");
        const QPoint badge = gap->mapToScene(gap->boundingRect().center()).toPoint();
        return docking.preferredHeight() == h && view.size() == wanted && view.height() <= limit &&
               pet->size().toSize() == wanted && mirrored() &&
               qAbs(area.right() - view.geometry().right()) <= 1 &&
               view.mask().contains(badge) &&
               view.mask().contains(tabletCenter()) && !view.mask().contains(QPoint(0,0));
    };
    CHECK(open() && click("size128"));
    QTest::qWait(350);
    CHECK(verifySize(128));
    CHECK(view.grabWindow().save("small-pet.png"));
    CHECK(open());
    CHECK(menu.grabWindow().save("selected-height.png"));
    CHECK(menu.rootObject()->property("maxHeightPx").toInt() == limit);
    const auto sizes = menu.rootObject()->property("sizes").value<QJSValue>().toVariant().toList();
    CHECK(!sizes.isEmpty() && sizes.size() <= 5);
    for (const auto &value : sizes) {
        const int h = value.toInt();
        CHECK(h >= PetDock::minHeight && h <= limit);
        if (!menu.isVisible()) CHECK(open());
        CHECK(click("size" + QString::number(h)) && verifySize(h));
    }
    auto *input = menu.rootObject()->findChild<QQuickItem *>("sizeInput");
    CHECK(input);
    auto typeHeight = [&](int value) {
        QTest::mouseClick(&menu, Qt::LeftButton, {}, input->mapToScene(input->boundingRect().center()).toPoint());
        QTest::keyClick(&menu, Qt::Key_A, Qt::ControlModifier);
        for (auto c : QString::number(value)) QTest::keyClick(&menu, Qt::Key(Qt::Key_0 + c.digitValue()));
        return input->property("text").toString() == QString::number(value);
    };
    CHECK(open() && typeHeight(95) && !click("applySize"));
    CHECK(typeHeight(limit+1) && !click("applySize") && menu.isVisible());
    CHECK(typeHeight(96) && click("applySize") && verifySize(96));
    const int customHeight = qMin(333, limit - 1);
    CHECK(open() && typeHeight(customHeight));
    QTest::keyClick(&menu, Qt::Key_Return);
    QTest::qWait(120);
    CHECK(!menu.isVisible() && verifySize(customHeight));
    CHECK(view.grabWindow().save("custom-pet.png"));
    settings.sync();
    QSettings persisted(settings.fileName(), QSettings::IniFormat);
    QQuickView resized;
    resized.setSource(source);
    PetDock resizedDock(resized, art, &persisted);
    CHECK(resizedDock.preferredHeight() == customHeight && resized.size() == view.size());
    CHECK(open() && typeHeight(limit) && click("applySize") && verifySize(limit));
    docking.setHeight(1200);
    CHECK(verifySize(1200));
    CHECK(view.grabWindow().save("fit-pet.png"));
    CHECK(open() && menu.rootObject()->property("preferredHeightPx").toInt() == 1200);
    CHECK(menu.rootObject()->property("actualHeightPx").toInt() == view.height());
    CHECK(click("defaultSize") && verifySize(320));
    CHECK(open() && click("date") && tablet->property("showDate").toBool());
    CHECK(open() && click("refresh") && refresh.count() == 1);
    CHECK(open() && click("visibility") && !view.isVisible());
    shell(NIN_SELECT);
    CHECK(view.isVisible());
    shell(NIN_SELECT);
    CHECK(!view.isVisible());
    shell(WM_CONTEXTMENU);
    CHECK(menu.isVisible() && !menu.rootObject()->property("petVisible").toBool());
    CHECK(click("size128") && !view.isVisible() && docking.preferredHeight() == 128);
    shell(WM_CONTEXTMENU);
    CHECK(click("visibility") && view.isVisible());
    CHECK(verifySize(128));
    CHECK(open() && click("exit") && quit.count() == 1);
    shell(NIN_SELECT);
    CHECK(!view.isVisible());
    shell(WM_CONTEXTMENU);
    CHECK(menu.isVisible() && click("exit") && quit.count() == 2);
    return 0;
}
