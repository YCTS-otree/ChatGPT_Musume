#include "docking.h"

#include <QBitmap>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QLineF>
#include <QQuickItem>
#include <QQuickView>
#include <QQuickImageProvider>
#include <QQmlEngine>
#include <QScreen>
#include <QSettings>
#include <algorithm>

namespace {
// Reuse the hit-test alpha channel for the red silhouette on the software renderer.
class FlashProvider final : public QQuickImageProvider {
public:
    explicit FlashProvider(const QImage &mask) : QQuickImageProvider(Image), alpha(mask) {}
    QImage requestImage(const QString &, QSize *size, const QSize &requested) override
    {
        if (size) *size = alpha.size();
        QImage red(requested.isValid() ? requested : alpha.size(), QImage::Format_ARGB32_Premultiplied);
        red.fill(QColor("#ff3022"));
        red.setAlphaChannel(alpha);
        return red;
    }
private:
    QImage alpha;
};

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
    : view(window), settings(preferences), alpha(art.convertToFormat(QImage::Format_Alpha8))
{
    view.engine()->addImageProvider("flash", new FlashProvider(alpha));
    patIdle.setSingleShot(true);
    patIdle.setInterval(150);
    connect(&patIdle, &QTimer::timeout, this, &PetDock::endPat);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    QScreen *screen = view.screen();
    if (settings) {
        view.rootObject()->setProperty("soundEnabled", settings->value("effects/sound", true).toBool());
        const int h = settings->value("appearance/height", defaultHeight).toInt();
        if (h >= minHeight && h <= maxHeight) preferred = h;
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

QSize PetDock::fitSize(int height, QSize screenSize, QSize available)
{
    // For the 3:2 pet, height is its short side. The long side may exceed this limit.
    const int shortSideLimit = qMin(screenSize.width(), screenSize.height()) / 4;
    if (!available.isValid()) available = screenSize;
    const int h = qMax(1, std::min({height, maxHeight, shortSideLimit, available.height(), available.width() * 2 / 3}));
    return {(3 * h + 1) / 2, h};
}

int PetDock::heightLimit() const
{
    auto *screen = view.screen();
    return fitSize(maxHeight, screen->size(), screen->availableSize()).height();
}

void PetDock::setHeight(int height)
{
    if (height < minHeight || height > maxHeight || height == preferred) return;
    preferred = height;
    const QRect area = view.screen()->availableGeometry();
    const QSize size = fitSize(height, view.screen()->size(), area.size());
    // Keep the pet centred on each unpinned axis. Snapped axes are resolved below.
    dock.offset = view.position() - area.topLeft()
                + QPoint((view.width() - size.width()) / 2, (view.height() - size.height()) / 2);
    apply(view.screen());
    if (settings) {
        settings->setValue("appearance/height", preferred);
        settings->setValue("dock/offset", dock.offset);
    }
}

void PetDock::observe(QScreen *screen)
{
    disconnect(workAreaChanged);
    disconnect(screenSizeChanged);
    const auto refit = [this, screen] {
        if (!dragging)
            apply(screen);
    };
    workAreaChanged = connect(screen, &QScreen::availableGeometryChanged, this, refit);
    screenSizeChanged = connect(screen, &QScreen::geometryChanged, this, refit);
}

void PetDock::apply(QScreen *screen)
{
    const QRect area = screen->availableGeometry();
    const QSize size = fitSize(preferred, screen->size(), area.size());
    const bool mirror = dock.edges.testFlag(Qt::RightEdge);
    view.rootObject()->setProperty("animateFlip", view.isVisible());
    view.rootObject()->setProperty("dockRight", mirror);
    resizeAt(dock.resolve(size, area), size);
}

void PetDock::resizeAt(QPoint pos, QSize size)
{
    view.setGeometry(QRect(pos, size));
    if (maskSize != size) {
        // Windows may deliver the resize event later. Resolve child geometry before
        // caching the mask for the new badge and coffee positions.
        view.rootObject()->setSize(size);
        const QImage scaled = alpha.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                                  .convertToFormat(QImage::Format_ARGB32_Premultiplied);
        normalMask = QRegion(QBitmap::fromImage(scaled.createAlphaMask()));
        mirroredMask = QTransform(-1, 0, 0, 1, size.width(), 0).map(normalMask);
        maskSize = size;
        maskState = -1;
    }
    updateMask();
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
    const QSize size = fitSize(preferred, screen->size(), area.size());
    const QPoint pos = cursor - QPoint(qRound(grabFraction.x() * size.width()),
                                       qRound(grabFraction.y() * size.height()));
    if (!release) {
        const auto target = clampPosition(pos, size, area);
        if (size != view.size()) resizeAt(target, size);
        else view.setPosition(target);
        return;
    }
    dock = DockPosition::fromDrop(pos, size, area);
    apply(screen);
    dragging = false;
    if (settings) {
        settings->setValue("dock/screen", screen->name());
        settings->setValue("dock/edges", dock.edges.toInt());
        settings->setValue("dock/offset", dock.offset);
    }
}

void PetDock::setSoundEnabled(bool enabled)
{
    view.rootObject()->setProperty("soundEnabled", enabled);
    if (settings) settings->setValue("effects/sound", enabled);
}

void PetDock::endPat()
{
    patIdle.stop();
    rubbing.invalidate();
    distance = 0;
    view.rootObject()->setProperty("patting", false);
}

void PetDock::blockPat()
{
    endPat();
    blocked.start();
}

void PetDock::stroke(QPoint cursor)
{
    if ((blocked.isValid() && blocked.elapsed() < 1160) || view.rootObject()->property("flipping").toBool())
        return;
    const auto &shape = view.rootObject()->property("mirror").toBool() ? mirroredMask : normalMask;
    if (!shape.contains(cursor)) return;
    if (patIdle.isActive()) {
        const double step = QLineF(lastPoint, cursor).length();
        if (!step || step > 120) return;
        distance += step;
        if (distance >= 24 && !rubbing.isValid()) rubbing.start();
        if (rubbing.isValid() && rubbing.elapsed() >= 500)
            view.rootObject()->setProperty("patting", true);
    }
    lastPoint = cursor;
    patIdle.start();
}

bool PetDock::eventFilter(QObject *, QEvent *event)
{
    switch (event->type()) {
    case QEvent::Leave:
    case QEvent::Hide:
        endPat();
        break;
    case QEvent::MouseButtonPress: {
        blockPat();
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton) {
            pressed = true;
            pressPoint = mouse->globalPosition().toPoint();
            const auto offset = pressPoint - view.position();
            grabFraction = QPointF(double(offset.x()) / view.width(), double(offset.y()) / view.height());
        }
        break;
    }
    case QEvent::MouseMove: {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (pressed && mouse->buttons().testFlag(Qt::LeftButton))
            moveTo(mouse->globalPosition().toPoint(), false);
        else if (!pressed && mouse->buttons() == Qt::NoButton)
            stroke(mouse->position().toPoint());
        break;
    }
    case QEvent::MouseButtonRelease: {
        blockPat();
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
