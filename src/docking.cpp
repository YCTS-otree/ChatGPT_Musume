#include "docking.h"

#include <QBitmap>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QQuickItem>
#include <QQuickView>
#include <QScreen>
#include <QSettings>

namespace {
QPoint clampPosition(QPoint pos, QSize size, QRect area)
{
    const auto last = area.topLeft() + QPoint(area.width() - size.width(), area.height() - size.height());
    return {qMax(area.x(), qMin(pos.x(), last.x())),
            qMax(area.y(), qMin(pos.y(), last.y()))};
}
}

DockPosition DockPosition::fromDrop(QPoint topLeft, QSize size, QRect area)
{
    const QPoint p = clampPosition(topLeft, size, area) - area.topLeft();
    const double cx = p.x() + size.width() / 2.0;
    const double cy = p.y() + size.height() / 2.0;
    Qt::Edges edges;
    if (p.x() == 0 || cx < area.width() / 4.0)
        edges |= Qt::LeftEdge;
    else if (p.x() + size.width() >= area.width() || cx > area.width() * 0.75)
        edges |= Qt::RightEdge;
    if (p.y() == 0 || cy < area.height() / 4.0)
        edges |= Qt::TopEdge;
    else if (p.y() + size.height() >= area.height() || cy > area.height() * 0.75)
        edges |= Qt::BottomEdge;
    return {p, edges};
}

QPoint DockPosition::resolve(QSize size, QRect area) const
{
    QPoint p = offset;
    if (edges & Qt::LeftEdge)
        p.setX(0);
    else if (edges & Qt::RightEdge)
        p.setX(area.width() - size.width());
    if (edges & Qt::TopEdge)
        p.setY(0);
    else if (edges & Qt::BottomEdge)
        p.setY(area.height() - size.height());
    return clampPosition(area.topLeft() + p, size, area);
}

PetDock::PetDock(QQuickView &window, const QImage &art, QSettings *preferences)
    : view(window), settings(preferences),
      normalMask(QBitmap::fromImage(art.createAlphaMask())),
      mirroredMask(QTransform(-1, 0, 0, 1, art.width(), 0).map(normalMask))
{
    QScreen *screen = view.screen();
    if (settings) {
        const auto name = settings->value("dock/screen").toString();
        for (auto *candidate : QGuiApplication::screens()) {
            if (candidate->name() == name) {
                screen = candidate;
                dock.edges = Qt::Edges::fromInt(settings->value("dock/edges", dock.edges.toInt()).toInt());
                dock.offset = settings->value("dock/offset").toPoint();
                break;
            }
        }
    }
    view.installEventFilter(this);
    connect(&view, &QWindow::screenChanged, this, [this](QScreen *current) {
        if (!current)
            return;
        observe(current);
        if (!dragging)
            apply(current);
    });
    observe(screen);
    apply(screen);
    connect(&view, &QQuickWindow::afterAnimating, this, &PetDock::updateMask);
}

void PetDock::observe(QScreen *screen)
{
    disconnect(workAreaChanged);
    workAreaChanged = connect(screen, &QScreen::availableGeometryChanged, this, [this, screen] {
        if (!dragging)
            apply(screen);
    });
}

void PetDock::apply(QScreen *screen)
{
    const bool mirror = dock.edges.testFlag(Qt::RightEdge);
    view.rootObject()->setProperty("animateFlip", view.isVisible());
    view.rootObject()->setProperty("dockRight", mirror);
    updateMask();
    view.setPosition(dock.resolve(view.size(), screen->availableGeometry()));
}

void PetDock::updateMask()
{
    const auto state = view.rootObject()->property("maskState").toInt();
    if (state == maskState) return;
    maskState = state;
    // A fixed silhouette would clip the rotating plane and the two floating props.
    if (state & 8) {
        view.setMask({});
        return;
    }
    QRegion mask = (state & 1) ? mirroredMask : normalMask;
    if (state & 2) {
        auto *gap = view.rootObject()->findChild<QQuickItem *>("gap");
        if (gap) mask |= gap->mapRectToScene(gap->boundingRect()).toAlignedRect();
    }
    if (state & 4) {
        auto *cup = view.rootObject()->findChild<QQuickItem *>("coffee");
        if (cup) mask |= QRect(qFloor(cup->x()), 0, qCeil(cup->width()) + 1, view.height());
    }
    view.setMask(mask);
}

void PetDock::moveTo(QPoint cursor, bool release)
{
    if (!dragging) {
        const QPoint delta = cursor - pressPoint;
        if (QPoint::dotProduct(delta, delta) < 9)
            return;
        dragging = true;
    }
    auto *screen = QGuiApplication::screenAt(cursor);
    if (!screen)
        screen = view.screen();
    const QRect area = screen->availableGeometry();
    const QPoint pos = cursor - grabOffset;
    if (!release) {
        view.setPosition(clampPosition(pos, view.size(), area));
        return;
    }
    dock = DockPosition::fromDrop(pos, view.size(), area);
    apply(screen);
    dragging = false;
    if (settings) {
        settings->setValue("dock/screen", screen->name());
        settings->setValue("dock/edges", dock.edges.toInt());
        settings->setValue("dock/offset", dock.offset);
    }
}

bool PetDock::eventFilter(QObject *, QEvent *event)
{
    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton) {
            pressed = true;
            pressPoint = mouse->globalPosition().toPoint();
            grabOffset = pressPoint - view.position();
        }
        break;
    }
    case QEvent::MouseMove: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (pressed && mouse->buttons().testFlag(Qt::LeftButton))
            moveTo(mouse->globalPosition().toPoint(), false);
        break;
    }
    case QEvent::MouseButtonRelease: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (pressed && mouse->button() == Qt::LeftButton) {
            pressed = false;
            moveTo(mouse->globalPosition().toPoint(), true);
        }
        break;
    }
    case QEvent::UngrabMouse:
    case QEvent::WindowDeactivate:
        pressed = false;
        if (dragging) {
            dragging = false;
            apply(view.screen());
        }
        break;
    default:
        break;
    }
    return false; // Keep Qt Quick's double-tap and right-click handlers.
}
