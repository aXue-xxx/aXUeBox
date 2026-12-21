#pragma once

// PetCli.h —— 命令行参数解析与应用启动流程

#include <filesystem>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

struct CliOptions {
    std::filesystem::path savePath = "pet_save.json";
    bool newGame = false;
    bool demo = false;
    std::optional<std::string> name;
};

enum class ArgParseResult { Ok, Help, Error };

void printUsage(std::ostream& out, const std::string& program);

// args 为去掉程序名后的 UTF-8 参数列表
ArgParseResult parseArguments(const std::vector<std::string>& args, CliOptions& options,
                              std::string& error);

int runApplication(int argc, char* argv[]);
