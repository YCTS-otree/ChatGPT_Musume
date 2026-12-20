#include "desktop.h"
#include "docking.h"

#include <QGuiApplication>
#include <QCursor>
#include <QMouseEvent>
#include <QQuickItem>
#include <QScreen>
#include <qt_windows.h>
#include <shellapi.h>

namespace {
constexpr UINT trayMessage = WM_APP + 173;
constexpr UINT iconId = 1;

void placeMenu(QQuickView &menu, QPoint position, QRect area)
{
    // A hidden HWND can retain the previous screen's physical size on a DPI
    // transition. The QML panel is the authoritative size in logical pixels.
    const QSize size = menu.rootObject()->size().toSize();
    const QPoint origin(qBound(area.left(), position.x(), qMax(area.left(), area.right()+1-size.width())),
                        qBound(area.top(), position.y(), qMax(area.top(), area.bottom()+1-size.height())));
    const QRect bounds(origin, size);
    if (menu.geometry() != bounds) menu.setGeometry(bounds);
}

NOTIFYICONDATAW trayData(QWindow &view)
{
    NOTIFYICONDATAW data{};
    data.cbSize = sizeof(data);
    data.hWnd = reinterpret_cast<HWND>(view.winId());
    data.uID = iconId;
    return data;
}
}

DesktopControls::DesktopControls(QQuickView &pet, PetDock &dock, bool enableTray)
    : view(pet), docking(dock), menu(pet.engine(), nullptr)
{
    menu.setFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    menu.setColor(Qt::transparent);
    menu.setTitle("Musume Menu");
    menu.setSource(view.source().resolved(QUrl("PetMenu.qml")));
    if (menu.rootObject()) {
        connect(menu.rootObject(), SIGNAL(activateAction(QString)), this, SLOT(selectAction(QString)));
        connect(menu.rootObject(), SIGNAL(resizeRequested(int)), this, SLOT(resizePet(int)));
        menu.rootObject()->setProperty("defaultHeightPx", PetDock::defaultHeight);
    }
    connect(&menu, &QWindow::activeChanged, this, [this] {
        if (!menu.isActive()) menu.hide();
    });
    // Let Windows finish applying DPI and Qt finish layout before refitting.
    const auto refit = [this] {
        if (menu.isVisible())
            placeMenu(menu, menu.position(), menu.screen()->availableGeometry());
    };
    connect(&menu, &QWindow::widthChanged, this, refit, Qt::QueuedConnection);
    connect(&menu, &QWindow::heightChanged, this, refit, Qt::QueuedConnection);
    connect(&menu, &QWindow::screenChanged, this, refit, Qt::QueuedConnection);
    view.installEventFilter(this);
    if (enableTray) {
        trayWindow = view.winId();
        taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
        qApp->installNativeEventFilter(this);
        registerTray();
    }
}

DesktopControls::~DesktopControls()
{
    qApp->removeNativeEventFilter(this);
    if (registered) {
        auto data = trayData(view);
        Shell_NotifyIconW(NIM_DELETE, &data);
    }
}

void DesktopControls::registerTray()
{
    auto data = trayData(view);
    data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
    data.uCallbackMessage = trayMessage;
    data.hIcon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1),
        IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED));
    if (!data.hIcon) data.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wcscpy_s(data.szTip, L"ChatGPT Musume · 单击显示或隐藏，右键打开菜单");
    registered = Shell_NotifyIconW(NIM_ADD, &data);
    data.uVersion = NOTIFYICON_VERSION_4;
    version4 = registered && Shell_NotifyIconW(NIM_SETVERSION, &data);
    if (!registered && !view.isVisible()) view.show();
}

bool DesktopControls::nativeEventFilter(const QByteArray &, void *message, qintptr *result)
{
    const auto *msg = static_cast<MSG *>(message);
    if (msg->hwnd != reinterpret_cast<HWND>(trayWindow)) return false;
    if (taskbarCreated && msg->message == taskbarCreated) {
        registerTray();
        return false;
    }
    if (!registered || msg->message != trayMessage) return false;
    const UINT event = LOWORD(msg->lParam);
    const UINT id = version4 ? HIWORD(msg->lParam) : UINT(msg->wParam);
    if (id != iconId) return false;
    if (version4 ? (event == NIN_SELECT || event == NIN_KEYSELECT) : event == WM_LBUTTONUP)
        toggleVisible();
    else if (event == (version4 ? WM_CONTEXTMENU : WM_RBUTTONUP))
        openMenu(QCursor::pos());
    *result = 0;
    return true;
}

bool DesktopControls::eventFilter(QObject *, QEvent *event)
{
    if (event->type() == QEvent::MouseMove && menu.isVisible())
        return true;
    if (event->type() == QEvent::MouseButtonRelease) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::RightButton) {
            openMenu(mouse->globalPosition().toPoint());
            return true;
        }
    } else if (event->type() == QEvent::Close) {
        emit exitRequested();
    }
    return false;
}

void DesktopControls::openMenu(QPoint position)
{
    docking.blockPat();
    auto *panel = menu.rootObject();
    if (!panel) return;
    auto *screen = QGuiApplication::screenAt(position);
    if (!screen) screen = view.screen();
    const QRect area = screen->availableGeometry();
    menu.setScreen(screen);
    auto *tablet = view.rootObject()->findChild<QQuickItem *>("tablet");
    panel->setProperty("showDate", tablet && tablet->property("showDate").toBool());
    panel->setProperty("petVisible", view.isVisible());
    panel->setProperty("soundEnabled", view.rootObject()->property("soundEnabled"));
    panel->setProperty("canHide", registered);
    panel->setProperty("stateLabel", view.rootObject()->property("usageState"));
    panel->setProperty("currentRow", -1);
    const int limit = docking.heightLimit();
    panel->setProperty("minHeightPx", qMin(PetDock::minHeight, limit));
    panel->setProperty("maxHeightPx", limit);
    panel->setProperty("preferredHeightPx", docking.preferredHeight());
    panel->setProperty("actualHeightPx", view.height());
    QMetaObject::invokeMethod(panel, "resetEditor");
    placeMenu(menu, position, area);
    menu.show();
    placeMenu(menu, position, area);
    menu.raise();
    SetForegroundWindow(reinterpret_cast<HWND>(menu.winId()));
    menu.requestActivate();
    panel->forceActiveFocus();
}

void DesktopControls::resizePet(int height)
{
    menu.hide();
    docking.setHeight(height);
}

void DesktopControls::toggleVisible()
{
    menu.hide();
    if (view.isVisible()) {
        if (registered) view.hide();
    } else {
        view.show();
        view.raise();
    }
}

void DesktopControls::selectAction(const QString &action)
{
    menu.hide();
    if (action == "visibility") toggleVisible();
    else if (action == "exit") emit exitRequested();
    else if (action == "refresh") emit refreshRequested();
    else if (action == "date") {
        auto *tablet = view.rootObject()->findChild<QQuickItem *>("tablet");
        if (tablet) tablet->setProperty("showDate", !tablet->property("showDate").toBool());
    } else if (action == "sound") {
        docking.setSoundEnabled(!view.rootObject()->property("soundEnabled").toBool());
    } else if (action == "hit") {
        if (!view.isVisible()) toggleVisible();
        QMetaObject::invokeMethod(view.rootObject(), "showHit", Q_ARG(QVariant, 3), Q_ARG(QVariant, false));
    } else if (action == "demo") {
        if (!view.isVisible()) toggleVisible();
        QMetaObject::invokeMethod(view.rootObject(), "dropCoffee");
    }
}
