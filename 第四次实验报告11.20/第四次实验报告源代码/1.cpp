#include <iostream>
using namespace std;
int main() {
	int* p = nullptr;   //将指针悬空或及时绑定一个地址
	int a;              //避免野指针搞破坏
	p = &a;
	*p = 9;
	cout << "the value at p :"<< *p;
	return 0;
}
