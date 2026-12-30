#include "aqua.h"
#include <QApplication>
#include <QAbstractItemView>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>
#include <QProgressBar>
#include <QTimer>
#include <QDateTime>
#include <QPushButton>
#include <QToolButton>
#include <QScrollBar>

namespace {
struct Saved {
    QPainter *p;
    explicit Saved(QPainter *p):p(p) { p->save(); p->setRenderHint(QPainter::Antialiasing); }
    ~Saved() { p->restore(); }
};
void outline(QPainter *p,QRectF box,qreal radius,QColor c) {
    p->setPen(QPen(c,1.5)); p->setBrush(Qt::NoBrush);
    p->drawRoundedRect(box,radius,radius);
}
void glass(QPainter *p,QRectF r,QColor tint,bool down=false,qreal radius=5) {
    r.adjust(.5,.5,-.5,-.5);
    bool color=tint.isValid();
    QLinearGradient g(r.topLeft(),r.bottomLeft());
    auto stop=[&](double pos,QColor value) { g.setColorAt(pos,down?value.darker(117):value); };
    stop(0,color?tint.lighter(142):QColor("#ffffff"));
    stop(.08,color?tint.lighter(166):QColor("#ffffff"));
    stop(.46,color?tint.lighter(137):QColor("#f5f5f5"));
    stop(.5,color?tint:QColor("#dfdfdf"));
    stop(.8,color?tint.lighter(119):QColor("#ededed"));
    stop(1,color?tint.lighter(158):QColor("#ffffff"));
    p->setBrush(g); p->setPen(QPen(color?tint.darker(163):QColor("#888888"),1));
    p->drawRoundedRect(r,radius,radius);
    p->setBrush(Qt::NoBrush); p->setPen(QColor(255,255,255,115));
    p->drawRoundedRect(r.adjusted(1,1,-1,-1),qMax(0.,radius-1),qMax(0.,radius-1));
}
void recess(QPainter *p, QRectF r, qreal radius, bool enabled=true) {
    QLinearGradient g(r.topLeft(),r.bottomLeft());
    g.setColorAt(0,QColor("#bfbfbf")); g.setColorAt(.18,QColor(enabled?"#ffffff":"#ececec"));
    p->setBrush(g); p->setPen(QColor("#969696"));
    p->drawRoundedRect(r.adjusted(.5,.5,-.5,-.5),radius,radius);
}
}

Aqua::Aqua(bool graphite):QProxyStyle("Fusion"),gray(graphite) {
    setObjectName(gray?"GlacierGraphite":"GlacierAqua");
}
QColor Aqua::accent() const {return gray ? QColor("#8393a6") : QColor("#3695ef");}
void Aqua::setGraphite(bool g) {
    gray=g;
    QApplication::setPalette(standardPalette());
    for(auto w: QApplication::allWidgets()) w->update();
}
QPalette Aqua::standardPalette() const {
    QPalette pal=QProxyStyle::standardPalette();
    pal.setColor(QPalette::Window,QColor("#ededed"));
    pal.setColor(QPalette::Button,QColor("#ececec"));
    pal.setColor(QPalette::Base,Qt::white);
    pal.setColor(QPalette::AlternateBase,QColor("#eef4fc"));
    pal.setColor(QPalette::Highlight,gray?QColor("#596b80"):QColor("#276aca"));
    pal.setColor(QPalette::HighlightedText,Qt::white);
    for(auto role:{QPalette::Text,QPalette::ButtonText,QPalette::WindowText}){
        pal.setColor(role,QColor("#191919"));
        pal.setColor(QPalette::Disabled,role,QColor("#797979"));
    }
    return pal;
}
void Aqua::polish(QPalette &pal) { pal=standardPalette(); }
void Aqua::polish(QWidget *w) {
    QProxyStyle::polish(w);
    if(auto bar=qobject_cast<QProgressBar*>(w); bar && !bar->findChild<QTimer*>("glacierMotion")) {
        auto timer=new QTimer(bar); timer->setObjectName("glacierMotion");
        QObject::connect(timer,&QTimer::timeout,bar,[bar,timer] {
            if(bar->isVisible() && !bar->maximum() && !bar->minimum() && !bar->property("paused").toBool())
                bar->update();
            else timer->stop();
        });
        timer->setInterval(60);
    }
}
int Aqua::pixelMetric(PixelMetric m,const QStyleOption *o,const QWidget *w) const {
    switch(m) {
    case PM_IndicatorWidth: case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorHeight: case PM_ExclusiveIndicatorWidth:return 14;
    case PM_ScrollBarExtent: return 15;
    case PM_ToolBarIconSize:return 20;
    case PM_ToolBarItemSpacing:return 3;
    case PM_ButtonMargin:return 5;
    case PM_DefaultFrameWidth:return 2;
    case PM_TabBarTabVSpace:return 7;
    case PM_TabBarTabHSpace:return 26;
    default:return QProxyStyle::pixelMetric(m,o,w);
    }
}
QSize Aqua::sizeFromContents(ContentsType t,const QStyleOption *o,const QSize &s,const QWidget *w) const {
    auto result=QProxyStyle::sizeFromContents(t,o,s,w);
    if (t==CT_PushButton) return QSize(qMax(76,s.width()+28),qMax(23,s.height()+5));
    if (t==CT_LineEdit || t==CT_ComboBox) result.setHeight(qMax(result.height(),23));
    return result;
}
void Aqua::metal(QPainter *p,QRectF r,bool footer) {
    QLinearGradient g(r.topLeft(),r.bottomLeft());
    g.setColorAt(0,footer?"#e6e6e6":"#bdbdbd"); g.setColorAt(1,footer?"#c6c6c6":"#a3a3a3");
    p->fillRect(r,g);
    p->setPen(QColor(255,255,255,15));
    for(int y=int(r.top())+1;y<r.bottom();y+=2) p->drawLine(QPointF(r.left(),y),QPointF(r.right(),y));
    p->setPen(QColor("#848484")); p->drawLine(r.bottomLeft()-QPointF(0,1),r.bottomRight()-QPointF(0,1));
}

void Aqua::drawPrimitive(PrimitiveElement e,const QStyleOption *o,QPainter *p,const QWidget *w) const {
    Saved state(p);
    QRectF r=o->rect;
    const bool enabled=o->state&State_Enabled, down=o->state&State_Sunken;
    const bool focus=o->state&State_HasFocus, checked=o->state&State_On;
    switch(e) {
    case PE_PanelButtonCommand: case PE_FrameDefaultButton: {
        auto opt=qstyleoption_cast<const QStyleOptionButton*>(o);
        bool primary=checked || (opt && opt->features & QStyleOptionButton::DefaultButton);
        if(!enabled) p->setOpacity(.5);
        if (focus) outline(p,r.adjusted(.9,.9,-.9,-.9),6,accent());
        auto shade=primary?accent():QColor();
        if (enabled && o->state&State_MouseOver) shade=primary?accent().lighter(108):QColor("#b1cce8");
        glass(p,r.adjusted(2,1,-2,-1),shade,down,6);
        return;
    }
    case PE_IndicatorCheckBox: case PE_IndicatorRadioButton: {
        bool round=e==PE_IndicatorRadioButton;
        bool mixed=o->state&State_NoChange;
        if(!enabled) p->setOpacity(.48);
        if(focus) outline(p,r.adjusted(-1,-1,1,1),round?8:4,accent());
        glass(p,r,(checked||mixed)?accent():QColor(),down,round?7:3);
        p->setPen(QPen(QColor("#192333"),1.9,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        auto c=r.center();
        if(mixed) p->drawLine(c-QPointF(3,0),c+QPointF(3,0));
        else if (checked && round) {p->setBrush(QColor("#152738"));p->drawEllipse(c,1.8,1.8);}
        else if (checked) p->drawPolyline(QPolygonF{c+QPointF(-3.5,0),c+QPointF(-1,3),c+QPointF(4,-4)});
        return;
    }
    case PE_FrameLineEdit: case PE_PanelLineEdit: {
        double radius=(w && w->property("search").toBool())?11:2;
        recess(p,r.adjusted(1,1,-1,-1),radius,enabled);
        if(focus) outline(p,r.adjusted(.9,.9,-.9,-.9),radius,accent());
        return;
    }
    case PE_PanelItemViewItem:
        if (o->state&State_Selected) {
            QLinearGradient g(r.topLeft(),r.bottomLeft());
            g.setColorAt(0,gray?"#9cabb9":"#6799dd"); g.setColorAt(1,gray?"#586e83":"#2663b8");
            p->fillRect(r,g);return;
        }
        break;
    case PE_PanelStatusBar:metal(p,r,true);return;
    case PE_PanelToolBar:metal(p,r);return;
    case PE_FrameFocusRect:
        if (o->state&State_KeyboardFocusChange) outline(p,r.adjusted(1,1,-1,-1),3,accent());
        return;
    default:break;
    }
    QProxyStyle::drawPrimitive(e,o,p,w);
}

void Aqua::drawControl(ControlElement e,const QStyleOption *o,QPainter *p,const QWidget *w) const {
    Saved state(p);
    QRectF r=o->rect;
    switch(e) {
    case CE_PushButtonBevel:
        if (auto b=qstyleoption_cast<const QStyleOptionButton*>(o); b && !(b->features & (QStyleOptionButton::HasMenu | QStyleOptionButton::Flat))) {
            drawPrimitive(PE_PanelButtonCommand,o,p,w);return;
        }
        break;
    case CE_MenuItem:
        if (o->state&State_Selected && o->state&State_Enabled) {
            if(auto item=qstyleoption_cast<const QStyleOptionMenuItem*>(o)) {
                QStyleOptionMenuItem copy(*item);
                QLinearGradient g(r.topLeft(),r.bottomLeft());
                g.setColorAt(0,gray?"#8799ae":"#498df6");
                g.setColorAt(1,gray?"#4b5e74":"#135bd0");
                copy.palette.setBrush(QPalette::Highlight,g);
                QProxyStyle::drawControl(e,&copy,p,w);return;
            }
        }
        break;
    case CE_ToolBar:metal(p,r);return;
    case CE_TabBarTabShape:
        if(auto tab=qstyleoption_cast<const QStyleOptionTab*>(o); tab && tab->shape==QTabBar::RoundedNorth) {
            glass(p,r.adjusted(0,1,0,0),o->state&State_Selected?accent():QColor(),false,4);
            return;
        }
        break;
    case CE_ScrollBarSlider:
        glass(p,r.adjusted(1,1,-1,-1),accent(),o->state&State_Sunken,6);
        return;
    case CE_ProgressBar: {
        auto b=qstyleoption_cast<const QStyleOptionProgressBar*>(o);
        if(!b || !(o->state&State_Horizontal)) break;
        bool busy=!b->minimum&&!b->maximum;
        if(busy && w && !w->property("paused").toBool()) {
            auto timer=w->findChild<QTimer*>("glacierMotion");
            if(timer && !timer->isActive()) timer->start();
        }
        bool reverse=b->invertedAppearance!=(b->direction==Qt::RightToLeft);
        r.adjust(0,1,0,-1);
        recess(p,r,6);
        double fraction=busy?1.0:qBound(0.,(double(b->progress)-b->minimum)/qMax(1.,double(b->maximum)-b->minimum),1.);
        auto fill=r.adjusted(1,1,-1,-1);
        fill.setWidth(fill.width()*fraction);
        if(reverse) fill.moveRight(r.right()-1);
        if(fill.width()>1) glass(p,fill,accent(),false,6);
        if(busy) {
            QPainterPath path; path.addRoundedRect(fill,6,6); p->setClipPath(path,Qt::IntersectClip);
            int t=(w && w->property("paused").toBool())?0:int(QDateTime::currentMSecsSinceEpoch()/40%22);
            p->setPen(QPen(QColor(255,255,255,108),9));
            for(int x=int(r.left())-30+t;x<r.right()+24;x+=22)
                p->drawLine(QPointF(x,r.top()),QPointF(x-12,r.bottom()));
        }
        if(b->textVisible) drawControl(CE_ProgressBarLabel,o,p,w);
        return;
    }
    default:break;
    }
    QProxyStyle::drawControl(e,o,p,w);
}

void Aqua::drawComplexControl(ComplexControl c,const QStyleOptionComplex *o,QPainter *p,const QWidget *w) const {
    Saved state(p);
    if(c==CC_ToolButton && w && w->property("segment").toBool()) {
        const bool on=o->state&State_On;
        auto r=o->rect;
        glass(p,r,on?accent():QColor(),o->state&State_Sunken,3);
        drawControl(CE_ToolButtonLabel,o,p,w);
        if(o->state&State_HasFocus) outline(p,QRectF(r).adjusted(1,1,-1,-1),3,accent().darker(135));
        return;
    }
    if(c==CC_ScrollBar && o->subControls&SC_ScrollBarSlider) {
        QProxyStyle::drawComplexControl(c,o,p,w);
        auto thumb=subControlRect(c,o,SC_ScrollBarSlider,w);
        if(!thumb.isEmpty()) glass(p,QRectF(thumb).adjusted(1,1,-1,-1),accent(),false,6);
        return;
    }
    if(c==CC_Slider && o->state&State_Horizontal && o->subControls&SC_SliderHandle) {
        QProxyStyle::drawComplexControl(c,o,p,w);
        auto thumb=subControlRect(c,o,SC_SliderHandle,w);
        glass(p,thumb,accent(),o->state&State_Sunken,8);
        return;
    }
    QProxyStyle::drawComplexControl(c,o,p,w);
}
