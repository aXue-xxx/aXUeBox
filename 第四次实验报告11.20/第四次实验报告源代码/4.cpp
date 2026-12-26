#include<iostream>
#include<string>
using namespace std;

int getNum(string& a) {
	int n = 0;
	for (int i = 0;i < a.size();i++) {
		if (a[i] == ' ' || a[i] == ',' || a[i] == '.') n++;
	}
	return a.size()-n;
}

int main() {

	cout << "Input a English setence" << endl;
	string s;
	cin.ignore();   //丢弃换行符，避免getline读取
	cin >> s;
	getline(cin, s);  //只在回车停下


	cout << "The number of the letters is " << getNum(s);
	return 0;
}
