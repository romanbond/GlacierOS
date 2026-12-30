#include "../widgets.h"
#include "../math.h"
#include <QtWidgets>
#include <cmath>

namespace {
class Clock final : public QWidget {
public:
    Clock() {
        setFixedSize(214,214);
        auto timer=new QTimer(this);
        connect(timer,&QTimer::timeout,this,[this]{update();});
        timer->start(1000);
    }
    void paintEvent(QPaintEvent*) override {
        const auto time=QTime::currentTime();
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.translate(width()/2,height()/2);
        QLinearGradient rim(0,-104,0,104);
        rim.setColorAt(0,"#f8fcff"); rim.setColorAt(.35,"#68717d");rim.setColorAt(.5,"#242932");
        rim.setColorAt(.86,"#b2bbc5");rim.setColorAt(1,"#fff");
        p.setPen(QPen(QColor("#15151a"),2));p.setBrush(rim);p.drawEllipse(QPoint(),103,103);
        p.setPen(QPen(QColor("#202128"),5));p.setBrush(QColor("#fcfaf2"));p.drawEllipse(QPoint(),94,94);
        for(int i=0;i<60;++i) {
            p.setPen(QPen(Qt::black,i%5?1:3));p.drawLine(0,-88,0,i%5?-84:-78);p.rotate(6);
        }
        p.setFont(QFont("Noto Sans",13,QFont::DemiBold));p.setPen(Qt::black);
        for(int i=1;i<=12;i++){
            double a=i*3.14159265/6;
            p.drawText(QRectF(65*sin(a)-15,-65*cos(a)-14,30,28),Qt::AlignCenter,QString::number(i));
        }
        auto hand=[&](double angle,int length,int thickness,QColor color) {
            p.save();p.rotate(angle);p.setPen(QPen(color,thickness,Qt::SolidLine,Qt::RoundCap));
            p.drawLine(0,9,0,-length);p.restore();
        };
        hand(time.hour()*30+time.minute()*.5,44,6,Qt::black);
        hand(time.minute()*6,71,4,Qt::black);
        hand(time.second()*6,78,2,QColor("#d02b18"));
        p.setBrush(QColor("#b21e0a"));p.setPen(Qt::NoPen);p.drawEllipse(QPoint(),5,5);
        QLinearGradient shine(0,-96,0,24);shine.setColorAt(0,QColor(255,255,255,158));shine.setColorAt(1,Qt::transparent);
        p.setBrush(shine);p.drawEllipse(QRect(-82,-90,164,105));
    }
};

class Calendar final : public QFrame {
    QDate month=QDate::currentDate();
    QLabel *title=new QLabel;
    QGridLayout *dates=new QGridLayout;
    void fill() {
        title->setText(month.toString("MMMM yyyy"));
        int first=QDate(month.year(),month.month(),1).dayOfWeek()%7;
        for(int i=0;i<42;i++) {
            auto day=static_cast<QLabel*>(dates->itemAtPosition(1+i/7,i%7)->widget());
            int n=i-first+1;
            day->setText(n>=1 && n<=month.daysInMonth()?QString::number(n):QString());
            bool today=QDate(month.year(),month.month(),n)==QDate::currentDate();
            day->setStyleSheet(today?"background:#c6321a;color:white;border-radius:8px;font-weight:bold;":"color:#212125;");
        }
    }
public:
    Calendar() {
        setFixedSize(265,225);setObjectName("cal");
        setStyleSheet("#cal{background:#f7f7f7;border-radius:9px;} #calHeader{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #fa7353,stop:0.5 #c43520,stop:1 #941c0d); border-top-left-radius:8px;border-top-right-radius:8px;} #calHeader *{color:white;font-weight:bold;background:transparent;border:0;font-size:15px;}");
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,6);
        auto head=new QFrame;head->setObjectName("calHeader");
        auto h=new QHBoxLayout(head);h->setContentsMargins(7,4,7,4);
        auto left=new QToolButton;left->setText("◀");auto right=new QToolButton;right->setText("▶");
        h->addWidget(left);h->addWidget(title,1,Qt::AlignCenter);h->addWidget(right);
        connect(left,&QToolButton::clicked,this,[this]{month=month.addMonths(-1);fill();});
        connect(right,&QToolButton::clicked,this,[this]{month=month.addMonths(1);fill();});
        layout->addWidget(head);layout->addLayout(dates,1);dates->setSpacing(1);dates->setContentsMargins(8,0,8,0);
        for(int i=0;i<49;i++) {
            auto label=new QLabel;label->setAlignment(Qt::AlignCenter);
            if(i<7){label->setText(QString("SMTWTFS").mid(i,1));label->setStyleSheet("font-weight:bold;color:#777;");}
            dates->addWidget(label,i/7,i%7);
        }
        fill();
    }
};

class Calculator final : public QFrame {
    QLineEdit *display=new QLineEdit;
    void evaluate() {
        auto value=Arithmetic::evaluate(display->text());
        display->setText(value.value_or("Error"));display->selectAll();
    }
public:
    Calculator() {
        setFixedSize(236,286);setObjectName("calculator");
        setStyleSheet("#calculator{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #57595c,stop:1 #222326);border:1px solid #141517;border-radius:15px;}"
            "QLineEdit{font:23px 'DejaVu Sans Mono';background:#d6e2bb;border:3px solid #1a1d19;border-radius:6px;padding:3px;color:#192114;}"
            "QPushButton{border-radius:6px;border:1px solid #111;color:white;font:bold 16px 'Noto Sans';background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #858585,stop:.49 #606064,stop:.51 #48484a,stop:1 #626265);}"
            "QPushButton[operation=true]{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #ffc075,stop:.5 #ee8329,stop:1 #d95a04);}"
            "QPushButton:pressed{background:#222;}");
        auto grid=new QGridLayout(this);grid->setSpacing(5);grid->setContentsMargins(12,12,12,14);
        display->setAlignment(Qt::AlignRight);display->setMaxLength(128);display->setPlaceholderText("0");
        connect(display,&QLineEdit::returnPressed,this,&Calculator::evaluate);
        grid->addWidget(display,0,0,1,4);
        QString keys="C()÷789×456−123+0.⌫=";
        for(int i=0;i<keys.size();++i) {
            auto key=keys.mid(i,1);auto b=new QPushButton(key);
            b->setProperty("operation",i%4==3);b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
            grid->addWidget(b,1+i/4,i%4);
            connect(b,&QPushButton::clicked,this,[this,key]{
                if(key=="=") evaluate();
                else if(key=="C") display->clear();
                else if(key=="⌫") display->backspace();
                else {
                    if(display->hasSelectedText() && QString("+−×÷").contains(key))
                        display->setCursorPosition(display->text().size());
                    display->insert(key);
                }
            });
        }
    }
};

class Board final : public QWidget {
    QSettings settings{"Glacier","Dashboard"};
    QPointer<QWidget> dragged;
    QPoint offset;
    int count=1;
    void place(QWidget *widget,QString name,QPoint start) {
        widget->setObjectName(name);
        widget->setParent(this);
        auto effect=new QGraphicsDropShadowEffect(widget);
        effect->setBlurRadius(25);effect->setOffset(0,10);effect->setColor(QColor(0,0,0,180));
        widget->setGraphicsEffect(effect);
        widget->installEventFilter(this);
        for(auto c:widget->findChildren<QLabel*>()) c->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto pos=settings.value(name+"/pos",start).toPoint();
        widget->move(qBound(0,pos.x(),width()-widget->width()),qBound(0,pos.y(),height()-widget->height()));
        widget->show();
    }
    // Local data widgets never execute scripts or retrieve remote content.
    void localWidgets() {
        QDir dir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)+"/glacier/widgets");
        int index=0;
        for(const auto &info:dir.entryInfoList({"*.json"},QDir::Files|QDir::NoSymLinks,QDir::Name)) {
            if(index==6) break;
            QFile file(info.filePath());
            if(!info.isFile() || info.size()>8192 || !file.open(QIODevice::ReadOnly)) continue;
            auto data=QJsonDocument::fromJson(file.read(8192)).object();
            bool weather=data["type"].toString()=="weather";
            QString title=data["title"].toString().left(32);
            QString value=data["value"].toString().left(72);
            if(title.isEmpty() || value.isEmpty()) continue;
            auto card=new QFrame;
            card->setFixedSize(228,130);
            card->setStyleSheet(QString("QFrame[card=true]{border:1px solid #ccd5df;border-radius:12px;background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 %1,stop:1 #192432);} QLabel{color:white;font-size:15px;}").arg(weather?"#4286cc":"#62676e"));
            card->setProperty("card",true);
            auto layout=new QVBoxLayout(card);
            for(auto line:{(weather?QString("☀  "):QString())+title,value,info.lastModified().toString("d MMM  hh:mm")}) {
                auto label=new QLabel;label->setTextFormat(Qt::PlainText);label->setText(line);
                label->setAlignment(Qt::AlignCenter);label->setWordWrap(true);layout->addWidget(label);
            }
            auto key=QString::fromLatin1(info.fileName().toUtf8().toHex());
            place(card,"local"+key,{index<3?20:width()-248,40+150*(index%3)});
            ++index;
        }
    }
    void addNote(int number) {
        QString id="note"+QString::number(number);
        auto paper=new QFrame;paper->setFixedSize(252,211);
        paper->setStyleSheet("QFrame{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #dec550,stop:.095 #efd666,stop:.10 #fff394,stop:1 #f8da62);border:none;} QTextEdit,QTextEdit QWidget{background:transparent;color:#332616;font:16px 'Noto Sans';}");
        auto l=new QVBoxLayout(paper);l->setContentsMargins(10,24,10,8);
        auto edit=new QTextEdit;edit->setAcceptRichText(false);edit->setPlaceholderText("Write a note…");
        edit->setPlainText(settings.value(id+"/text").toString());
        connect(edit,&QTextEdit::textChanged,this,[this,id,edit]{settings.setValue(id+"/text",edit->toPlainText());});
        l->addWidget(edit);
        place(paper,id,QPoint(width()/2+28*number,height()/2+8+number*12));
    }
    bool eventFilter(QObject *o,QEvent *event) override {
        auto w=qobject_cast<QWidget*>(o);
        if(event->type()==QEvent::MouseButtonPress) {
            dragged=w;offset=static_cast<QMouseEvent*>(event)->pos();w->raise();return true;
        }
        if(event->type()==QEvent::MouseMove && dragged==w) {
            auto pos=w->pos()+static_cast<QMouseEvent*>(event)->pos()-offset;
            w->move(qBound(0,pos.x(),width()-w->width()),qBound(0,pos.y(),height()-w->height()));return true;
        }
        if(event->type()==QEvent::MouseButtonRelease && dragged==w) {
            settings.setValue(w->objectName()+"/pos",w->pos());dragged=nullptr;return true;
        }
        return false;
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);p.fillRect(rect(),QColor(0,4,11,163));
    }
    void mousePressEvent(QMouseEvent*) override { window()->hide(); }
public:
    Board(QWidget *overlay):QWidget(overlay) {
        resize(overlay->size());
        int x=width()/2,y=height()/2;
        place(new Clock,"clock",{x-266,y-292});
        place(new Calendar,"cal",{x+16,y-294});
        place(new Calculator,"calculator",{x-276,y-32});
        count=qBound(1,settings.value("notes",1).toInt(),8);
        for(int n=1;n<=count;n++) addNote(n);
        localWidgets();
        auto add=new QPushButton("+  Sticky Note",this);add->move(25,height()-57);add->resize(126,29);
        add->setEnabled(count<8);
        connect(add,&QPushButton::clicked,this,[this,add]{addNote(++count);settings.setValue("notes",count);add->setEnabled(count<8);});
        auto done=new QPushButton("Done",this);done->setDefault(true);done->resize(92,29);done->move(width()-117,height()-57);
        connect(done,&QPushButton::clicked,overlay,&QWidget::hide);
    }
};
}
QWidget *createDashboard(QWidget *overlay) {return new Board(overlay);}
