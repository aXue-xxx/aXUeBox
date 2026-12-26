#include<iostream>
using namespace std;
short int func(unsigned short int x,unsigned short int y){
    if(y==0)
    return -1;
    else return x/y;
}
int main(){
    int m,n;
    cin>>m>>n;
    cout<<func(m,n)<<endl;
    return 0;
}