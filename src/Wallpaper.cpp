#include "Wallpaper.h"
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QImageReader>
#include <QPainter>
#include <QSettings>
#include <QStandardPaths>
#include <limits>

WallpaperFrame renderWallpaper(const QSize& size,const QRect& screen,int screenIndex){
    const QString folder=qEnvironmentVariable("APPDATA")+"/Microsoft/Windows/Themes/CachedFiles";
    const auto files=QDir(folder).entryInfoList({"CachedImage_*"},QDir::Files,QDir::Time);
    QFileInfo selected;double best=std::numeric_limits<double>::max();
    for(const auto& file:files){QImageReader reader(file.absoluteFilePath());const QSize imageSize=reader.size();if(!imageSize.isValid()) continue;
        double score=qAbs(double(imageSize.width())/imageSize.height()-double(screen.width())/screen.height());
        if(file.fileName().contains(QString("_%1_%2_").arg(screen.width()).arg(screen.height()))) score-=10;
        if(file.fileName().contains(QString("_%1.").arg(screenIndex))) score-=1;
        if(score<best){best=score;selected=file;}}
    WallpaperFrame frame;frame.image=QImage(size,QImage::Format_RGB32);frame.image.fill(QColor("#d9e1eb"));
    if(selected.filePath().isEmpty()) return frame;
    frame.key=selected.absoluteFilePath()+QString::number(selected.lastModified().toMSecsSinceEpoch())+QString::number(selected.size())+QString("/%1/%2").arg(size.width()).arg(size.height());
    static thread_local WallpaperFrame cached;
    if(cached.key==frame.key) return cached;
    QImageReader reader(selected.absoluteFilePath());reader.setAutoTransform(true);const QImage source=reader.read();if(source.isNull()) return frame;
    // 缓存通常已包含裁剪和填充，尺寸吻合时直接映射。
    QPainter painter(&frame.image);painter.setRenderHint(QPainter::SmoothPixmapTransform);
    if(source.size()==screen.size()){painter.drawImage(QRect(QPoint(),size),source);painter.end();cached=frame;return frame;}
    QSettings desktop("HKEY_CURRENT_USER\\Control Panel\\Desktop",QSettings::NativeFormat);
    const int style=desktop.value("WallpaperStyle",10).toInt();
    if(desktop.value("TileWallpaper",0).toInt()){
        for(int y=0;y<size.height();y+=source.height()) for(int x=0;x<size.width();x+=source.width()) painter.drawImage(x,y,source);
    }else if(style==2){painter.drawImage(QRect(QPoint(),size),source);}
    else {QSize scaled=source.size();if(style!=0) scaled.scale(size,style==6?Qt::KeepAspectRatio:Qt::KeepAspectRatioByExpanding);
        painter.drawImage(QRect(QPoint((size.width()-scaled.width())/2,(size.height()-scaled.height())/2),scaled),source);}
    painter.end();cached=frame;return frame;
}
