#include<iostream>
using namespace std;
int fn1() {
	int* p = new int(5);   //new开辟的内存要手动删除delete
	int* temp = p;         //防止内存泄漏
	return *temp;
	delete p;
}
int main() {
	int a = fn1();
	cout << "the value of a is :"<< a;
	return 0;
}
