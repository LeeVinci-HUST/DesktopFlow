#include "DesktopHost.h"

#include <QDebug>
#include <cwchar>
#include <QRect>

namespace {
DWORD explorerPid(HWND progman) {
    DWORD pid = 0;
    GetWindowThreadProcessId(progman, &pid);
    return pid;
}

bool isExplorerWindow(HWND hwnd, DWORD pid) {
    DWORD candidate = 0;
    GetWindowThreadProcessId(hwnd, &candidate);
    return candidate == pid && candidate != 0;
}

struct Search { HWND host = nullptr; DWORD pid = 0; };

BOOL CALLBACK inspectTopLevel(HWND hwnd, LPARAM value) {
    auto& search = *reinterpret_cast<Search*>(value);
    if (!isExplorerWindow(hwnd, search.pid)) return TRUE;
    // 桌面列表覆盖整个壁纸层。作为列表子窗口才能直接收到鼠标输入。
    const HWND view=FindWindowExW(hwnd,nullptr,L"SHELLDLL_DefView",nullptr);
    if(!view || !isExplorerWindow(view,search.pid)) return TRUE;
    const HWND icons=FindWindowExW(view,nullptr,L"SysListView32",nullptr);
    if(icons && IsWindowVisible(icons) && isExplorerWindow(icons,search.pid)){
        search.host=icons;
        return FALSE;
    }    return TRUE;
}
}

HWND findDesktopHost() {
    HWND progman = FindWindowW(L"Progman", nullptr);
    if (!progman) return nullptr;
    const DWORD pid = explorerPid(progman);
    if (!pid) return nullptr;

    DWORD_PTR ignored = 0;
    if(!SendMessageTimeoutW(progman, 0x052C, 0xD, 0x1,
                        SMTO_NORMAL | SMTO_ABORTIFHUNG, 1000, &ignored)) qWarning()<<"WorkerW creation request failed"<<GetLastError();

    Search search{nullptr, pid};
    EnumWindows(inspectTopLevel, reinterpret_cast<LPARAM>(&search));
    return search.host;
}
bool attachToDesktop(HWND widget, HWND host) {
    if (!widget || !host || !IsWindow(host)) return false;
    SetLastError(0);
    const LONG_PTR style = GetWindowLongPtrW(widget, GWL_STYLE);
    if (!style && GetLastError()) return false;
    SetLastError(0);
    if (!SetWindowLongPtrW(widget, GWL_STYLE, (style & ~(WS_POPUP|WS_CAPTION|WS_THICKFRAME|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX)) | WS_CHILD) &&
        GetLastError()) return false;
    SetLastError(0);
    HWND previous = SetParent(widget, host);
    if (!previous && GetLastError()) {qWarning()<<"SetParent failed"<<GetLastError();SetWindowLongPtrW(widget,GWL_STYLE,style);return false;}
    if(!SetWindowPos(widget, HWND_BOTTOM, 0, 0, 0, 0,
                        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED)) {qWarning()<<"SetWindowPos failed"<<GetLastError();return false;}return true;
}

namespace {
struct MonitorSearch {QString name;RECT work{};bool found=false;bool primary=false;};
BOOL CALLBACK findMonitor(HMONITOR monitor,HDC,LPRECT,LPARAM value){
    auto& search=*reinterpret_cast<MonitorSearch*>(value);MONITORINFOEXW info{};info.cbSize=sizeof(info);
    if(!GetMonitorInfoW(monitor,&info)){qWarning()<<"GetMonitorInfo failed"<<GetLastError();return TRUE;}
    DISPLAY_DEVICEW device{};device.cb=sizeof(device);const bool hasDevice=EnumDisplayDevicesW(info.szDevice,0,&device,0);
    if(QString::fromWCharArray(info.szDevice)==search.name || (hasDevice&&QString::fromWCharArray(device.DeviceString)==search.name) || (search.primary&&(info.dwFlags&MONITORINFOF_PRIMARY))){search.work=info.rcWork;search.found=true;return FALSE;}return TRUE;
}
}
QPoint desktopPosition(HWND widget,const QString& display,qreal scale,int width,bool tucked,bool primary){
    MonitorSearch search{display,{},false,primary};EnumDisplayMonitors(nullptr,nullptr,findMonitor,reinterpret_cast<LPARAM>(&search));
    if(!search.found||scale<=0){qWarning()<<"Monitor coordinate lookup failed"<<display;return {};}
    POINT point{search.work.right-qRound((tucked?12:width+24)*scale),search.work.top+qRound(40*scale)};
    if(HWND parent=GetParent(widget)){SetLastError(0);if(!MapWindowPoints(nullptr,parent,&point,1)&&GetLastError()){qWarning()<<"MapWindowPoints failed"<<GetLastError();return {};}}
    return {qRound(point.x/scale),qRound(point.y/scale)};
}

