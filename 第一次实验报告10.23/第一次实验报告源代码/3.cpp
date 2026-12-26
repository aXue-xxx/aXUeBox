#include<iostream>
#include<string>
using namespace std;
int main(){
    cout<<"请输入一个整数"<<endl;
    string s;
    int time=0;
    cin>>s;
    for(int i=0;i<s.size()/2;i++){
        if(s[i]==s[s.size()-1-i])              //也可以用break
        time++;                             
    }
    if(time==s.size()/2)
    cout<<"该数为回文数"<<endl;
    else cout<<"该数不是回文数"<<endl;
    return 0;
}