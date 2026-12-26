#include "1.h"
#include <iostream>

int Cat::numOfCats=0;
Cat::Cat(){
    numOfCats++;
    std::cout<<"Cat + 1"<<std::endl;
}

void Cat::getNumOfCats(){
    std::cout<<"The number of cats is"<<numOfCats<<std::endl;
}

Cat::~Cat(){
    numOfCats--;
    std::cout<<"Cat - 1"<<std::endl;
    std::cout<<numOfCats<<"cats remaining"<<std::endl;
}