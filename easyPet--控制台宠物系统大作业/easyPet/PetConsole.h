#pragma once

// PetConsole.h —— 控制台显示、宠物创建与交互循环

#include "Pet.h"
#include "PetSave.h"

#include <cstddef>
#include <iostream>
#include <optional>
#include <string>

std::string formatBar(int value, int width = 10);
std::string formatSigned(int number);
std::string formatAttrLine(const Attributes& attrs);
std::string formatBeforeAfter(const BehaviorRecord& record);
std::string formatTurn(const BehaviorRecord& record);
void printStatus(const Pet& pet, std::ostream& out = std::cout);
void printHistory(const Pet& pet, std::ostream& out = std::cout,
                  std::size_t limit = kHistoryDisplayLimit);
void printMenu(std::ostream& out = std::cout);
void printHelp(std::ostream& out = std::cout);
Pet createPetInteractively(const std::optional<std::string>& name, std::istream& in,
                           std::ostream& out);
int runInteractive(Pet& pet, const SaveRepository& repo, std::istream& in = std::cin,
                   std::ostream& out = std::cout);
