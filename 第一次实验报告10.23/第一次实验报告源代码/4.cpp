#include<iostream>
using namespace std;
int main(){
    cout<<"请输入一个三位数整数："<<endl;
    int n;
    cin>>n;
    int a=n/100;
    int b=n/10%10;
    int c=n%10;
    if(a*a*a+b*b*b+c*c*c==n)
    cout<<"该数为水仙花数"<<endl;
    else cout<<"该数不是水仙花数"<<endl;
    return 0;
}