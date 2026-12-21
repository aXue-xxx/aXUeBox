#pragma once

// PetDemo.h —— --demo 验收演示

#include "Pet.h"

#include <iostream>
#include <ostream>
#include <vector>

void runAcceptanceDemo(std::ostream& out = std::cout);

// 按给定指令序列重放一局，返回最终宠物状态（供确定性测试复用）
Pet replayScript(const std::vector<Command>& commands);
