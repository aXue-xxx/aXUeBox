#include<iostream>
#include<string>
using namespace std;

void reverse(string& s,int beg,int end) {
	if (beg >= end) return;
	
	char temp;
	temp = s[beg];
	s[beg] = s[end];
	s[end] = temp;

	reverse(s, beg + 1, end - 1);
}

void reverse(string& s) {           //通过函数重载来回归题目，同时避免我来输入长度，让它自己算
	reverse( s, 0 ,s.size()-1); 
}

int main() {
	cout << "Input something" << endl;
	string a;
	cin >> a;

	reverse(a);
	cout << a << endl;
	return 0;
}
