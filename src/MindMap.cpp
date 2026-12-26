#include "MindMap.h"
#include <QtWidgets>
#include <QSqlQuery>
#include <QSqlError>

namespace {
bool dark(){return qApp->styleHints()->colorScheme()==Qt::ColorScheme::Dark;}
QString nodeText(QWidget* owner,const QString& initial={},bool independent=false){
    QDialog dialog(owner,Qt::Dialog|Qt::FramelessWindowHint);
    dialog.setAttribute(Qt::WA_TranslucentBackground);
    dialog.setFixedWidth(304);
    const bool adding=initial.isNull();
    dialog.setWindowTitle(independent?"新建独立主题":adding?"添加子节点":"编辑节点");
    QVBoxLayout outer(&dialog);
    outer.setContentsMargins(0,0,0,0);
    auto* panel=new QFrame;
    panel->setObjectName("nodePanel");
    outer.addWidget(panel);
    auto* layout=new QVBoxLayout(panel);
    layout->setContentsMargins(20,18,20,18);
    layout->setSpacing(16);
    layout->addWidget(new QLabel(dialog.windowTitle()));
    auto* field=new QLineEdit(initial);
    field->setPlaceholderText("输入节点内容");
    field->setAccessibleName("节点内容");
    field->setClearButtonEnabled(true);
    field->selectAll();
    layout->addWidget(field);
    auto* row=new QHBoxLayout;
    row->addStretch();
    row->setSpacing(8);
    auto* cancel=new QPushButton("取消");
    auto* save=new QPushButton(adding?"添加":"保存");
    cancel->setAutoDefault(false);
    save->setDefault(true);
    save->setObjectName("confirm");
    row->addWidget(cancel);
    row->addWidget(save);
    layout->addLayout(row);
    dialog.setStyleSheet(QString(R"(
        QFrame#nodePanel{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 %1,stop:1 %2);border:1px solid rgba(155,173,209,85);border-radius:19px;}
        QLabel{font:600 17px 'Microsoft YaHei UI';color:%3;}
        QLineEdit{font:14px 'Microsoft YaHei UI';color:%3;background:rgba(135,156,192,32);padding:9px 11px;border:1px solid transparent;border-radius:10px;selection-background-color:#407bea;}
        QLineEdit:focus{border-color:#669eff;}
        QPushButton{font:14px 'Microsoft YaHei UI';background:rgba(128,148,184,38);color:%3;border:0;border-radius:14px;padding:6px 17px;}
        QPushButton:hover{background:rgba(128,148,184,70);}
        QPushButton#confirm{background:#387bf4;color:white;}
        QPushButton#confirm:hover{background:#5492ff;}
        QPushButton#confirm:disabled{background:rgba(65,126,227,105);color:%3;}
    )").arg(dark()?"#35435b":"#ffffff",dark()?"#1c2537":"#edf3fc",dark()?"#f1f5ff":"#203047"));
    auto validate=[=]{save->setEnabled(!field->text().trimmed().isEmpty());};
    QObject::connect(field,&QLineEdit::textChanged,&dialog,validate);
    validate();
    QObject::connect(cancel,&QPushButton::clicked,&dialog,&QDialog::reject);
    QObject::connect(save,&QPushButton::clicked,&dialog,&QDialog::accept);
    field->setFocus();
    return dialog.exec()==QDialog::Accepted?field->text().trimmed():QString();
}
class Card : public QGraphicsItem {
public:
    QString title;
    QColor color;
    bool root;
    Card(QString text,QColor accent,bool main):title(text),color(accent),root(main){
        setFlags(ItemIsSelectable|ItemIsMovable);
        setCursor(Qt::OpenHandCursor);
        setToolTip(title.toHtmlEscaped());
    }
    QRectF boundingRect() const override {
        return root?QRectF(-101,-35,202,70):QRectF(-90,-30,180,60);
    }
    void paint(QPainter* p,const QStyleOptionGraphicsItem*,QWidget*) override{
        auto box=boundingRect().adjusted(4,4,-4,-6);
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(0,0,0,32));
        p->drawRoundedRect(box.translated(0,4),15,15);
        QLinearGradient fill(box.topLeft(),box.bottomRight());
        fill.setColorAt(0,root?"#518cff":dark()?"#303e54":"#ffffff");
        fill.setColorAt(1,root?"#5054cc":dark()?"#232e42":"#eff4fa");
        p->setBrush(fill);
        p->setPen(QPen(isSelected()?color:QColor(145,164,197,90),isSelected()?2.5:1));
        p->drawRoundedRect(box,15,15);
        if(!root){
            p->setPen(Qt::NoPen);
            p->setBrush(color);
            p->drawEllipse(QPointF(box.left()+16,-1),4,4);
        }
        QFont f("Microsoft YaHei UI");
        f.setPixelSize(root?17:14);
        f.setWeight(root?QFont::DemiBold:QFont::Medium);
        p->setFont(f);
        p->setPen(root||dark()?Qt::white:QColor("#192c46"));
        auto area=box.adjusted(root?12:28,0,-12,0);
        p->drawText(area,Qt::AlignVCenter|(root?Qt::AlignHCenter:Qt::AlignLeft),
                    p->fontMetrics().elidedText(title,Qt::ElideRight,int(area.width())));
    }
};
bool sql(QString query,QVariantList args){
    QSqlQuery q;
    q.prepare(query);
    for(auto v:args) q.addBindValue(v);
    if(q.exec()) return true;
    qWarning()<<q.lastError();
    return false;
}
}

MindMap::MindMap(QWidget* parent):QGraphicsView(parent){
    setScene(&canvas);
    setRenderHint(QPainter::Antialiasing);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setViewportUpdateMode(FullViewportUpdate);
}
void MindMap::drawBackground(QPainter* p,const QRectF&){
    p->save();
    p->resetTransform();
    p->setPen(Qt::NoPen);
    p->setBrush(dark()?QColor(10,18,33,105):QColor(230,239,251,125));
    p->drawRoundedRect(viewport()->rect(),16,16);
    p->setBrush(dark()?QColor(200,218,255,40):QColor(49,80,130,42));
    for(int x=14;x<viewport()->width();x+=26)
        for(int y=14;y<viewport()->height();y+=26) p->drawEllipse(QPointF(x,y),1,1);
    p->restore();
}
void MindMap::fit(){
    if(cards.isEmpty() || viewport()->width()<100) return;
    auto bounds=canvas.itemsBoundingRect().adjusted(-44,-44,44,44);
    setSceneRect(bounds.adjusted(-100000,-100000,100000,100000));
    resetTransform();
    qreal factor=qMin(1.,qMin((viewport()->width()-4)/bounds.width(),(viewport()->height()-4)/bounds.height()));
    if(factor>0) scale(factor,factor);
    centerOn(bounds.center());
}
void MindMap::resizeEvent(QResizeEvent* e){
    QGraphicsView::resizeEvent(e);
    fit();
}
void MindMap::links(){
    for(auto id:edges.keys()){
        auto a=cards[parents[id]]->pos(), b=cards[id]->pos();
        QPainterPath path(a);
        qreal mid=(a.x()+b.x())/2;
        path.cubicTo(mid,a.y(),mid,b.y(),b.x(),b.y());
        edges[id]->setPath(path);
    }
}
void MindMap::reload(){
    int selected=canvas.selectedItems().value(0)?canvas.selectedItems().first()->data(0).toInt():0;
    cards.clear(); edges.clear(); parents.clear(); canvas.clear();
    QSqlQuery q;
    q.prepare("SELECT id,title,x,y,parent_id FROM nodes WHERE topic=? ORDER BY id");
    q.addBindValue(topic);
    if(!q.exec()){qWarning()<<q.lastError();return;}
    const QColor paletteColors[]={"#64abff","#37c5a2","#fbad58","#b398ff","#f67f98"};
    int branch=0;
    QMap<int,QColor> colors;
    while(q.next()){
        int id=q.value(0).toInt(), parent=q.value(4).toInt();
        if(cards.isEmpty()) root=id;
        if(!cards.contains(parent)) parent=0;
        QColor color=!parent?QColor("#91caff"):!parents.contains(parent)?paletteColors[branch++%5]:colors[parent];
        colors[id]=color;
        auto* card=new Card(q.value(1).toString(),color,!parent);
        canvas.addItem(card);
        cards[id]=card;
        card->setPos(q.value(2).toDouble(),q.value(3).toDouble());
        card->setData(0,id);
        card->setSelected(id==selected);
        if(parent){
            parents[id]=parent;
            auto* edge=canvas.addPath(QPainterPath(),QPen(color,2.5));
            edge->setZValue(-1);
            edge->setAcceptedMouseButtons(Qt::NoButton);
            edges[id]=edge;
        }
    }
    links();fit();
}
void MindMap::clearBranches(){
    int center=canvas.selectedItems().isEmpty()?root:canvas.selectedItems().first()->data(0).toInt();
    while(parents.contains(center))center=parents.value(center);
    int count=0;
    for(int id:parents.keys()){
        while(parents.contains(id)) id=parents.value(id);
        if(id==center) ++count;
    }
    if(!count){QMessageBox::information(this,"清空","当前只有中心主题。");return;}
    QMessageBox box(QMessageBox::Warning,"清空思维导图",
        QString("确定清空「%2」的 %1 个分支节点？\n保留中心主题，删除后无法撤销。").arg(count).arg(static_cast<Card*>(cards[center])->title),QMessageBox::NoButton,this);
    auto* cancel=box.addButton("取消",QMessageBox::RejectRole);
    auto* clear=box.addButton("清空",QMessageBox::DestructiveRole);
    box.setDefaultButton(cancel);
    box.setEscapeButton(cancel);
    box.exec();
    if(box.clickedButton()!=clear) return;
    if(sql("WITH RECURSIVE branch(id) AS (SELECT id FROM nodes WHERE topic=? AND parent_id=? UNION SELECT n.id FROM nodes n JOIN branch b ON n.parent_id=b.id WHERE n.topic=?) DELETE FROM nodes WHERE id IN (SELECT id FROM branch)",{topic,center,topic})) reload();
    else QMessageBox::warning(this,"清空失败","请检查数据库是否可写。");
}
void MindMap::addNode(){
    if(cards.isEmpty()) return;
    auto text=nodeText(this);
    if(text.isEmpty()) return;
    int parent=canvas.selectedItems().isEmpty()?root:canvas.selectedItems().first()->data(0).toInt();
    int base=parent;
    while(parents.contains(base)) base=parents.value(base);
    int side=cards[parent]->x()<cards[base]->x()?-1:1;
    if(parent==base && parents.values().count(base)%2) side=-1;
    QPointF pos=cards[parent]->pos()+QPointF(side*245,0);
    for(int i=0;;++i){
        bool free=true;
        for(auto* other:cards) if(other->sceneBoundingRect().intersects(QRectF(pos-QPointF(100,36),QSizeF(200,72)))){free=false;break;}
        if(free) break;
        pos.setY(cards[parent]->y()+(i%2?-1:1)*(1+i/2)*84);
    }
    if(sql("INSERT INTO nodes(title,x,y,parent_id,topic) VALUES(?,?,?,?,?)",{text,pos.x(),pos.y(),parent,topic})) reload();
    else QMessageBox::warning(this,"添加失败","无法保存节点。");
}
void MindMap::mouseDoubleClickEvent(QMouseEvent* e){
    auto* card=dynamic_cast<Card*>(itemAt(e->pos()));
    if(!card){addNode();return;}
    int id=card->data(0).toInt();

    auto text=nodeText(this,card->title);
    if(!text.isEmpty() && sql("UPDATE nodes SET title=? WHERE topic=? AND id=?",{text,topic,id})) reload();
}
void MindMap::contextMenuEvent(QContextMenuEvent* e){
    auto* card=dynamic_cast<Card*>(itemAt(e->pos()));
    canvas.clearSelection();
    if(card) card->setSelected(true);
    int id=card?card->data(0).toInt():root;
    QMenu menu(this);
    menu.setWindowFlags(Qt::Popup|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint);
    menu.setAttribute(Qt::WA_TranslucentBackground);
    menu.setStyleSheet(QString(R"(
        QMenu{background:%1;color:%2;border:1px solid rgba(154,174,205,80);border-radius:14px;padding:6px;font:14px 'Microsoft YaHei UI';}
        QMenu::item{padding:8px 24px 8px 12px;border-radius:9px;}
        QMenu::item:selected{background:rgba(88,146,242,56);}
        QMenu::separator{height:1px;background:rgba(145,164,195,60);margin:4px 9px;}
    )").arg(dark()?"#293448":"#f7faff",dark()?"#f4f7ff":"#203047"));
    const auto origin=mapToScene(e->pos());
    auto* add=menu.addAction(card?"＋   添加子节点":"＋   新建独立主题");
    QAction *edit=nullptr,*remove=nullptr;
    if(card){
        edit=menu.addAction("✎   编辑节点");
        if(parents.contains(id) || (id!=root && !parents.values().contains(id))){
            menu.addSeparator();
            remove=menu.addAction(parents.contains(id)?"−   删除并保留下级":"−   删除独立主题");
        }
    }
    auto* action=menu.exec(e->globalPos());
    if(!action)return;
    if(action==add){
        if(card){addNode();return;}
        const auto text=nodeText(this,{},true);
        if(text.isEmpty())return;
        const auto oldCenter=mapToScene(viewport()->rect().center());
        const auto oldTransform=transform();
        QSqlQuery insert;
        insert.prepare("INSERT INTO nodes(title,x,y,parent_id,topic) VALUES(?,?,?,NULL,?)");
        insert.addBindValue(text);insert.addBindValue(origin.x());insert.addBindValue(origin.y());insert.addBindValue(topic);
        if(!insert.exec()){QMessageBox::warning(this,"新建失败","无法保存独立主题。");return;}
        int created=insert.lastInsertId().toInt();
        reload();
        setTransform(oldTransform);
        centerOn(oldCenter);
        if(auto* node=cards.value(created)){
            node->setSelected(true);
            ensureVisible(node,12,12);
        }
        return;
    }
    if(action==edit){
        auto text=nodeText(this,card->title);
        if(!text.isEmpty() && sql("UPDATE nodes SET title=? WHERE topic=? AND id=?",{text,topic,id}))reload();
        return;
    }
    if(action==remove){
        auto db=QSqlDatabase::database();
        if(db.transaction() && sql("UPDATE nodes SET parent_id=? WHERE topic=? AND parent_id=?",{parents.value(id),topic,id})
            && sql("DELETE FROM nodes WHERE topic=? AND id=?",{topic,id}) && db.commit()) reload();
        else {db.rollback();QMessageBox::warning(this,"删除失败","无法保存修改。");}
    }
}
void MindMap::wheelEvent(QWheelEvent* e){
    if(panning || canvas.mouseGrabberItem()){e->accept();return;}
    const auto cursor=e->position().toPoint();
    const QPointF anchor=mapToScene(cursor);
    const qreal steps=e->angleDelta().y()?e->angleDelta().y()/120.:e->pixelDelta().y()/100.;
    const qreal current=transform().m11();
    const qreal target=qBound(qMin(0.08,current),current*qPow(1.15,steps),3.);
    if(!qFuzzyCompare(target,current)){
        scale(target/current,target/current);
        const QPoint offset=mapFromScene(anchor)-cursor;
        horizontalScrollBar()->setValue(horizontalScrollBar()->value()+offset.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value()+offset.y());
    }
    e->accept();
}
void MindMap::mousePressEvent(QMouseEvent* e){
    if(e->button()==Qt::LeftButton && !dynamic_cast<Card*>(itemAt(e->pos()))){
        panning=true;
        lastPan=e->pos();
        viewport()->setCursor(Qt::ClosedHandCursor);
        e->accept();
        return;
    }
    QGraphicsView::mousePressEvent(e);
}
void MindMap::mouseMoveEvent(QMouseEvent* e){
    if(panning){
        const auto delta=e->pos()-lastPan;
        lastPan=e->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value()-delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value()-delta.y());
        e->accept();
        return;
    }
    QGraphicsView::mouseMoveEvent(e);
    if(!(e->buttons()&Qt::LeftButton)) return;
    const auto visible=mapToScene(viewport()->rect().adjusted(8,8,-8,-8)).boundingRect();
    for(auto* card:canvas.selectedItems()){
        auto half=card->boundingRect().bottomRight();
        card->setPos(qBound(visible.left()+half.x(),card->x(),visible.right()-half.x()),
                     qBound(visible.top()+half.y(),card->y(),visible.bottom()-half.y()));
        moved=true;
    }
    links();
}
void MindMap::mouseReleaseEvent(QMouseEvent* e){
    if(panning && e->button()==Qt::LeftButton){
        panning=false;
        viewport()->unsetCursor();
        e->accept();
        return;
    }
    QGraphicsView::mouseReleaseEvent(e);
    if(moved){moved=false;persistPositions();}
}
void MindMap::persistPositions(){
    auto db=QSqlDatabase::database();
    bool ok=db.transaction();
    for(auto id:cards.keys()) ok=ok&&sql("UPDATE nodes SET x=?,y=? WHERE topic=? AND id=?",{cards[id]->x(),cards[id]->y(),topic,id});
    if(!ok || !db.commit()){
        db.rollback();reload();
        QMessageBox::warning(this,"保存失败","已恢复上次保存的位置。");
    }
}
void MindMap::autoLayout(){
    if(cards.isEmpty()) return;
    // 按叶子数量平衡左右两侧，每棵子树占独立的纵向区间。
    QMap<int,QList<int>> children;
    for(int id:parents.keys()) children[parents[id]].append(id);
    QMap<int,int> weight;
    for(auto it=cards.constEnd();it!=cards.constBegin();){
        --it; int id=it.key();
        weight[id]=qMax(1,weight[id]);
        if(parents.contains(id)) weight[parents[id]]+=weight[id];
    }
    qreal top=0;
    for(int base:cards.keys()){
    if(parents.contains(base))continue;
    QList<int> sides[2];
    int totals[2]={};
    for(int id:children[base]){
        int side=totals[0]<=totals[1]?0:1;
        sides[side].append(id);
        totals[side]+=weight[id];
    }
    const qreal half=43.*qMax(1,qMax(totals[0],totals[1]));
    const qreal mid=top+half;
    cards[base]->setPos(0,mid);
    std::function<void(const QList<int>&,int,qreal)> place=[&](const QList<int>& ids,int level,qreal y){
        for(int id:ids){
            cards[id]->setPos(level*244,y+weight[id]*43.);
            place(children[id],level+(level>0?1:-1),y);
            y+=weight[id]*86.;
        }
    };
    place(sides[0],1,mid-43.*totals[0]);
    place(sides[1],-1,mid-43.*totals[1]);
    top=mid+half+86;
    }
    links();persistPositions();fit();
}

void MindMap::setTopic(int topicId,const QString& title){
    topic=topicId;
    QSqlQuery rootQuery;rootQuery.prepare("SELECT id FROM nodes WHERE topic=? ORDER BY id LIMIT 1");rootQuery.addBindValue(topic);
    if(!rootQuery.exec()) return;
    if(!rootQuery.next()){QSqlQuery insert;insert.prepare("INSERT INTO nodes(title,x,y,topic) VALUES(?,0,0,?)");insert.addBindValue(title);insert.addBindValue(topic);insert.exec();}

    reload();
}







