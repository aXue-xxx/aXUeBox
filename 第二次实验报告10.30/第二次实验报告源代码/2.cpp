#include<iostream>
using namespace std;
bool func(int x){
    if(x==1)
    return false;
    else if(x==2)    //2为质数
    return true;
    else if(x%2==0)  //排除偶数
    return false;
    else {
        int time=0;
        for(int i=3;i<x;i=i+2){
            if(x%i==0) time++;
        }
        if(time==0) return true;
        else return false;
    }
}
int main(){
    int n;
    cin>>n;
    cout<<func(n)<<endl;
    return 0;
}