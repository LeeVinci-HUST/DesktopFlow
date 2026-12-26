#pragma once
#include <QImage>
#include <QRect>
#include <QString>

// 仅解码 Shell 缓存，不读取用户选择的原始图片。
struct WallpaperFrame { QImage image; QString key; };
WallpaperFrame renderWallpaper(const QSize& size,const QRect& screen,int screenIndex);
