#include<iostream>
using namespace std;

class BaseClass{
public:
    void fn1(){cout<<"Base fn1 finished"<<endl;};
    void fn2(){cout<<"Base fn2 finished"<<endl;};
};

class DerivedClass:public BaseClass{
public:
    void fn1(){cout<<"Derived fn1 finished"<<endl;};
    void fn2(){cout<<"Derived fn2 finished"<<endl;};
};

int main(){
    DerivedClass a;
    BaseClass* p=&a;
    DerivedClass* pa=&a;
    pa->fn1(); pa->fn2();
    a.fn1(); a.fn2();
    p->fn1(); p->fn2();
    return 0;
}