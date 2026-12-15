#pragma once

#include <QAbstractNativeEventFilter>
#include <QQuickView>

class DesktopControls : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
public:
    DesktopControls(QQuickView &pet, bool enableTray);
    ~DesktopControls() override;
    bool trayAvailable() const { return registered; }
    QQuickView &menuWindow() { return menu; }

signals:
    void refreshRequested();
    void exitRequested();

private slots:
    void selectAction(const QString &action);

private:
    bool eventFilter(QObject *object, QEvent *event) override;
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *result) override;
    void registerTray();
    void openMenu(QPoint position);
    void toggleVisible();

    QQuickView &view;
    QQuickView menu;
    bool registered = false;
    bool version4 = false;
    WId trayWindow = 0;
    unsigned int taskbarCreated = 0;
};
