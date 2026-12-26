#include<iostream>
using namespace std;

class SimpleCircle {
	static const double Pi;
	int* itsRadius;
public:
	SimpleCircle(int r=0);

	~SimpleCircle();

	double getR();
	double getC();
	double getS();
};

const double SimpleCircle::Pi = 3.1415926;   

SimpleCircle::SimpleCircle(int r) { //通过构造函数开辟一个内存来放r
	itsRadius = new int;
	*itsRadius = r;
	cout << "Create a circle,whose radius is " << r << endl;
}

SimpleCircle::~SimpleCircle() {
	delete itsRadius;        //删除new开辟的那块内存，地址给了its。删除地址
	itsRadius = nullptr;     //its现在里面的地址被删了，得置空
	cout << "Destruct the circle" << endl;
}

double SimpleCircle::getR() {
	return *itsRadius;
}

double SimpleCircle::getC() {
	return (*itsRadius) * 2 * Pi;
}

double SimpleCircle::getS() {
	return (*itsRadius) * (*itsRadius) * Pi;
}

int main() {
	SimpleCircle c1(3);
	cout << "The radius of the circle is " << c1.getR() << endl;
	cout << "The    C   of the circle is " << c1.getC() << endl;
	cout << "The    S   of the circle is " << c1.getS() << endl;
	return 0;
}
