#include<iostream>
using namespace std;
int getPower1(int x,int y){
    if(y<0) return 0;
    if(y==0) return 1;
    if(y>0) return x*getPower1(x,y-1);
}

double getPower2(double x,int y){
    if(y<0) return 0;
    if(y==0) return 1;
    if(y>0) return x*getPower2(x,y-1);
}

int main(){
    int a,c;
    double b;
    cin>>a>>b>>c;
    cout<<getPower1(a,c)<<"   "<<getPower2(b,c)<<endl;
    return 0;
}
