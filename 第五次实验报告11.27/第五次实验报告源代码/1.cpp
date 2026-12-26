#include<iostream>
using namespace std;

class Shape{
protected:
    double area;
public:
    double getArea(){
        return area;
    };
    Shape():area(0){};
};

class Rectangle:public Shape{
    double length;
    double width;
public:
    double getArea(){
        area=length*width;
        return area;
    };
    void setL(double a){length=a;}
    void setW(double b){width=b;}
    Rectangle(int a=0,int b=0):Shape(),length(a),width(b){
        cout<<"Create a rectangle"<<endl;
        if(a==b){cout<<"The rectangle is a square"<<endl;}
    }
};

class Circle:public Shape{
    double radius;
    static const double Pi;
public:
    double getArea(){
        area=Pi*radius*radius;
        return area;
    };
    void setR(double r){radius=r;}
    Circle(double r=0):Shape(),radius(r){
        cout<<"Create a circle"<<endl;
    }
};

const double Circle::Pi=3.1415926;

int main(){
    Circle c1(5);
    cout<<c1.getArea()<<endl;
    Rectangle r1(3,6);
    cout<<r1.getArea()<<endl;
    Rectangle r2(4,4);
    cout<<r2.getArea()<<endl;
    return 0;
}