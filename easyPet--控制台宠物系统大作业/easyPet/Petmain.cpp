// Petmain.cpp —— 程序入口
// 具体流程在 PetCli.cpp 的 runApplication() 中实现。

#include "PetCli.h"

#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        return runApplication(argc, argv);
    } catch (const std::exception& exc) {
        std::cerr << "程序异常：" << exc.what() << "\n";
        return 1;
    }
}
