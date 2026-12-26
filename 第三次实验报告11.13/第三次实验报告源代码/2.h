#pragma once
void h(X &x);

class X;
class Y;         //向前引用声明

class Y{
public:
    void g(X &x);                //向前引用声明，让Y认识X
};

class X{
    int i;
public:
    friend void h(X &x);
    friend void Y::g(X &x);      //Y必须声明在前面，否则X不知道这个函数
    friend class Z;
    void showX();
    X(int x);
    ~X();
};

class Z{
public:
    void f(X &x);
};

