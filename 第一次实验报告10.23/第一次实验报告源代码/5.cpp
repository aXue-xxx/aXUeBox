#include<iostream>
#include<vector>
using namespace std;
int main (){
    cout<<"请输入两个整数"<<endl;
    int a,n,sum=0;
    cin>>a>>n;
    vector<int> arr(n);
    arr[0]=a;
    for(int i=1;i<n;i++){
        arr[i]=a*10+a;
        sum=sum+arr[i];
    }
    cout<<sum<<endl;
}