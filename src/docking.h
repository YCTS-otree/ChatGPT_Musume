#pragma once

#include <QImage>
#include <QPoint>
#include <QRegion>
#include <QObject>
#include <QElapsedTimer>
#include <QTimer>

class QQuickView;
class QScreen;
class QSettings;

// Free coordinates are relative to the available work area, in logical pixels.
struct DockPosition {
    QPoint offset;
    Qt::Edges edges = Qt::RightEdge | Qt::BottomEdge;

    static DockPosition fromDrop(QPoint topLeft, QSize size, QRect area);
    QPoint resolve(QSize size, QRect area) const;
};

class PetDock final : public QObject {
public:
    PetDock(QQuickView &view, const QImage &art, QSettings *settings = nullptr);
    static constexpr int minHeight = 96;
    static constexpr int maxHeight = 1200;
    static constexpr int defaultHeight = 320;
    static QSize fitSize(int height, QSize screenSize, QSize available = {});
    int heightLimit() const;
    int preferredHeight() const { return preferred; }
    void setHeight(int height);
    void setSoundEnabled(bool enabled);
    void blockPat();

private:
    bool eventFilter(QObject *, QEvent *event) override;
    void observe(QScreen *screen);
    void apply(QScreen *screen);
    void resizeAt(QPoint pos, QSize size);
    void updateMask();
    int maskState = -1;
    void moveTo(QPoint cursor, bool release);
    void stroke(QPoint cursor);
    void endPat();
    QTimer patIdle;
    QElapsedTimer blocked, rubbing;
    QPoint lastPoint;
    double distance = 0;

    QQuickView &view;
    QSettings *settings;
    DockPosition dock;
    int preferred = defaultHeight;
    QImage alpha;
    QSize maskSize;
    QRegion normalMask;
    QRegion mirroredMask;
    QMetaObject::Connection workAreaChanged;
    QMetaObject::Connection screenSizeChanged;
    QPoint pressPoint;
    QPointF grabFraction;
    bool pressed = false;
    bool dragging = false;
};
