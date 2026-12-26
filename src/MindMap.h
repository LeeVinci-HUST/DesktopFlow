#pragma once
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QSqlDatabase>

class MindMap : public QGraphicsView {
public:
    explicit MindMap(QWidget* parent = nullptr);
    void reload();
    void addNode();
    void autoLayout();
    void setTopic(int topicId,const QString& title);
    void clearBranches();
    void fit();
protected:
    void resizeEvent(QResizeEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void drawBackground(QPainter*,const QRectF&) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
private:
    QGraphicsScene canvas;
    int topic=0,root=0;
    bool panning=false;
    QPoint lastPan;
    bool moved=false;
    QMap<int,QGraphicsItem*> cards;
    QMap<int,QGraphicsPathItem*> edges;
    QMap<int,int> parents;
    void links();
    void persistPositions();
};



