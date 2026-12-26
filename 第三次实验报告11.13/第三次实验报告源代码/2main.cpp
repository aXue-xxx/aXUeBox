#include "2.h"
#include <iostream>
using namespace std;

int main(){
    X x(5);
    x.showX();
    Y y;
    Z z;
    z.f(x);
    x.showX();
    h(x);
    x.showX();
    y.g(x);
    x.showX();
    return 0;
}