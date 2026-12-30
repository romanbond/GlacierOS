#pragma once
#include <QString>
#include <cmath>
#include <optional>

// Parse bounded arithmetic without evaluating application code.
class Arithmetic {
    QString input;
    int pos=0;
    bool valid=true;
    bool take(QChar c) {
        if(pos<input.size() && input[pos]==c) {++pos;return true;}
        return false;
    }
    double factor() {
        if(take('-')) return -factor();
        if(take('+')) return factor();
        if(take('(')) {auto v=sum();if(!take(')')) valid=false;return v;}
        int begin=pos;
        while(pos<input.size() && (input[pos].isDigit() || input[pos]=='.')) ++pos;
        if(take('e') || take('E')) {
            if(!take('-'))take('+');
            while(pos<input.size() && input[pos].isDigit())++pos;
        }
        bool ok=false;
        auto v=input.mid(begin,pos-begin).toDouble(&ok);
        if(!ok) valid=false;
        return v;
    }
    double product() {
        double n=factor();
        for(;;) {
            if(take('*')) n*=factor();
            else if(take('/')) {double d=factor();if(!d) valid=false;else n/=d;}
            else return n;
        }
    }
    double sum() {
        double n=product();
        for(;;) {
            if(take('+')) n+=product();
            else if(take('-')) n-=product();
            else return n;
        }
    }
public:
    static std::optional<QString> evaluate(QString expr) {
        if(expr.size()>128 || expr.trimmed().isEmpty()) return {};
        Arithmetic a;
        a.input=expr.remove(' ').replace("×","*").replace("÷","/").replace("−","-");
        double n=a.sum();
        if(!a.valid || a.pos!=a.input.size() || !std::isfinite(n)) return {};
        return QString::number(n,'g',12);
    }
};
