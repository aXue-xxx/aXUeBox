#include "2.h"
#include<iostream>
using namespace std;

X::X(int x=0):i(x){
    cout<<"Create a object"<<endl;
}

void X::showX(){
    cout<<"i = "<<i<<endl;
}

void h(X &x){
    x.i += 10;
}

void Y::g(X &x){
    x.i += 1;
}

void Z::f(X &x){
    x.i += 5;
}

X::~X(){
    cout<<"Desturct the object"<<endl;
}