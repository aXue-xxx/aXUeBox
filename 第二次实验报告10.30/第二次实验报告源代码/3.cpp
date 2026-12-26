#include<iostream>
using namespace std;
int func1(int x,int y){          //公因数
    int z=(x<y)?x:y;
    int max=0;
    for(int i=2;i<=z;i++){
        if((x%i==0)&&(y%i==0))
        max=i;
    }
    return max;
}

int func2(int x,int y){          //公倍数
    int z=(x>y)?x:y;            
    int min=0;
    for(int i=z;1;i++){
        if((i%x==0)&&(i%y==0)){
            min=i;
            break;
        }
    }
    return min;
}
//思路二：通过辗转相除求得公约数，然后x*y/公约数r求得公倍数
int main(){
    int m,n;
    cin>>m>>n;
    cout<<func1(m,n)<<"  "<<func2(m,n)<<endl;
    return 0;
}