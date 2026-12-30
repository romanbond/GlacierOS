// A deterministic, original star field for Glacier. Coordinates use the image height as one unit.
#include <QImage>
#include <QPainter>
#include <QRandomGenerator>
#include <cmath>
#include <algorithm>

static double noise(int x,int y) {
    quint32 n=quint32(x)*1597334677u+quint32(y)*3812015801u;
    n=(n^(n>>16))*2246822519u;
    return double(n^(n>>13))/4294967295.;
}
static double smooth(double x,double y){
    int a=int(floor(x)), b=int(floor(y));
    x-=a; y-=b; x=x*x*(3-2*x); y=y*y*(3-2*y);
    return (1-y)*((1-x)*noise(a,b)+x*noise(a+1,b))+y*((1-x)*noise(a,b+1)+x*noise(a+1,b+1));
}
static double cloud(double x,double y){
    double a=.53,n=0;
    for(int i=0;i<8;++i) {
        n+=a*(smooth(x,y)-.5);
        double k=x*1.82+y*.93; y=y*1.82-x*.93; x=k; a*=.55;
    }
    return n;
}
double band(double d,double w) {return std::exp(-d*d/(w*w));}
int main(int argc,char **argv) {
    if(argc!=2) return 1;
    const int W=3840,H=2160;
    QImage sky(W,H,QImage::Format_RGB32);
    for(int j=0;j<H;++j) {
        auto row=reinterpret_cast<QRgb*>(sky.scanLine(j));
        for(int i=0;i<W;++i) {
            double x=double(i)/W,y=double(j)/H;
            double dust=cloud(5*x+23,8*y+9);
            double v=y-.8+.58*x+.10*std::sin(5*x)-.17*dust;
            double gas=cloud(7*x+100,16*v);
            double mist=band(v,.22)*(.48+gas+.6*dust);
            double ray=(y-.34)/(1.37-x);
            double glow=band(x-.73,.41)*band(y-.38,.36);
            double light=band(v+.034,.058)*band(x-.77,.2)*(.54+gas);
            double veil=band(ray-.12,.06)+.8*band(ray+.15,.05)+.34*band(ray+.32,.018);
            double blue=band(x-.38,.68)*band(y-.78,.33);
            double grain=4*(noise(i,j)-.5);
            auto rgb=[&](double n){return std::clamp(int(n+grain),0,255);};
            row[i]=qRgb(rgb(12+123*mist+78*glow+165*light+10*blue+23*veil),
                rgb(9+31*mist+9*glow+142*light+36*blue+8*veil),
                rgb(35+119*mist+56*glow+100*light+65*blue+34*veil));
        }
    }
    QRandomGenerator rand(106);
    QPainter painter(&sky); painter.setRenderHint(QPainter::Antialiasing);
    painter.setCompositionMode(QPainter::CompositionMode_Plus);
    painter.setPen(Qt::NoPen);
    for(int n=0;n<30000;++n) {
        double x=rand.generateDouble()*W,y=rand.generateDouble()*H;
        double intensity=std::pow(rand.generateDouble(),9);
        double radius=.34+intensity*.98;
        if(n<240) radius+=rand.generateDouble()*1.6;
        QColor star=rand.bounded(3)?QColor(178,212,255):QColor(255,222,213);
        star.setAlpha(int(65+185*intensity));
        if(n<240) {
            QRadialGradient halo(x,y,radius*7);
            halo.setColorAt(0,QColor(210,228,255,190));
            halo.setColorAt(.24,QColor(153,189,255,59));halo.setColorAt(1,QColor(80,104,255,0));
            painter.setBrush(halo);painter.drawEllipse(QPointF(x,y),radius*7,radius*7);
            if(n<28) {
                painter.setBrush(QColor(255,244,255,140));
                painter.drawEllipse(QPointF(x,y),.7,radius*5);
                painter.drawEllipse(QPointF(x,y),radius*5,.7);
            }
        }
        painter.setBrush(star);painter.drawEllipse(QPointF(x,y),radius,radius);
    }
    painter.end();
    return sky.save(argv[1])?0:1;
}
