#include <KDecoration3/Decoration>
#include <KDecoration3/DecorationButton>
#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationShadow>
#include <KPluginFactory>
#include <QPainter>
#include <QPainterPath>
#include <QFontMetrics>
#include <cmath>
using namespace KDecoration3;
using Type = DecorationButtonType;

class Light final : public DecorationButton {
public:
    Light(Type type, Decoration *d, int x) : DecorationButton(type, d, d) {
        setGeometry(QRectF(x, 2, 19, 19));
        connect(this,&Light::hoveredChanged,d,[d]{d->update();});
        connect(this,&Light::pressedChanged,d,[d]{d->update();});
    }
    void paint(QPainter *p, const QRectF &) override {
        if (!isVisible()) return;
        p->save();
        p->translate(geometry().center());
        const bool active = isEnabled() && (decoration()->window()->isActive() || isHovered());
        QColor c = type()==Type::Close ? "#f2483b" : type()==Type::Minimize ? "#ffbd22" : "#69c832";
        if (!active) c = "#c3c3c3";
        if (isPressed()) c = c.darker(132);
        QRectF ball(-6.5,-6.5,13,13);
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(255,255,255,160));
        p->drawEllipse(ball.translated(0,1));
        QRadialGradient g(0,4,10);
        g.setColorAt(0,c.lighter(168)); g.setColorAt(.64,c); g.setColorAt(1,c.darker(130));
        p->setBrush(g); p->setPen(QPen(c.darker(165),.9)); p->drawEllipse(ball);
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(255,255,255,180)); p->drawEllipse(QRectF(-4.2,-5.5,8.4,4.6));
        if (isHovered() && isEnabled()) {
            p->setPen(QPen(QColor(30,20,10,205),1.3,Qt::SolidLine,Qt::RoundCap));
            if (type()==Type::Close) p->rotate(45);
            p->drawLine(-3,0,3,0);
            if (type()!=Type::Minimize) p->drawLine(0,-3,0,3);
        }
        p->restore();
    }
};

class Frame final : public Decoration {
    Q_OBJECT
    QList<Light*> lights;
    void geometryChanged() {
        setTitleBar(QRectF(0,0,window()->width(),23));
        update();
    }
    void shadowChangedForFocus() {
        auto s = std::make_shared<DecorationShadow>();
        QImage img(81,81,QImage::Format_ARGB32_Premultiplied);
        for(int y=0;y<81;++y) for(int x=0;x<81;++x) {
            double d = std::hypot(qMax(0,abs(x-40)-15), qMax(0,abs(y-46)-15));
            int a = int((window()->isActive()?106:56)*std::exp(-d*d/130.0));
            img.setPixel(x,y,qRgba(0,0,0,a));
        }
        s->setShadow(img); s->setInnerShadowRect(QRectF(40,40,1,1));
        s->setPadding(QMarginsF(25,25,25,25)); setShadow(s);
        update();
    }
public:
    Frame(QObject *parent,const QVariantList &args) : Decoration(parent,args) {}
    bool init() override {
        setBorders(QMarginsF(0,23,0,0));
        setResizeOnlyBorders(QMarginsF(5,2,5,5));
        setOpaque(false);
        for (auto t : {Type::Close,Type::Minimize,Type::Maximize})
            lights << new Light(t,this, 5+20*lights.size());
        connect(window(),&DecoratedWindow::widthChanged,this,&Frame::geometryChanged);
        connect(window(),&DecoratedWindow::activeChanged,this,&Frame::shadowChangedForFocus);
        connect(window(),&DecoratedWindow::captionChanged,this,[this]{update();});
        geometryChanged(); shadowChangedForFocus();
        return true;
    }
    void paint(QPainter *p,const QRectF &area) override {
        p->save(); p->setRenderHint(QPainter::Antialiasing);
        bool active = window()->isActive();
        int width = qRound(rect().width());
        QLinearGradient silver(0,0,0,23);
        silver.setColorAt(0,"#fbfbfb"); silver.setColorAt(.08,active?"#e6e6e6":"#efefef");
        silver.setColorAt(1,active?"#bcbcbc":"#dadada");
        QPainterPath header;
        header.addRoundedRect(QRectF(.5,.5,width-1,32),window()->isMaximized()?0:5,5);
        p->setClipRect(QRectF(0,0,width,23),Qt::IntersectClip);
        p->setBrush(silver); p->setPen(QColor("#909090")); p->drawPath(header);
        p->setPen(QColor("#a1a1a1")); p->drawLine(0,23,width,23);
        QFont font("Noto Sans"); font.setPixelSize(13); font.setWeight(QFont::Medium);
        p->setFont(font);
        QRect label(68,0,qMax(0,width-136),23);
        auto caption = QFontMetrics(font).elidedText(window()->caption(),Qt::ElideMiddle,label.width());
        p->setPen(QColor(255,255,255,160)); p->drawText(label.translated(0,1),Qt::AlignCenter,caption);
        p->setPen(QColor(active?"#202020":"#707070")); p->drawText(label,Qt::AlignCenter,caption);
        for(auto light: lights) light->paint(p,area);
        p->restore();
    }
};

K_PLUGIN_FACTORY_WITH_JSON(GlacierFactory,"frame.json", registerPlugin<Frame>();)
#include "frame.moc"
