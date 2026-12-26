#include<iostream>
using namespace std;

class Point{
    int x,y;
public:
    Point(int xx=0,int yy=0):x(xx),y(yy){
        cout<<"Create a Point"<<endl;
    }

    void showPoint(){
        cout<<"("<<x<<","<<y<<")"<<endl;
    }

    Point operator++(){
        ++x;
        ++y;
        return *this;
    }

     Point operator++(int){
        Point temp=*this;
        ++x;
        ++y;
        return temp;
    }
};

int main(){
    Point p(3,5);
    (p++).showPoint();
    (++p).showPoint();
    return 0;
}