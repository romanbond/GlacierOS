#include "../desktop/math.h"
int main() {
    if(Arithmetic::evaluate("(7+5) × 3 - 4/2")!=QString("34")) return 1;
    if(Arithmetic::evaluate("42/0") || Arithmetic::evaluate("abc()") || Arithmetic::evaluate("(5+")) return 2;
    if(Arithmetic::evaluate("-4.5÷3")!=QString("-1.5")) return 3;
    if(Arithmetic::evaluate("1.5e-5*100000")!=QString("1.5")) return 4;
    if(Arithmetic::evaluate("5e-"))return 5;
    return 0;
}
