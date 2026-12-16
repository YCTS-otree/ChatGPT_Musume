#pragma once

#include <QAbstractNativeEventFilter>
#include <QQuickView>

class PetDock;

class DesktopControls : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
public:
    DesktopControls(QQuickView &pet, PetDock &dock, bool enableTray);
    ~DesktopControls() override;
    bool trayAvailable() const { return registered; }
    QQuickView &menuWindow() { return menu; }

signals:
    void refreshRequested();
    void exitRequested();

private slots:
    void selectAction(const QString &action);
    void resizePet(int height);

private:
    bool eventFilter(QObject *object, QEvent *event) override;
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *result) override;
    void registerTray();
    void openMenu(QPoint position);
    void toggleVisible();

    QQuickView &view;
    PetDock &docking;
    QQuickView menu;
    bool registered = false;
    bool version4 = false;
    WId trayWindow = 0;
    unsigned int taskbarCreated = 0;
};
