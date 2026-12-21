// PetCli.cpp —— 命令行参数解析与应用启动流程实现

#include "PetCli.h"

#include "Pet.h"
#include "PetCommon.h"
#include "PetConsole.h"
#include "PetDemo.h"
#include "PetSave.h"

#include <exception>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

void printUsage(std::ostream& out, const std::string& program) {
    out << "用法：" << program << " [选项]\n"
        << "选项：\n"
        << "  --save <路径>   存档文件路径（默认：当前目录下 pet_save.json）\n"
        << "  --new           忽略已有存档并重新创建宠物（旧存档会在首次保存时被覆盖）\n"
        << "  --name <名字>   新建宠物时直接指定名字，跳过起名提示\n"
        << "  --demo          运行验收演示后退出（使用临时目录，不影响正式存档）\n"
        << "  -h, --help      显示本帮助\n";
}

// args 为去掉程序名后的 UTF-8 参数列表
ArgParseResult parseArguments(const std::vector<std::string>& args, CliOptions& options,
                              std::string& error) {
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg == "--help" || arg == "-h") {
            return ArgParseResult::Help;
        }
        if (arg == "--new") {
            options.newGame = true;
        } else if (arg == "--demo") {
            options.demo = true;
        } else if (arg == "--save") {
            if (i + 1 >= args.size()) {
                error = "--save 需要一个路径参数";
                return ArgParseResult::Error;
            }
            options.savePath = pathFromUtf8(args[++i]);
        } else if (arg.rfind("--save=", 0) == 0) {
            options.savePath = pathFromUtf8(arg.substr(7));
        } else if (arg == "--name") {
            if (i + 1 >= args.size()) {
                error = "--name 需要一个名字参数";
                return ArgParseResult::Error;
            }
            options.name = args[++i];
        } else if (arg.rfind("--name=", 0) == 0) {
            options.name = arg.substr(7);
        } else {
            error = "未知参数：" + arg;
            return ArgParseResult::Error;
        }
    }
    if (options.savePath.empty()) {
        error = "--save 路径不能为空";
        return ArgParseResult::Error;
    }
    return ArgParseResult::Ok;
}


int runApplication(int argc, char* argv[]) {
#ifdef _WIN32
    setupConsoleUtf8();
#endif

    std::string program = "virtual_pet";
    std::vector<std::string> args;
    for (int i = 0; i < argc; ++i) {
        std::string converted = argumentToUtf8(argv[i]);
        if (i == 0) {
            if (!converted.empty()) {
                program = converted;
            }
        } else {
            args.push_back(std::move(converted));
        }
    }

    CliOptions options;
    std::string argError;
    const ArgParseResult argResult = parseArguments(args, options, argError);
    if (argResult == ArgParseResult::Help) {
        printUsage(std::cout, program);
        return 0;
    }
    if (argResult == ArgParseResult::Error) {
        std::cerr << "参数错误：" << argError << "\n\n";
        printUsage(std::cerr, program);
        return 2;
    }

    if (options.demo) {
        try {
            runAcceptanceDemo(std::cout);
        } catch (const std::exception& exc) {
            std::cerr << "\n演示失败：" << exc.what() << "\n";
            return 1;
        }
        return 0;
    }

    const SaveRepository repo(options.savePath);
    std::optional<Pet> pet;

    if (!options.newGame) {
        try {
            pet = repo.load();
        } catch (const SaveError& exc) {
            std::cout << "警告：" << exc.what() << "\n";
            try {
                const std::optional<std::filesystem::path> backup = repo.backupCorrupt();
                if (backup.has_value()) {
                    std::cout << "损坏的存档已备份为：" << displayPath(*backup) << "\n";
                }
            } catch (const std::exception& backupExc) {
                std::cout << "警告：备份损坏存档失败：" << backupExc.what() << "\n";
            }
            pet = std::nullopt;
        }
    }

    if (pet.has_value()) {
        std::cout << "检测到存档，已自动读取：" << pet->name() << "（已完成 "
                  << pet->turnsCompleted() << " 回合，" << pet->history().size()
                  << " 条行为记录）\n";
        std::cout << "将从上次进度继续；若要重新开始，请退出后使用 --new 参数。\n";
    } else {
        try {
            pet = createPetInteractively(options.name, std::cin, std::cout);
        } catch (const PetError& exc) {
            std::cout << "创建宠物失败：" << exc.what() << "\n";
            return 2;
        }
        std::cout << "已创建宠物：" << pet->name() << "\n";
        try {
            repo.save(*pet);
        } catch (const SaveError& exc) {
            std::cout << "提示：初始存档暂未写入（" << exc.what()
                      << "），之后每回合仍会尝试自动保存。\n";
        }
    }

    std::cout << std::string(56, '-') << "\n";
    std::cout << "欢迎来到虚拟宠物系统。每回合会自动保存，输入 8 可查看完整规则。\n";
    printMenu(std::cout);
    printStatus(*pet, std::cout);
    return runInteractive(*pet, repo, std::cin, std::cout);
}
