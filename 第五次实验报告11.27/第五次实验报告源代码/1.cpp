#include<iostream>
using namespace std;

class Shape{
protected:
    double area,perim;
public:
    virtual void getArea()=0;
    virtual void getPerim()=0;
    Shape(double=0,double=0);
};

class Rectangle:public Shape{
    double length,width;
public:
    Rectangle(double =0,double =0);
    void getArea();
    void getPerim();
};

class Circle:public Shape{
    double radius;
    static const double Pi;
public:
    Circle( double =0);
    void getArea();
    void getPerim();
};

const double Circle::Pi=3.1415926;

Shape::Shape(double a,double b):area(a),perim(b){}

Rectangle::Rectangle(double a,double b):Shape(),length(a),width(b){
    cout<<"Create a rectangle"<<endl;
}

Circle::Circle(double r):Shape(),radius(r){
    cout<<"Create a Circle"<<endl;
}

void Rectangle::getArea(){
    area=length*width;
    cout<<"The area of the rectangle is "<<area<<endl;
}

void Rectangle::getPerim(){
    perim=2*(length+width);
    cout<<"The perim of the rectangle is "<<perim<<endl;
}

void Circle::getArea(){
    area=Pi*radius*radius;
    cout<<"The area of the circle is "<<area<<endl;
}

void Circle::getPerim(){
    perim=2*Pi*radius;
    cout<<"The perim of the circle is "<<perim<<endl;
}

int main(){
    Circle c(5);
    c.getArea();
    c.getPerim();

    Rectangle r(5,6);
    r.getArea();
    r.getPerim();

    Shape *p;
    p=&c;
    p->getArea();
    p->getPerim();

    p=&r;
    p->getArea();
    p->getPerim();
    
    return 0;
}