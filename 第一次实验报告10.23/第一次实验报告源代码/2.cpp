#include<iostream>
using namespace std;
int main(){
    cout<<"请给电影打分 满分10分 "<<endl;
    int score;
    cin>>score;
    if(score==10||score==9)
    cout<<"你认为电影经典"<<endl;
    else if(score==8||score==7)
    cout<<"你认为电影非常好"<<endl;
    else if(score==6||score==5)
    cout<<"你认为电影一般"<<endl;
    else
    cout<<"你认为电影烂片"<<endl;
    return 0;
}