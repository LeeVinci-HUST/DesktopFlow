#pragma once

#include <windows.h>
#include <QPoint>
#include <QString>

// 查找 Explorer 壁纸层；找不到时由调用方保持窗口隐藏。
HWND findDesktopHost();
bool attachToDesktop(HWND widget, HWND host);
QPoint desktopPosition(HWND widget,const QString& display,qreal scale,int width,bool tucked,bool primary);
