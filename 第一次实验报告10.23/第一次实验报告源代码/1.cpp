#include<iostream>
using namespace std;
int main(){
    double pr,gain=0;
    cout<<"请输入利润（单位：万元）："<<endl;
    cin>>pr;
    if(pr<=10)
    gain=pr*0.1;
    else if(pr<=20&&pr>=10)
    gain=10*0.1+(pr-10)*0.075;
    else if(pr>=20&&pr<=40)
    gain=10*0.1+10*0.075+(pr-20)*0.05;
    else if(pr>=40&&pr<=60)
    gain=10*0.1+10*0.075+20*0.05+(pr-40)*0.03;
    else if(pr>=60&&pr<=100)
    gain=10*0.1+10*0.075+20*0.05+20*0.03+(pr-60)*0.015;
    else gain=10*0.1+10*0.075+20*0.05+20*0.03+40*0.015+(pr-100)*0.01;
    cout<<"故提成为："<<endl;
    cout<<gain<<endl;
    return 0;
}
