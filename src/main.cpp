#include <QHeaderView>
#include <QTableView>
#include <QGraphicsItem>
#include <QStackedWidget>
#include <QTextEdit>
#include <QTextBlock>
#include <QSyntaxHighlighter>
#include <QSaveFile>
#include <QTabBar>
#include "DesktopHost.h"
#include "MindMap.h"
#include "Wallpaper.h"
#include "CrashHandler.h"
#include <QtConcurrent>
#include <QFutureWatcher>
#include <QStyleHints>
#include <QApplication>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTimeEdit>
#include <QVBoxLayout>
#include <QWidget>
#include <QTextCharFormat>
#include <QSettings>
#include <QTimer>
#include <QGuiApplication>
#include <QScreen>
#include <QCursor>
#include <QCoreApplication>
#include <QPainterPath>
#include <QPainter>
#include <QFileInfoList>
#include <QFile>
#include <QDateTime>
#include <QTextStream>
#include <QMutex>
#include <QMutexLocker>
#include <QPropertyAnimation>
#include <QElapsedTimer>
#include <QMap>
#include <QSystemTrayIcon>
#include <QStyle>
#include <QSpinBox>
#include <QPointer>
#include <QLockFile>
#include <QAbstractItemView>
#include <QMoveEvent>

namespace {


class NavButton : public QPushButton {
public:
    explicit NavButton(QString label):QPushButton(label){setCursor(Qt::PointingHandCursor);}
    void paintEvent(QPaintEvent*) override{
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(width()/2.,height()/2.);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(142,161,194,isDown()?98:underMouse()?70:32));
        p.drawEllipse(QPointF(),height()/2.,height()/2.);
        auto color=palette().buttonText().color();
        p.setBrush(color);
        if(text()=="⋯"){
            for(int x:{-5,0,5})p.drawEllipse(QPointF(x,0),1.15,1.15);
        }else if(text()=="●")p.drawEllipse(QPointF(),3.5,3.5);
        else{
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(color,1.6,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            if(text()=="‹")p.scale(-1,1);
            p.drawPolyline(QPolygonF{{-2,-4},{2,0},{-2,4}});
        }
    }
};
class MonthLabel : public QLabel {
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setPen(palette().windowText().color());
        const auto ink=QFontMetricsF(font()).tightBoundingRect(text());
        p.drawText(QPointF(-ink.left(),height()/2.+0.5-ink.center().y()),text());
    }
};
class Calendar : public QCalendarWidget {
public:
        struct Span {QDate start,end; int lane,priority; QString title;};
    QList<Span> spans;
    QMap<QDate,int> overflow;
    void refreshCells(){updateCells();}
protected:
    void paintCell(QPainter* painter,const QRect& rect,QDate date) const override {
        painter->save(); painter->setRenderHint(QPainter::Antialiasing);
        const QPointF center=QPointF(QRectF(rect).center().x(),rect.top()+14);
        const QRectF circle(center-QPointF(11,11),QSizeF(22,22));
        if(date==QDate::currentDate()){painter->setPen(Qt::NoPen);painter->setBrush(QColor("#3478f6"));painter->drawEllipse(circle);}
        if(date==selectedDate() && date!=QDate::currentDate()){painter->setPen(QPen(QColor("#3478f6"),1.5));painter->setBrush(Qt::NoBrush);painter->drawEllipse(circle.adjusted(-1,-1,1,1));}
        painter->setPen(date==QDate::currentDate()?QColor(Qt::white):(date.month()==monthShown()?palette().color(QPalette::Text):QColor("#8b95a5")));
        const QString digits=QString::number(date.day());
        const QFontMetricsF metrics(painter->font());
        // 水平按字形居中，同一行的数字共用基线。
        painter->drawText(center-QPointF(metrics.tightBoundingRect(digits).center().x(),
                                        metrics.tightBoundingRect("08").center().y()),digits);
        const bool night=qApp->styleHints()->colorScheme()==Qt::ColorScheme::Dark;
        const QColor colors[]={night?"#72e0c0":"#098568",night?"#8ec5ff":"#2668c9",night?"#ff9c90":"#ca4541"};
        // 按周裁出连续的日程条，使用真实列宽保证文字跨格时对齐。
        const auto* table=findChild<QTableView*>();
        painter->setClipRect(rect,Qt::IntersectClip);
        auto font=painter->font();
        font.setPixelSize(9);
        font.setWeight(QFont::Medium);
        painter->setFont(font);
        for(const auto& span:spans){
            if(date<span.start || date>span.end) continue;
            int col=date.dayOfWeek()%7;
            int first=col-qMin(col,int(span.start.daysTo(date)));
            int last=col+qMin(6-col,int(date.daysTo(span.end)));
            qreal left=rect.left()+2,right=rect.right()-1;
            for(int i=first;i<col;++i) left-=table->columnWidth(i);
            for(int i=col+1;i<=last;++i) right+=table->columnWidth(i);
            QRectF strip(left+1,rect.top()+28+span.lane*12,right-left-2,10);
            QColor accent=colors[span.priority];
            QColor fill=accent.lighter(night?120:195);
            fill.setAlpha(144);
            painter->setPen(Qt::NoPen);
            painter->setBrush(fill);
            painter->drawRoundedRect(strip,3,3);
            painter->setBrush(accent.darker(155));
            painter->drawRoundedRect(QRectF(left+4,strip.top()+2,1.5,6),1,1);
            painter->setPen(QColor("#101d32"));
            auto label=strip.adjusted(7,-2,-2,2);
            painter->drawText(label,Qt::AlignVCenter|Qt::AlignLeft,painter->fontMetrics().elidedText(span.title,Qt::ElideRight,int(label.width())));
        }
        if(overflow.value(date)){
            font.setPixelSize(9);
            painter->setFont(font);
            painter->setPen(palette().text().color());
            painter->drawText(QPointF(center.x()+13,center.y()+3),"+"+QString::number(overflow.value(date)));
        }
        painter->restore();
    }
};
void writeLog(QtMsgType type,const QMessageLogContext&,const QString& message) {
    static QMutex mutex; QMutexLocker lock(&mutex);
    const QString folder=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/log";
    if(!QDir().mkpath(folder)) return;
    QFile file(folder+"/desktopflow.log");
    if(file.open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Text)) {
        QTextStream out(&file);
        out << QDateTime::currentDateTime().toString(Qt::ISODate) << ' ' << int(type) << ' ' << message << '\n';
    }
}
struct Task { int id; QString title; QDate day; QString time; int priority; bool done; QDate end; };
class Store {
public:
    bool open(bool test=false) {
        const QString root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (!QDir().mkpath(root)) return false;
        auto db = QSqlDatabase::addDatabase("QSQLITE");
        db.setDatabaseName(test?":memory:":root + "/desktopflow.sqlite");
        if (!db.open()) return false;
        QSqlQuery q;
        if(!q.exec("CREATE TABLE IF NOT EXISTS tasks(id INTEGER PRIMARY KEY,title TEXT NOT NULL,day TEXT NOT NULL,time TEXT,priority INTEGER NOT NULL,done INTEGER NOT NULL DEFAULT 0,type TEXT NOT NULL DEFAULT '任务')") ||
           !q.exec("CREATE TABLE IF NOT EXISTS nodes(id INTEGER PRIMARY KEY,title TEXT NOT NULL,x REAL NOT NULL,y REAL NOT NULL,parent_id INTEGER)")) return false;
        QSqlQuery columns("PRAGMA table_info(tasks)");
        bool hasEnd=false;
        while(columns.next()) if(columns.value(1).toString()=="end_day") hasEnd=true;
        if(!hasEnd && !q.exec("ALTER TABLE tasks ADD COLUMN end_day TEXT")) return false;
        QSqlQuery nodeColumns("PRAGMA table_info(nodes)");bool hasTopic=false;
        while(nodeColumns.next()) if(nodeColumns.value(1).toString()=="topic") hasTopic=true;
        return hasTopic || q.exec("ALTER TABLE nodes ADD COLUMN topic INTEGER NOT NULL DEFAULT 0");
    }
    QList<Task> tasks(QDate day) {
        QList<Task> result; QSqlQuery q;
        q.prepare(day.isValid()?"SELECT id,title,day,time,priority,done,COALESCE(end_day,day) FROM tasks WHERE ? BETWEEN day AND COALESCE(end_day,day) ORDER BY done,priority DESC,time,id":"SELECT id,title,day,time,priority,done,COALESCE(end_day,day) FROM tasks ORDER BY day,done,priority DESC,time,id");
        if(day.isValid()) q.addBindValue(day.toString(Qt::ISODate));
        if (q.exec()) while (q.next()) result.append({q.value(0).toInt(),q.value(1).toString(),QDate::fromString(q.value(2).toString(),Qt::ISODate),q.value(3).toString(),q.value(4).toInt(),q.value(5).toBool(),QDate::fromString(q.value(6).toString(),Qt::ISODate)});
        return result;
    }
    bool save(const Task& t) {
        QSqlQuery q;
        q.prepare(t.id ? "UPDATE tasks SET title=?,day=?,time=?,priority=?,done=?,end_day=? WHERE id=?" : "INSERT INTO tasks(title,day,time,priority,done,end_day) VALUES(?,?,?,?,?,?)");
        q.addBindValue(t.title); q.addBindValue(t.day.toString(Qt::ISODate)); q.addBindValue(t.time); q.addBindValue(t.priority); q.addBindValue(t.done); q.addBindValue(qMax(t.day,t.end).toString(Qt::ISODate));
        if (t.id) q.addBindValue(t.id); return q.exec();
    }
    bool remove(int id) {
        QSqlQuery q;
        q.prepare("DELETE FROM tasks WHERE id=?");
        q.addBindValue(id);
        return q.exec();
    }
};
class AddButton : public QPushButton {
public:
    AddButton():QPushButton("+"){setCursor(Qt::PointingHandCursor);}
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QColor(255,255,255,72));
        p.setBrush(QColor(255,255,255,isDown()?86:underMouse()?62:28));
        p.drawEllipse(QRectF(rect()).adjusted(1,1,-1,-1));
        p.setPen(QPen(palette().buttonText(),1.8,Qt::SolidLine,Qt::RoundCap));
        p.drawLine(10,16,22,16);
        p.drawLine(16,10,16,22);
    }
};
class TaskDialog : public QDialog {
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        bool dark=qApp->styleHints()->colorScheme()==Qt::ColorScheme::Dark;
        QLinearGradient g(0,0,width(),height());
        g.setColorAt(0,dark?QColor(52,65,87,248):QColor(255,255,255,249));
        g.setColorAt(1,dark?QColor(27,36,54,246):QColor(235,242,252,248));
        p.setBrush(g);
        p.setPen(QColor(255,255,255,80));
        p.drawRoundedRect(QRectF(rect()).adjusted(.5,.5,-.5,-.5),19,19);
    }
public:
    QLineEdit title; QDateEdit day; QStackedWidget timeField; QTimeEdit time; QPushButton blank,clearTime; QComboBox priority; QDateEdit end; QPushButton span{"跨天"};
    TaskDialog(const Task& t, QWidget* parent) : QDialog(parent) {
        setWindowTitle(t.id ? QStringLiteral("编辑任务") : QStringLiteral("新建任务"));
        auto* form = new QFormLayout(this); setWindowFlags(Qt::Dialog|Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setFixedWidth(286);
        form->setContentsMargins(17,14,17,16);
        form->setSpacing(8);
        form->setHorizontalSpacing(14);
        form->setLabelAlignment(Qt::AlignLeft|Qt::AlignVCenter);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        setStyleSheet(R"(
            QDialog {background:transparent;}
            QLabel {font-size:13px;}
            QComboBox,QAbstractSpinBox,QLineEdit {font-size:13px;padding:4px 8px;border-radius:8px;background:rgba(140,163,198,34);}
            QAbstractSpinBox QLineEdit {padding:0;background:transparent;border:0;}
            QPushButton {padding:5px 14px;font-size:13px;border-radius:10px;}
        )");
        auto* top=new QHBoxLayout;
        auto* heading=new QLabel(windowTitle());
        heading->setStyleSheet("font-size:17px;font-weight:600;");
        auto* closeButton=new QPushButton("×");
        closeButton->setAutoDefault(false);
        closeButton->setToolTip("关闭");
        closeButton->setFixedSize(24,24);
        closeButton->setStyleSheet("font:18px 'Segoe UI';padding:0;border-radius:12px;");
        connect(closeButton,&QPushButton::clicked,this,&QDialog::reject);
        top->addWidget(heading);top->addStretch();top->addWidget(closeButton);
        form->addRow(top);
        title.setFocus();
        title.setPlaceholderText("要做什么？");title.setText(t.title); day.setCalendarPopup(true); day.setDate(t.day);
        time.setTime(t.time.isEmpty() ? QTime::currentTime() : QTime::fromString(t.time,"HH:mm"));
        priority.addItems({QStringLiteral("低"),QStringLiteral("普通"),QStringLiteral("高")}); priority.setCurrentIndex(t.priority);
        day.setDisplayFormat("yyyy/MM/dd");
        end.setDisplayFormat("yyyy/MM/dd");
        end.setCalendarPopup(true);
        end.setMaximumDate(day.maximumDate());
        span.setCheckable(true);
        span.setAutoDefault(false);
        span.setFixedSize(52,28);
        span.setStyleSheet("QPushButton{padding:0;border-radius:9px;font-size:13px;} QPushButton:checked{background:#397ef6;color:white;}");
        auto* dates=new QHBoxLayout;
        dates->setSpacing(6);dates->addWidget(&day,1);
        dates->addWidget(&span);
        form->addRow("任务",&title);
        auto* startLabel=new QLabel("日期");
        form->addRow(startLabel,dates);
        auto* finish=new QHBoxLayout;
        finish->setSpacing(6);
        auto* duration=new QLabel;
        duration->setFixedWidth(52);
        duration->setAlignment(Qt::AlignCenter);
        duration->setStyleSheet("font-size:12px;");
        finish->addWidget(&end,1);
        finish->addWidget(duration);
        form->addRow("结束",finish);
        auto updateDays=[this,duration]{
            const auto days=day.date().daysTo(end.date())+1;
            duration->setText(QString("%1 天").arg(days));
        };
        connect(&end,&QDateEdit::dateChanged,this,updateDays);
        auto* clockLabel=new QLabel("时间");
        auto refresh=[this,form,startLabel,clockLabel,finish,updateDays]{
            bool multi=span.isChecked();
            startLabel->setText(multi?"开始":"日期");
            clockLabel->setText(multi?"开始时间":"时间");
            form->setRowVisible(finish,multi);
            end.setMinimumDate(day.date().addDays(1));
            updateDays();span.setEnabled(day.date()<day.maximumDate() || multi);
            adjustSize();
        };
        end.setDate(t.end>t.day?t.end:t.day.addDays(1));
        span.setChecked(t.end>t.day);
        connect(&span,&QPushButton::toggled,this,refresh);
        connect(&day,&QDateEdit::dateChanged,this,[this,refresh]{
            if(day.date()==day.maximumDate())span.setChecked(false);
            refresh();
        });
        time.setDisplayFormat("HH:mm");
        blank.setAccessibleName("设置时间");
        blank.setToolTip("点击设置时间");
        blank.setAutoDefault(false);
        blank.setCursor(Qt::PointingHandCursor);
        blank.setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        blank.setStyleSheet("QPushButton{background:rgba(130,150,180,26);border:1px solid rgba(130,150,180,90);border-radius:8px;padding:0;} QPushButton:hover{border-color:#599eff;}");
        timeField.addWidget(&blank);
        auto* editor=new QWidget;
        auto* row=new QHBoxLayout(editor);
        row->setContentsMargins(0,0,0,0);
        row->setSpacing(2);
        row->addWidget(&time,1);
        clearTime.setText("×");
        clearTime.setToolTip("清除时间");
        clearTime.setAutoDefault(false);
        clearTime.setFixedSize(22,22);
        clearTime.setStyleSheet("padding:0;font-size:16px;");
        row->addWidget(&clearTime);
        timeField.addWidget(editor);
        timeField.setCurrentIndex(t.time.isEmpty()?0:1);
        connect(&blank,&QPushButton::clicked,this,[this]{
            time.setTime(QTime::currentTime());
            timeField.setCurrentIndex(1);
            time.setFocus();
            time.setSelectedSection(QDateTimeEdit::HourSection);
        });
        connect(&clearTime,&QPushButton::clicked,this,[this]{timeField.setCurrentIndex(0);});
        form->addRow(clockLabel,&timeField);
        form->addRow(QStringLiteral("优先级"),&priority);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,this); form->addRow(buttons);buttons->button(QDialogButtonBox::Ok)->setStyleSheet("background:#377ef6;color:white");buttons->button(QDialogButtonBox::Ok)->setText("保存");buttons->button(QDialogButtonBox::Cancel)->setText("取消");
        refresh();connect(buttons,&QDialogButtonBox::accepted,this,[this]{if(!title.text().trimmed().isEmpty()) accept();});
        connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
    }
    Task value(Task t) const { t.title=title.text().trimmed(); t.day=day.date(); t.time=timeField.currentIndex()==1?time.time().toString("HH:mm"):QStringLiteral(""); t.priority=priority.currentIndex(); t.end=span.isChecked()?end.date():t.day; return t; }
};
class EqualBar : public QTabBar {
    QSize tabSizeHint(int i) const override {return {width()/3+(i<width()%3?1:0),40};}
    QSize minimumTabSizeHint(int) const override {return {64,40};}
};
class Pages : public QTabWidget {
public:
    Pages(){
        setTabBar(new EqualBar);
        tabBar()->setExpanding(true);
        tabBar()->setUsesScrollButtons(false);
        setDocumentMode(true);tabBar()->setDrawBase(false);tabBar()->setExpanding(true);
    }
    void resizeEvent(QResizeEvent* e) override {
        tabBar()->setFixedWidth(width());
        QTabWidget::resizeEvent(e);
    }
};
class GraphWindow : public QDialog {
public:
    GraphWindow(){
        setWindowFlags(Qt::Dialog|Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setObjectName("mapWindow");setWindowTitle("思维导图");
        setModal(true);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        bool dark=qApp->styleHints()->colorScheme()==Qt::ColorScheme::Dark;
        p.setBrush(dark?QColor(22,31,46,176):QColor(246,250,255,238));
        p.setPen(QColor(255,255,255,95));
        p.drawRoundedRect(QRectF(rect()).adjusted(1,1,-1,-1),18,18);
    }
};
class NoteStyle : public QSyntaxHighlighter {
public:
    using QSyntaxHighlighter::QSyntaxHighlighter;
    void highlightBlock(const QString& line) override {
        if(!line.startsWith("● ") && !line.startsWith("○ "))return;
        QTextCharFormat mark;
        mark.setForeground(Qt::transparent);
        mark.setFontLetterSpacingType(QFont::AbsoluteSpacing);
        mark.setFontLetterSpacing(7);
        setFormat(0,1,mark);
        if(!line.startsWith("● "))return;
        QTextCharFormat done;
        done.setForeground(QColor("#97a7bd"));
        done.setFontStrikeOut(true);
        setFormat(2,line.size()-2,done);

    }
};
class Notes : public QTextEdit {
    static bool task(const QString& line){return line.startsWith("○ ")||line.startsWith("● ");}
public:
    Notes(){
        setAcceptRichText(false);
        new NoteStyle(document());
    }
    void loadText(const QString& text){
        setPlainText(text);
        QTextCursor c(document());
        c.select(QTextCursor::Document);
        QTextBlockFormat format;
        format.setLineHeight(145,QTextBlockFormat::ProportionalHeight);
        c.mergeBlockFormat(format);
        document()->clearUndoRedoStacks();
        document()->setModified(false);
    }
    void toggle(){
        if(isReadOnly())return;
        auto c=textCursor();
        c.movePosition(QTextCursor::StartOfBlock);
        if(task(c.block().text())){
            c.movePosition(QTextCursor::Right,QTextCursor::KeepAnchor,2);
            c.removeSelectedText();
        }else c.insertText("○ ");
        setFocus();
    }
protected:
    void paintEvent(QPaintEvent* event) override{
        QTextEdit::paintEvent(event);
        QPainter p(viewport());
        p.setRenderHint(QPainter::Antialiasing);
        for(auto block=cursorForPosition(QPoint(0,0)).block();block.isValid();block=block.next()){
            QTextCursor c(block);
            const QRect start=cursorRect(c);
            if(start.top()>viewport()->height())break;
            if(!task(block.text()))continue;
            c.movePosition(QTextCursor::Right);
            const QPointF center((start.x()+cursorRect(c).x())/2.,start.y()+start.height()/2.);
            const bool done=block.text().startsWith("●");
            p.setPen(done?QPen(Qt::NoPen):QPen(palette().text().color(),1.25));
            p.setBrush(done?QBrush(QColor("#42c49b")):QBrush(Qt::NoBrush));
            p.drawEllipse(center,6,6);
        }
    }
    void mousePressEvent(QMouseEvent* e) override{
        auto c=cursorForPosition(e->pos());
        const auto line=c.block().text();
        c.movePosition(QTextCursor::StartOfBlock);
        const auto start=cursorRect(c);
        c.movePosition(QTextCursor::Right,QTextCursor::KeepAnchor);
        const auto hit=start.united(cursorRect(c)).adjusted(-3,-2,4,2);
        if(!isReadOnly()&&e->button()==Qt::LeftButton&&task(line)&&hit.contains(e->pos())){
            c.insertText(line.startsWith("○")?"●":"○");
            e->accept();return;
        }
        QTextEdit::mousePressEvent(e);
    }
    void keyPressEvent(QKeyEvent* e) override{
        auto c=textCursor();
        auto line=c.block().text();
        if(!isReadOnly() && !c.hasSelection() && task(line) && c.atBlockEnd() &&
           (e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter)){
            c.beginEditBlock();
            if(line.mid(2).trimmed().isEmpty()){
                c.movePosition(QTextCursor::StartOfBlock,QTextCursor::KeepAnchor);
                c.removeSelectedText();
            }else c.insertText(e->modifiers()&Qt::ShiftModifier?"\n":"\n○ ");
            c.endEditBlock();setTextCursor(c);return;
        }
        QTextEdit::keyPressEvent(e);
    }
};
class TaskMenu final : public QMenu {
    bool done;
public:
    QAction *editAction,*complete,*remove;
    explicit TaskMenu(bool completed):done(completed){
        setWindowFlags(Qt::Popup|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setStyleSheet("QMenu{padding:7px;background:transparent;border:0;font:14px 'Microsoft YaHei UI';} QMenu::item{padding:9px 32px 9px 44px;} QMenu::separator{height:9px;}");
        editAction=addAction("编辑任务");
        complete=addAction(done?"恢复待办":"标记完成");
        addSeparator();
        remove=addAction("删除任务");
    }
    void paintEvent(QPaintEvent*) override{
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool dark=qApp->styleHints()->colorScheme()==Qt::ColorScheme::Dark;
        QLinearGradient bg(0,0,width(),height());
        bg.setColorAt(0,dark?QColor(54,67,90,248):QColor(255,255,255,249));
        bg.setColorAt(1,dark?QColor(29,39,57,248):QColor(237,243,253,250));
        p.setPen(QColor(150,172,203,105));p.setBrush(bg);
        p.drawRoundedRect(QRectF(rect()).adjusted(.5,.5,-.5,-.5),16,16);
        for(auto* a:actions()){
            QRectF r=actionGeometry(a);
            const auto y=r.center().y();
            if(a->isSeparator()){
                p.setPen(QColor(152,170,196,64));p.drawLine(QPointF(17,y),QPointF(width()-17,y));continue;
            }
            const bool danger=a==remove;
            const QColor fg=danger?(dark?"#ff8987":"#c32e36"):(dark?"#f2f6ff":"#19283d");
            if(activeAction()==a){
                p.setPen(Qt::NoPen);p.setBrush(danger?QColor(239,87,90,33):QColor(96,154,250,48));
                p.drawRoundedRect(r,10,10);
            }
            p.setPen(fg);
            p.drawText(r.adjusted(39,0,0,0),Qt::AlignVCenter|Qt::AlignLeft,a->text());
            p.save();p.translate(r.left()+19,y);
            p.setPen(QPen(a==complete?QColor(dark?"#63dabb":"#087a62"):fg,1.5,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            if(a==editAction){
                p.drawPolygon(QPolygonF{{-6,6},{-5,2},{4,-7},{7,-4},{-2,5}});
                p.drawLine(2,-5,5,-2);
            }else if(a==complete){
                p.drawEllipse(QPointF(),7,7);
                if(!done)p.drawPolyline(QPolygonF{{-3,0},{-1,2},{3,-2}});
            }else{
                p.drawLine(-7,-4,7,-4);p.drawLine(-2,-7,2,-7);
                p.drawPolyline(QPolygonF{{-5,-4},{-4,6},{4,6},{5,-4}});
                p.drawLine(-1,-1,-1,3);p.drawLine(1,-1,1,3);
            }
            p.restore();
        }
    }
};
class MainWidget : public QWidget {
    Store store; Calendar calendar; Pages tabs; QListWidget list; GraphWindow graph; MindMap map; int previousPage=0;
    QTimer edgeTimer; bool tucked=false;bool autoHideArmed=false;
    QPropertyAnimation slide{this,"geometry"}; QElapsedTimer away;
    QPixmap wallpaper, frost;
    MonthLabel dayLabel; QLabel countLabel;
    bool styled=false, night=false;
    void backdrop(const QImage& img){
        wallpaper=QPixmap::fromImage(img);
        frost=QPixmap::fromImage(img.scaled(img.size()/8,Qt::IgnoreAspectRatio,Qt::SmoothTransformation));
        update();
    }
    QTimer appearanceTimer; QFutureWatcher<WallpaperFrame> wallpaperJob;QString wallpaperKey;QString requestedDisplay;
    QPointer<QScreen> display; QPropertyAnimation tabSlide;
    bool showAll=false;
public:
    bool isPinned() const {return !autoHideArmed && !tucked && !edgeTimer.isActive();}
    bool isFolded() const {return autoHideArmed && tucked;}
    void peekForCheck(){setTucked(false);}
    void placeOnDesktop(){setGeometry(targetGeometry());}
    void exportPreview(const QString& path){edgeTimer.stop();appearanceTimer.stop();const auto screen=display?display.data():QGuiApplication::primaryScreen();backdrop(renderWallpaper(screen->geometry().size(),screen->geometry(),0).image);ensurePolished();layout()->activate();QImage image(size(),QImage::Format_ARGB32_Premultiplied);image.fill(Qt::transparent);render(&image);image.save(path);showAll=true;reload();grab().save(path+".all.png");TaskDialog dialog({0,{},calendar.selectedDate(),{},1,false},this);dialog.ensurePolished();dialog.adjustSize();dialog.grab().save(path+".task.png");}
    MainWidget() {
        setWindowTitle("DesktopFlow");setWindowFlags(Qt::FramelessWindowHint|Qt::Tool);resize(424,qMin(752,QGuiApplication::primaryScreen()->availableGeometry().height()-56));
        setAttribute(Qt::WA_OpaquePaintEvent);
        display=QGuiApplication::primaryScreen();for(auto* screen:QGuiApplication::screens()) if(screen->name()==QSettings().value("display").toString()) display=screen;
        connect(&wallpaperJob,&QFutureWatcher<WallpaperFrame>::finished,this,[this]{if(!display||display->name()!=requestedDisplay)return;const auto frame=wallpaperJob.result();if(wallpaper.isNull()||wallpaperKey!=frame.key){wallpaperKey=frame.key;backdrop(frame.image);}});
        appearanceTimer.setInterval(3000);connect(&appearanceTimer,&QTimer::timeout,this,[this]{
            if(!display) display=QGuiApplication::primaryScreen();
            if(!wallpaperJob.isRunning()){const auto screen=display.data();requestedDisplay=screen->name();wallpaperJob.setFuture(QtConcurrent::run(renderWallpaper,screen->geometry().size(),screen->geometry(),QGuiApplication::screens().indexOf(screen)));}
            applyTheme();
        });appearanceTimer.start();QTimer::singleShot(0,this,[this]{QMetaObject::invokeMethod(&appearanceTimer,"timeout");});
        auto* root=new QVBoxLayout(this); root->setContentsMargins(20,20,20,16); root->setSpacing(8);
        auto* bar=new QHBoxLayout; auto* name=new MonthLabel;name->setFixedHeight(32);name->setObjectName("month");
        bar->setSpacing(6);
        auto* add=new AddButton; add->setFixedSize(32,32);add->setObjectName("primary");add->setToolTip("新建任务");
        auto* hide=new NavButton(QStringLiteral("收起")); auto* startup=new QCheckBox(QStringLiteral("开机启动"));
        QSettings run("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",QSettings::NativeFormat);
        startup->setChecked(run.contains("DesktopFlow"));
        connect(startup,&QCheckBox::toggled,this,[](bool enabled){QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",QSettings::NativeFormat);
            if(enabled) settings.setValue("DesktopFlow","\""+QDir::toNativeSeparators(QCoreApplication::applicationFilePath())+"\""); else settings.remove("DesktopFlow");});
        startup->hide();startup->setParent(this);
        hide->setText(QStringLiteral("›"));hide->setFixedSize(32,32);
        auto* settingsButton=new NavButton(QStringLiteral("⋯"));settingsButton->setFixedSize(32,32);
        settingsButton->setToolTip("设置");bar->addWidget(name);bar->addStretch();bar->addWidget(settingsButton);bar->addWidget(hide);bar->addWidget(add);root->addLayout(bar);
        connect(settingsButton,&QPushButton::clicked,this,[this]{QDialog dialog(this);dialog.setWindowTitle(QStringLiteral("设置"));QFormLayout form(&dialog);dialog.setMinimumWidth(330);form.setContentsMargins(22,22,22,22);form.setSpacing(14);QComboBox screens;
            for(auto* screen:QGuiApplication::screens()) screens.addItem(screen->name());screens.setCurrentText(display?display->name():QString());
            QSpinBox delay;delay.setRange(500,10000);delay.setSingleStep(250);delay.setSuffix(QStringLiteral(" 毫秒"));delay.setValue(QSettings().value("hideDelayMs",1500).toInt());
            QCheckBox launch(QStringLiteral("开机启动"));QSettings run("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",QSettings::NativeFormat);launch.setChecked(run.contains("DesktopFlow"));form.addRow(&launch);
            form.addRow(QStringLiteral("显示器"),&screens);form.addRow(QStringLiteral("移开后收起"),&delay);QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);form.addRow(&buttons);buttons.button(QDialogButtonBox::Ok)->setText("完成");buttons.button(QDialogButtonBox::Cancel)->setText("取消");
            connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            if(dialog.exec()==QDialog::Accepted){if(launch.isChecked())run.setValue("DesktopFlow","\""+QDir::toNativeSeparators(QCoreApplication::applicationFilePath())+"\"");else run.remove("DesktopFlow");QSettings settings;settings.setValue("hideDelayMs",delay.value());settings.setValue("display",screens.currentText());for(auto* screen:QGuiApplication::screens())if(screen->name()==screens.currentText())display=screen;placeOnDesktop();}});
        slide.setDuration(200); slide.setEasingCurve(QEasingCurve::OutCubic);
        hide->setObjectName("edgeToggle");hide->setToolTip("收起到右侧");
        hide->setAccessibleName("收起");
        connect(hide,&QPushButton::clicked,this,[this,hide]{
            autoHideArmed=!autoHideArmed;
            hide->setText(autoHideArmed?"●":"›");
            hide->setFixedWidth(32);
            hide->setToolTip(autoHideArmed?"恢复常驻桌面":"收起到右侧");
            hide->setAccessibleName(hide->toolTip());
            if(autoHideArmed) edgeTimer.start();
            else edgeTimer.stop();
            setTucked(autoHideArmed);
        });
        edgeTimer.setInterval(250); connect(&edgeTimer,&QTimer::timeout,this,[this]{
            const QPoint cursor=QCursor::pos(); const auto screen=QGuiApplication::screenAt(cursor);
            if(!screen || QApplication::activeModalWidget() || QApplication::activePopupWidget()) {away.invalidate();return;}
            const auto area=(display?display.data():QGuiApplication::primaryScreen())->availableGeometry();
            if(tucked && cursor.x()>=area.right()-8 && cursor.x()<=area.right() && cursor.y()>=area.top() && cursor.y()<=area.bottom()) setTucked(false);
            else if(autoHideArmed && !tucked && !QRect(mapToGlobal(QPoint(0,0)),size()).adjusted(-20,-20,20,20).contains(cursor)) {
                if(!away.isValid()) away.start();
                if(away.elapsed()>QSettings().value("hideDelayMs",1500).toInt()) setTucked(true);
            } else away.invalidate();
        });
        calendar.setNavigationBarVisible(false);
        auto* monthRow=new QHBoxLayout;auto* monthTitle=name;auto* previousMonth=new NavButton(QStringLiteral("‹"));auto* nextMonth=new NavButton(QStringLiteral("›"));monthRow->setSpacing(6);previousMonth->setFixedSize(32,28);nextMonth->setFixedSize(32,28);nextMonth->setObjectName("nextMonth");
        auto updateMonth=[this,monthTitle]{monthTitle->setText(QStringLiteral("%1年 %2月").arg(calendar.yearShown()).arg(calendar.monthShown()));};updateMonth();
        auto* today=new QPushButton("今天");
        today->setObjectName("today");
        today->setFixedSize(48,28);
        connect(today,&QPushButton::clicked,this,[this]{calendar.setSelectedDate(QDate::currentDate());calendar.showToday();tabs.setCurrentIndex(0);});
        monthRow->addWidget(&dayLabel);monthRow->addStretch();monthRow->addWidget(today);monthRow->addWidget(previousMonth);monthRow->addWidget(nextMonth);root->addLayout(monthRow);
        connect(previousMonth,&QPushButton::clicked,&calendar,&QCalendarWidget::showPreviousMonth);connect(nextMonth,&QPushButton::clicked,&calendar,&QCalendarWidget::showNextMonth);connect(&calendar,&QCalendarWidget::currentPageChanged,this,[updateMonth](int,int){updateMonth();});
        calendar.setFirstDayOfWeek(Qt::Sunday);calendar.setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);calendar.setHorizontalHeaderFormat(QCalendarWidget::SingleLetterDayNames);calendar.setGridVisible(false);calendar.setSelectedDate(QDate::currentDate()); calendar.setFixedHeight(378);auto* grid=calendar.findChild<QTableView*>();grid->verticalHeader()->setMinimumSectionSize(20);grid->verticalHeader()->setSectionResizeMode(0,QHeaderView::Fixed);grid->setRowHeight(0,24);root->addWidget(&calendar);
        for(auto* view:calendar.findChildren<QAbstractItemView*>()){view->setFrameShape(QFrame::NoFrame);view->viewport()->setAutoFillBackground(false);}
        list.setFrameShape(QFrame::NoFrame);list.viewport()->setAutoFillBackground(false);map.setFrameShape(QFrame::NoFrame);map.viewport()->setAutoFillBackground(false);
        auto* page=new QWidget; auto* pageLayout=new QVBoxLayout(page); pageLayout->setContentsMargins(0,12,0,0);pageLayout->addWidget(&list);
        auto* allTasks=new QPushButton("全部日期");
        allTasks->setCheckable(true);
        allTasks->setObjectName("filter");
        allTasks->setFixedSize(80,28);
        auto* summary=new QHBoxLayout;
        summary->addWidget(&countLabel);summary->addStretch();summary->addWidget(allTasks);
        pageLayout->insertLayout(0,summary);connect(allTasks,&QPushButton::toggled,this,[this](bool checked){showAll=checked;reload();});
        tabs.addTab(page,QStringLiteral("任务清单"));
        auto* notes=new Notes;
        notes->loadText("");
        notes->setFrameShape(QFrame::NoFrame);
        notes->viewport()->setAutoFillBackground(false);
        notes->setPlaceholderText("写点什么…");
        notes->setStyleSheet("QTextEdit{padding:10px;border:0;border-radius:14px;background:rgba(136,157,188,24);font-size:15px;}");
                auto* notePage=new QWidget;
        auto* noteLayout=new QVBoxLayout(notePage);
        noteLayout->setContentsMargins(0,6,0,0);
        noteLayout->setSpacing(4);
        auto* checklist=new QPushButton("○  待办");
        checklist->setToolTip("将当前行切换为待办或普通文字");
        checklist->setStyleSheet("font-size:13px;border-radius:12px;");
        checklist->setFixedSize(72,26);
        checklist->setFocusPolicy(Qt::NoFocus);
        connect(checklist,&QPushButton::clicked,notes,&Notes::toggle);
        noteLayout->addWidget(checklist,0,Qt::AlignRight);
        noteLayout->addWidget(notes);
        tabs.addTab(notePage,"随记");
        const QString path=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/notes.txt";
        QFile file(path);
        if(file.exists() && !file.open(QIODevice::ReadOnly)){
            notes->setReadOnly(true);
            notes->setPlaceholderText("随记读取失败");
        }else if(file.isOpen()){
            notes->loadText(QString::fromUtf8(file.readAll()));
            file.close();
        }
        auto* debounce=new QTimer(notes);
        debounce->setSingleShot(true);
        auto saveNotes=[notes,path,debounce,this]{
            debounce->stop();
            if(!notes->document()->isModified()) return;
            QSaveFile out(path);
            const auto bytes=notes->toPlainText().toUtf8();
            bool ok=out.open(QIODevice::WriteOnly) && out.write(bytes)==bytes.size() && out.commit();
            if(ok) notes->document()->setModified(false);
            else qWarning()<<"随记保存失败"<<out.errorString();
            tabs.setTabText(1,ok?"随记":"未保存");
        };
        connect(notes,&QTextEdit::textChanged,notes,[debounce]{debounce->start(300);});
        connect(debounce,&QTimer::timeout,notes,saveNotes);
        connect(qApp,&QCoreApplication::aboutToQuit,notes,saveNotes);
        connect(&tabs,&QTabWidget::currentChanged,notes,[saveNotes](int i){if(i!=1) saveNotes();});
        tabs.addTab(new QWidget,"思维导图");
        root->addWidget(&tabs,1);
        auto* layout=new QVBoxLayout(&graph);
        layout->setContentsMargins(24,16,24,24);
        auto* tools=new QHBoxLayout;
        layout->addLayout(tools);
        auto* heading=new QLabel("思维导图");
        heading->setStyleSheet("font-size:20px;font-weight:600");
        tools->addWidget(heading);
        tools->addStretch();
        auto* addNode=new QPushButton("添加节点");
        auto* layoutMap=new QPushButton("自动布局");
        auto* clearMap=new QPushButton("清空");
        clearMap->setStyleSheet("QPushButton{color:#ed7378;background:rgba(237,94,102,24);} QPushButton:hover{background:rgba(237,94,102,55);}");
        auto* fitMap=new QPushButton("适应画布");
        connect(clearMap,&QPushButton::clicked,&map,&MindMap::clearBranches);
        connect(fitMap,&QPushButton::clicked,&map,&MindMap::fit);
        addNode->setText("＋ 添加节点");
        addNode->setStyleSheet("QPushButton{color:white;background:#3979ea;} QPushButton:hover{background:#508af8;}");
        auto* closeMap=new QPushButton("×");
        closeMap->setToolTip("关闭 (Esc)");
        for(auto* b:{addNode,fitMap,layoutMap,clearMap,closeMap}){
            b->setAutoDefault(false);
            tools->addWidget(b);
        }
        layout->addWidget(&map,1);
        auto* hint=new QLabel("左键拖动画布    ·    滚轮缩放    ·    拖动节点调整位置    ·    双击编辑    ·    空白处右键新建独立主题");
        hint->setAlignment(Qt::AlignCenter);hint->setStyleSheet("font-size:12px;color:#8698b4;padding:4px;");
        layout->addWidget(hint);
        connect(closeMap,&QPushButton::clicked,&graph,&QDialog::reject);
        connect(addNode,&QPushButton::clicked,&map,&MindMap::addNode);
        connect(layoutMap,&QPushButton::clicked,&map,&MindMap::autoLayout);
        connect(&graph,&QDialog::finished,this,[this]{tabs.setCurrentIndex(previousPage);});
        connect(&tabs,&QTabWidget::currentChanged,this,[this](int i){
            if(i!=2){previousPage=i;return;}
            const QRect area=(display?display.data():qApp->primaryScreen())->availableGeometry();
            QRect bounds(0,0,qMin(1440,qRound(area.width()*0.82)),qMin(960,qRound(area.height()*0.86)));
            bounds.moveCenter(area.center());
            graph.setGeometry(bounds);
            graph.open();
            graph.raise();
            graph.activateWindow();
            map.fit();
        });
        tabSlide.setDuration(180);tabSlide.setEasingCurve(QEasingCurve::OutCubic);
        connect(&tabs,&QTabWidget::currentChanged,this,[this](int index){tabSlide.stop();if(index==2)return;auto* page=tabs.widget(index);const QPoint destination=page->pos();tabSlide.setTargetObject(page);tabSlide.setPropertyName("pos");tabSlide.setStartValue(destination+QPoint(24,0));tabSlide.setEndValue(destination);tabSlide.start();});

        list.setContextMenuPolicy(Qt::CustomContextMenu);
        connect(&calendar,&QCalendarWidget::selectionChanged,this,[this,allTasks]{allTasks->setChecked(false);reload();});
        connect(&calendar,&QCalendarWidget::currentPageChanged,this,[this](int,int){reload();});
        connect(add,&QPushButton::clicked,this,[this]{edit({0,{},calendar.selectedDate(),{},1,false});});
        connect(&list,&QListWidget::itemChanged,this,[this](QListWidgetItem* item){auto t=taskFor(item); t.done=item->checkState()==Qt::Checked; if(!store.save(t)) error(); QTimer::singleShot(0,this,[this]{reload();});});
        connect(&list,&QListWidget::customContextMenuRequested,this,[this](const QPoint& point){
            auto* item=list.itemAt(point); if(!item || !item->data(Qt::UserRole).isValid()) return;
            TaskMenu menu(item->checkState()==Qt::Checked);
            auto* chosen=menu.exec(list.viewport()->mapToGlobal(point));
            if(chosen==menu.editAction) edit(taskFor(item));
            if(chosen==menu.complete){auto task=taskFor(item);task.done=!task.done;if(!store.save(task)) error();reload();}
            if(chosen==menu.remove) {if(!store.remove(item->data(Qt::UserRole).toInt())) error();reload();}
        });
        if(!store.open()) error(); reload(); map.setTopic(0,QStringLiteral("我的主题"));applyTheme();
    }
private:
    void moveEvent(QMoveEvent* event) override {
        QWidget::moveEvent(event);
        // 跨进程子窗口移动后，主动让壁纸宿主擦除旧位置，避免留下连续残影。
        const HWND parent=GetParent(reinterpret_cast<HWND>(winId()));
        if(parent && isVisible()){
            const auto old=event->oldPos();
            const auto scale=devicePixelRatioF();
            RECT r{qRound(old.x()*scale),qRound(old.y()*scale),qRound((old.x()+width())*scale),qRound((old.y()+height())*scale)};
            InvalidateRect(parent,&r,TRUE);
        }
        update();
    }
    void applyTheme(){
        const bool dark=QGuiApplication::styleHints()->colorScheme()==Qt::ColorScheme::Dark;
        if(styled && night==dark)return;
        night=dark;styled=true;
        graph.setStyleSheet(QString("QDialog#mapWindow,QGraphicsView{background:transparent;border:0;} QLabel,QPushButton{color:%1;font:14px 'Microsoft YaHei';} QPushButton{background:rgba(130,160,200,55);padding:9px 16px;border:0;border-radius:16px;} QPushButton:hover{background:rgba(90,155,250,125);}").arg(dark?"white":"#203047"));
        const QString fg=dark?"#e6eaf2":"#243148",bg=dark?"#252d3b":"#f4f7fc",button=dark?"#35465f":"#dce7fa";
        countLabel.setStyleSheet(dark?"font-size:13px;color:#c2cee2;":"font-size:13px;color:#465574;");
        setStyleSheet(QString(R"(
 QWidget{color:%1;font:14px "Microsoft YaHei UI";background:transparent;}
 QLabel#month{font-size:22px;font-weight:600;}
 QPushButton{border:0;border-radius:14px;background:rgba(138,159,190,32);font:21px "Segoe UI";padding:0;}
 QPushButton:hover{background:rgba(128,166,228,80);}
 QPushButton:pressed{background:rgba(76,139,249,110);}
 QPushButton#primary{color:%1;background:transparent;}
 
 QPushButton#today,QPushButton#filter{font:13px "Microsoft YaHei UI";color:%3;}
 QPushButton#filter:checked{background:#387ef2;color:white;}
 QCalendarWidget QAbstractItemView{font:15px "Segoe UI";selection-background-color:transparent;alternate-background-color:transparent;border:0;}
 QTabWidget::pane{border:0;}
 QTabBar{background:rgba(114,136,164,38);border-radius:13px;}
 QTabBar::tab{border:0;background:transparent;margin:3px;border-radius:10px;font-size:13px;}
 QTabBar::tab:selected{background:%4;font-weight:600;}
 QTabBar::tab:hover:!selected{background:rgba(139,163,206,45);}
 QScrollBar:vertical{width:6px;background:transparent;border:none;margin:6px 0;}
 QScrollBar::handle:vertical{background:rgba(162,177,202,142);min-height:26px;border-radius:3px;}
 QScrollBar::handle:vertical:hover{background:rgba(148,177,223,220);}
 QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;border:0;background:none;}
 QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:transparent;}
 QListWidget{border:0;outline:0;}
 QListWidget::item{padding:6px 5px;border-radius:11px;}
 QListWidget::item:selected,QListWidget::item:hover{background:rgba(100,158,245,44);color:%1;}
 QListWidget::indicator{width:14px;height:14px;border:1px solid #90a4be;border-radius:8px;}
 QListWidget::indicator:checked{background:#38b886;border-color:#38b886;}
 QDialog,QMenu,QToolTip,QComboBox QAbstractItemView{background:%2;color:%1;}
 QDialog QPushButton{font:14px "Microsoft YaHei UI";padding:7px 16px;border-radius:9px;}
 QDialog QPushButton:default,QMenu::item:selected{background:#377ef6;color:white;}
 QMenu{padding:6px;border:1px solid rgba(140,160,180,65);}
 QMenu::item{padding:8px 20px;border-radius:6px;}
 QLineEdit,QComboBox,QAbstractSpinBox{background:%4;border:1px solid rgba(138,159,190,40);border-radius:8px;padding:6px;}
 QLineEdit:focus,QComboBox:focus,QAbstractSpinBox:focus{border-color:#498ff7;}
 QComboBox::drop-down,QDateEdit::drop-down{width:24px;border:none;background:transparent;}
 QAbstractSpinBox QLineEdit{border:0;background:transparent;padding:0;}
 )").arg(fg,bg,dark?"#aad3ff":"#1658b5",dark?"#49566b":"#ffffff"));
        QTextCharFormat week;week.setForeground(QColor(dark?"#b6c5dc":"#53647b"));
        week.setBackground(Qt::transparent);
        calendar.setHeaderTextFormat(week);
        for(auto d:{Qt::Sunday,Qt::Saturday})calendar.setWeekdayTextFormat(d,week);
        update();
    }
    void setTucked(bool value){tucked=value;away.invalidate();slide.stop();slide.setStartValue(geometry());slide.setEndValue(targetGeometry());slide.start();}
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this); painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(),night?QColor("#202938"):QColor("#eaf0fa"));
        QRectF panel=QRectF(rect()).adjusted(.5,.5,-.5,-.5);
        if(!wallpaper.isNull()) {
            const auto screen=(display?display.data():QGuiApplication::primaryScreen())->geometry();
            const QPoint origin=mapToGlobal(QPoint(0,0));
            const QRect source((origin.x()-screen.left())*wallpaper.width()/screen.width(),
                (origin.y()-screen.top())*wallpaper.height()/screen.height(),
                width()*wallpaper.width()/screen.width(),height()*wallpaper.height()/screen.height());
            painter.drawPixmap(rect(),wallpaper,source);
            QPainterPath path;path.addRoundedRect(panel,24,24);
            painter.save();painter.setClipPath(path);painter.setRenderHint(QPainter::SmoothPixmapTransform);
            const qreal sx=qreal(frost.width())/wallpaper.width(), sy=qreal(frost.height())/wallpaper.height();
            const QRectF crop(source.x()*sx,source.y()*sy,source.width()*sx,source.height()*sy);
            painter.setOpacity(.78);
            painter.drawPixmap(panel,frost,crop);
            // 边缘轻微折射，中心保留壁纸的纹理和色彩。
            QPainterPath inner;
            inner.addRoundedRect(panel.adjusted(5,5,-5,-5),20,20);
            painter.setClipPath(path.subtracted(inner));
            painter.setOpacity(.52);
            painter.drawPixmap(panel,frost,crop.adjusted(.6,.6,-.6,-.6));
            painter.restore();
        }
        const bool dark=QGuiApplication::styleHints()->colorScheme()==Qt::ColorScheme::Dark;
        QLinearGradient tint(panel.topLeft(),panel.bottomRight());
        tint.setColorAt(0,dark?QColor(30,39,55,55):QColor(255,255,255,192));
        tint.setColorAt(1,dark?QColor(13,22,38,94):QColor(231,240,255,202));
        painter.setBrush(tint);
        QLinearGradient rim(panel.topLeft(),panel.bottomRight());
        rim.setColorAt(0,QColor(255,255,255,206));
        rim.setColorAt(.34,QColor(255,255,255,55));
        rim.setColorAt(.66,QColor(255,255,255,28));
        rim.setColorAt(1,QColor(255,255,255,155));
        painter.setPen(QPen(QBrush(rim),1.2));
        painter.drawRoundedRect(panel,24,24);
        QRadialGradient shine(panel.topLeft(),width()*.85);
        shine.setColorAt(0,QColor(255,255,255,40));
        shine.setColorAt(1,QColor(255,255,255,0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(shine);
        painter.drawRoundedRect(panel,24,24);
    }
    void error(){QMessageBox::critical(this,QStringLiteral("数据库错误"),QStringLiteral("无法保存任务数据"));}
    QRect targetGeometry() {const auto screen=display?display.data():QGuiApplication::primaryScreen();
        return {desktopPosition(reinterpret_cast<HWND>(winId()),screen->name(),devicePixelRatioF(),width(),tucked,screen==QGuiApplication::primaryScreen()),size()};}
    Task taskFor(QListWidgetItem* item){for(const auto& t:store.tasks(QDate())) if(t.id==item->data(Qt::UserRole).toInt()) return t; return {0,{},calendar.selectedDate(),{},1,false};}
    void reload(){QSignalBlocker blocker(&list); list.clear(); const auto tasks=store.tasks(showAll?QDate():calendar.selectedDate());QDate group;
        for(const auto& t:tasks){if(showAll&&t.day!=group){group=t.day;auto* heading=new QListWidgetItem(group.toString("yyyy年M月d日"),&list);heading->setFlags(Qt::ItemIsEnabled);auto small=list.font();small.setPixelSize(11);heading->setFont(small);heading->setForeground(night?QColor("#c3cee3"):QColor("#516380"));heading->setSizeHint(QSize(0,25));}
            const bool multi=t.end>t.day;
            QString label=t.title;
            if(multi){
                const auto format=t.day.year()==t.end.year()?"M/d":"yyyy/M/d";
                auto range=t.day.toString(format)+" – "+t.end.toString(format);
                if(!t.time.isEmpty())range+="  ·  "+t.time+" 开始";
                label+="\n"+range+"  ·  "+(showAll?QString("共 %1 天").arg(t.day.daysTo(t.end)+1):
                    QString("第 %1/%2 天").arg(t.day.daysTo(calendar.selectedDate())+1).arg(t.day.daysTo(t.end)+1));
            }else if(!t.time.isEmpty())label.prepend(t.time+"  ");
            auto* item=new QListWidgetItem(label,&list);auto font=list.font();font.setPixelSize(multi?12:13);item->setFont(font);
            item->setData(Qt::UserRole,t.id);
            item->setCheckState(t.done?Qt::Checked:Qt::Unchecked);
            item->setToolTip(multi?"跨天任务，完成或删除会同步到所有日期":t.title);
            if(!t.done&&t.end<QDate::currentDate())item->setForeground(QColor("#db655f"));
            if(t.done){auto f=item->font(); f.setStrikeOut(true); item->setFont(f); item->setForeground(Qt::gray);}}
        auto activeDate=calendar.selectedDate();
        dayLabel.setStyleSheet("font-size:14px;font-weight:500;");
        dayLabel.setText(QLocale(QLocale::Chinese).toString(activeDate,"M月d日  dddd"));
        int left=0;for(const auto& task:tasks) if(!task.done) ++left;
        countLabel.setText(QString("%1 项待办   ·   %2 项完成").arg(left).arg(tasks.size()-left));
        if(tasks.isEmpty()){auto* empty=new QListWidgetItem(showAll?"暂无任务":"这一天还没有任务",&list); empty->setFlags(Qt::NoItemFlags);empty->setTextAlignment(Qt::AlignCenter);empty->setSizeHint(QSize(0,110));}
        const QDate first(calendar.yearShown(),calendar.monthShown(),1);
        calendar.overflow.clear();
        calendar.spans.clear();
        const auto from=first.addDays(-7),to=first.addDays(42);
        QSet<QDate> occupied[2];
        const auto all=store.tasks({});
        // 先安放跨天条，再让单日任务填充同一天的空行。
        for(bool multi:{true,false}) for(const auto& task:all){
            if(task.done || task.end<from || task.day>to || (task.end>task.day)!=multi) continue;
            auto start=qMax(from,task.day),finish=qMin(to,task.end);
            while(start<=finish){
                auto end=qMin(finish,start.addDays(6-start.dayOfWeek()%7));
                int lane=0;
                while(lane<2 && occupied[lane].contains(start)) ++lane;
                if(lane==2) end=start;
                else for(auto d=start.addDays(1);d<=end;d=d.addDays(1))
                    if(occupied[lane].contains(d)){end=d.addDays(-1);break;}
                if(lane<2) calendar.spans.append({start,end,lane,qBound(0,task.priority,2),task.title});
                for(auto d=start;d<=end;d=d.addDays(1)){
                    if(lane<2) occupied[lane].insert(d);
                    else ++calendar.overflow[d];
                }
                start=end.addDays(1);
            }
        }
        calendar.refreshCells();
    }
    void edit(Task t){TaskDialog dialog(t,this); if(dialog.exec()==QDialog::Accepted){const auto updated=dialog.value(t);if(!store.save(updated)) error();else {if(!updated.id || calendar.selectedDate()<updated.day || calendar.selectedDate()>updated.end)calendar.setSelectedDate(updated.day);}reload();}}
};
}
int main(int argc,char* argv[]){
    QApplication app(argc,argv); app.setApplicationName("DesktopFlow"); app.setWindowIcon(QIcon(":/src/flow.png"));
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    const bool preview=app.arguments().contains("--export-preview");
    QLockFile instance(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/instance.lock");if(!preview&&!app.arguments().contains("--check-dates")&&!app.arguments().contains("--check-map")&&!instance.tryLock(0))return 0;
    app.setStyle("Fusion");
    app.setQuitOnLastWindowClosed(false); qInstallMessageHandler(writeLog);installCrashHandler();
    if(app.arguments().contains("--preview-task-menu")){
        TaskMenu menu(false);
        menu.ensurePolished();
        menu.resize(menu.sizeHint());
        menu.setActiveAction(menu.complete);
        return menu.grab().save("task-menu.png")?0:1;
    }
    if(app.arguments().contains("--check-dates")){
        Notes note;
        note.loadText("随记\n买花");
        note.moveCursor(QTextCursor::End);
        note.toggle();
        if(note.toPlainText()!="随记\n○ 买花")return 50;
        note.moveCursor(QTextCursor::End);
        QKeyEvent enter(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);
        QApplication::sendEvent(&note,&enter);
        if(!note.toPlainText().endsWith("\n○ "))return 51;
        QApplication::sendEvent(&note,&enter);
        if(!note.toPlainText().endsWith("买花\n"))return 52;
        note.resize(380,170);
        note.show();
        app.processEvents();
        QTextCursor cursor(note.document()->findBlockByNumber(1));
        auto at=note.cursorRect(cursor).center()+QPoint(5,0);
        QMouseEvent press(QEvent::MouseButtonPress,at,note.viewport()->mapToGlobal(at),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(note.viewport(),&press);
        if(!note.toPlainText().contains("● 买花"))return 53;
        note.loadText(note.toPlainText());
        QApplication::sendEvent(note.viewport(),&press);
        if(!note.toPlainText().contains("○ 买花"))return 54;
        note.hide();
        Store store;
        if(!store.open(true))return 40;
        TaskDialog d({0,"跨年计划",QDate(2026,12,31),{},1,false},nullptr);
        d.span.click();
        if(d.end.date()!=QDate(2027,1,1))return 41;
        d.end.setDate(QDate(2027,1,2));
        d.adjustSize();
        d.grab().save("range.png");
        if(!store.save(d.value({})))return 42;
        for(int i=-1;i<=3;i++)if(store.tasks(d.day.date().addDays(i)).size()!=(i>=0&&i<=2))return 43;
        auto t=store.tasks({}).first();
        t.done=true;
        if(!store.save(t)||!store.tasks(t.end).first().done)return 44;
        TaskDialog edit(t,nullptr);
        edit.span.click();
        if(!store.save(edit.value(t))||!store.tasks(t.end).isEmpty()||store.tasks({}).size()!=1)return 45;
        QSqlQuery check;
        if(!check.exec("INSERT INTO nodes(title,x,y,topic) VALUES('独立主题',0,0,0),('历史节点',0,0,1)"))return 55;
        if(!store.remove(t.id) || !check.exec("SELECT COUNT(*) FROM nodes") || !check.next() || check.value(0).toInt()!=2)return 56;
        return 0;
    }
    if(app.arguments().contains("--check-map")){
        auto db=QSqlDatabase::addDatabase("QSQLITE");
        db.setDatabaseName(":memory:");
        if(!db.open()) return 20;
        QSqlQuery q;
        if(!q.exec("CREATE TABLE nodes(id INTEGER PRIMARY KEY,title TEXT,x REAL,y REAL,parent_id INTEGER,topic INTEGER)")) return 21;
        MindMap test;
        test.resize(930,550);
        test.setTopic(1,"产品计划");
        for(int i=0;i<18;i++){
            int parent=i<6?1:2+i%6;
            if(!q.exec(QString("INSERT INTO nodes(title,x,y,parent_id,topic) VALUES('分支 %1',10000,-3000,%2,1)").arg(i).arg(parent)))return 22;
        }
        test.setTopic(2,"其他主题");
        test.setTopic(1,"产品计划");
        test.show();
        app.processEvents();
        test.autoLayout();
        auto bounds=test.mapFromScene(test.scene()->itemsBoundingRect()).boundingRect();
        if(!test.viewport()->rect().contains(bounds)) return 23;
        QPoint start(15,15),end(80,55);
        auto mouse=[&](QEvent::Type type,QPoint point){
            QMouseEvent event(type,point,test.viewport()->mapToGlobal(point),type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(test.viewport(),&event);
        };
        auto before=test.mapToScene(start);
        mouse(QEvent::MouseButtonPress,start);
        mouse(QEvent::MouseMove,end);
        mouse(QEvent::MouseButtonRelease,end);
        if((test.mapFromScene(before)-end).manhattanLength()>2)return 27;
        auto zoom=test.transform().m11();
        for(int delta:{120,-120}){
            QWheelEvent wheel(end,test.viewport()->mapToGlobal(end),{},QPoint(0,delta),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
            QApplication::sendEvent(test.viewport(),&wheel);
            if((test.mapFromScene(before)-end).manhattanLength()>3)return 28;
            if(delta>0 && test.transform().m11()<=zoom)return 29;
        }
        if(!qFuzzyCompare(zoom,test.transform().m11()))return 30;
        test.fit();
        if(app.arguments().contains("--preview-map-ui")){
            QTimer::singleShot(150,&test,[]{
                if(auto* dlg=QApplication::activeModalWidget()){
                    dlg->grab().save("node-dialog.png");
                    dlg->close();
                }
            });
            test.addNode();
            for(auto* item:test.scene()->items()) if(item->data(0).toInt()==2){
                auto at=test.mapFromScene(item->pos());
                QTimer::singleShot(150,&test,[]{
                    if(auto* popup=QApplication::activePopupWidget()){
                        popup->grab().save("node-menu.png");
                        popup->close();
                    }
                });
                QContextMenuEvent event(QContextMenuEvent::Mouse,at,test.viewport()->mapToGlobal(at));
                QApplication::sendEvent(test.viewport(),&event);
                break;
            }
        }
        auto confirm=[&](bool erase){
            QTimer::singleShot(50,&test,[erase]{
                auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                if(!box)return;
                for(auto* button:box->buttons()){
                    if(box->buttonRole(button)==(erase?QMessageBox::DestructiveRole:QMessageBox::RejectRole)){
                        button->click();return;
                    }
                }
                box->reject();
            });
            test.clearBranches();
        };
        confirm(false);
        if(!q.exec("SELECT COUNT(*) FROM nodes")||!q.next()||q.value(0).toInt()!=20)return 24;
        q.finish();
        confirm(true);
        if(!q.exec("SELECT COUNT(*),COUNT(DISTINCT topic) FROM nodes WHERE parent_id IS NULL")||!q.next()||q.value(0)!=2||q.value(1)!=2)return 25;
        if(!q.exec("SELECT COUNT(*) FROM nodes")||!q.next()||q.value(0)!=2)return 26;
        q.finish();
        if(!q.exec("INSERT INTO nodes(id,title,x,y,parent_id,topic) VALUES(51,'独立主题',0,0,NULL,1),(52,'新分支',0,0,51,1),(53,'旧分支',0,0,1,1)"))return 60;
        test.reload();test.autoLayout();test.reload();
        if(test.scene()->items().size()!=6)return 61;
        for(auto* item:test.scene()->items())if(item->data(0).toInt()==52)item->setSelected(true);
        confirm(true);
        if(!q.exec("SELECT COUNT(*) FROM nodes WHERE id IN (1,51,53)")||!q.next()||q.value(0).toInt()!=3)return 62;
        if(test.scene()->items().size()!=4)return 63;
        return 0;
    }
    MainWidget widget;
    if(app.arguments().contains("--check-input")){
        HWND host=findDesktopHost(),child=reinterpret_cast<HWND>(widget.winId());
        if(!host || !attachToDesktop(child,host)) return 2;
        widget.placeOnDesktop();
        widget.show();
        app.processEvents();
        auto click=[&](QWidget* control,QPoint local){
            auto p=control->mapTo(&widget,local)*widget.devicePixelRatioF();
            POINT hit{p.x(),p.y()};
            MapWindowPoints(child,host,&hit,1);
            if(ChildWindowFromPointEx(host,hit,7)!=child) return;
            LPARAM pos=MAKELPARAM(p.x(),p.y());
            SendMessageW(child,WM_LBUTTONDOWN,MK_LBUTTON,pos);
            SendMessageW(child,WM_LBUTTONUP,0,pos);
            app.processEvents();
        };
        auto* cal=widget.findChild<QCalendarWidget*>();
        auto* bar=widget.findChild<QTabBar*>();
        auto button=[&](QString label){
            for(auto* b:widget.findChildren<QPushButton*>())
                if(b->text()==label && b->isVisible() && (label!="›" || b->objectName()=="nextMonth"))
                    return click(b,b->rect().center());
        };
        TaskDialog sample({0,{},QDate::currentDate(),{},1,false},&widget);
        if(sample.timeField.currentIndex()!=0 || !sample.value({}).time.isEmpty()) return 5;
        sample.blank.click();
        if(sample.timeField.currentIndex()!=1 || sample.value({}).time.isEmpty()) return 6;
        sample.time.setTime(QTime(0,0)); if(sample.value({}).time!="00:00")return 31; sample.clearTime.click();
        if(!sample.value({}).time.isEmpty()) return 7;
        if(bar->tabText(1)!="随记" || bar->tabText(2)!="思维导图") return 8;
        if(qAbs(bar->tabRect(0).width()-bar->tabRect(1).width())>1 || bar->width()<310 || bar->tabRect(2).right()+1!=bar->width()) return 9;
        click(bar,bar->tabRect(2).center());
        auto* dialog=QApplication::activeModalWidget();
        if(!dialog || dialog->objectName()!="mapWindow" || dialog->width()<=widget.width()) return 10;
        qInfo()<<"Map bounds and tab widths"<<dialog->geometry()<<bar->tabRect(0)<<bar->tabRect(1)<<bar->tabRect(2);
        dialog->close();
        app.processEvents();
        int month=cal->monthShown();
        button("›");
        click(bar,bar->tabRect(1).center());
        bool opened=false;
        QTimer::singleShot(250,&widget,[&]{
            if(auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                opened=dialog->windowTitle()=="新建任务";
                dialog->reject();
            }
        });
        button("+");
        auto* toggle=widget.findChild<QPushButton*>("edgeToggle");
        toggle->click();
        auto waitSlide=[] { QEventLoop loop; QTimer::singleShot(320,&loop,&QEventLoop::quit); loop.exec(); };
        waitSlide();
        bool folded=widget.isFolded();
        widget.peekForCheck();
        waitSlide();
        click(toggle,toggle->rect().center());
        waitSlide();
        qInfo()<<"Fold and pin"<<folded<<widget.isPinned();
        if(!folded || !widget.isPinned()) return 4;
        qInfo()<<"Input check month/tab/dialog"<<(month!=cal->monthShown())<<(bar->currentIndex()==1)<<opened;
        return month!=cal->monthShown() && bar->currentIndex()==1 && opened ? 0 : 3;
    }
    if(preview){widget.exportPreview(app.arguments().last());return 0;}
    QMenu menu; auto* exit=menu.addAction(QStringLiteral("退出 DesktopFlow"));
    QObject::connect(exit,&QAction::triggered,&app,&QApplication::quit);
    QSystemTrayIcon tray(app.windowIcon());
    tray.setToolTip("DesktopFlow"); tray.setContextMenu(&menu); tray.show();
    QTimer retry; retry.setInterval(5000);
    HWND attachedHost=nullptr;
    auto attach=[&]{
        if(attachedHost && IsWindowVisible(attachedHost) && widget.isVisible() && GetParent(reinterpret_cast<HWND>(widget.winId()))==attachedHost) return;
        widget.hide(); attachedHost=nullptr;
        const HWND host=findDesktopHost();
        if(!host){qWarning("Explorer wallpaper host not found; retrying later");return;}
        if(!attachToDesktop(reinterpret_cast<HWND>(widget.winId()),host)){qWarning("Desktop attachment failed; retrying later");return;}
        attachedHost=host;
        widget.placeOnDesktop();
        widget.show();
        QTimer::singleShot(500,&widget,[&widget,host]{
            HWND child=reinterpret_cast<HWND>(widget.winId());
            POINT pt{widget.width()/2,32};
            SetLastError(0);
            if(!MapWindowPoints(child,host,&pt,1) && GetLastError()) return;
            qInfo()<<"Desktop input ready"<<(ChildWindowFromPointEx(host,pt,CWP_SKIPINVISIBLE|CWP_SKIPDISABLED|CWP_SKIPTRANSPARENT)==child);
        });
    };
    QObject::connect(&retry,&QTimer::timeout,&app,attach);retry.start();attach();
    return app.exec();
}





























