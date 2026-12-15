#pragma once

#include <QPoint>
#include <QRegion>
#include <QObject>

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

private:
    bool eventFilter(QObject *, QEvent *event) override;
    void observe(QScreen *screen);
    void apply(QScreen *screen);
    void updateMask();
    int maskState = -1;
    void moveTo(QPoint cursor, bool release);

    QQuickView &view;
    QSettings *settings;
    DockPosition dock;
    QRegion normalMask;
    QRegion mirroredMask;
    QMetaObject::Connection workAreaChanged;
    QPoint pressPoint;
    QPoint grabOffset;
    bool pressed = false;
    bool dragging = false;
};
