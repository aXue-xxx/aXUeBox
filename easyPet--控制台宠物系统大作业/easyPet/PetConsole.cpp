// PetConsole.cpp —— 控制台显示、宠物创建与交互循环实现

#include "PetConsole.h"

#include <algorithm>
#include <iomanip>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 控制台显示
// ---------------------------------------------------------------------------

std::string formatBar(int value, int width) {
    const int filled = clampInt((value * width + 50) / 100, 0, width);
    return "[" + std::string(static_cast<std::size_t>(filled), '#') +
           std::string(static_cast<std::size_t>(width - filled), '.') + "]";
}

std::string formatSigned(int number) {
    return (number > 0 ? "+" : "") + std::to_string(number);
}

std::string formatAttrLine(const Attributes& attrs) {
    return "饥饿 " + std::to_string(attrs.hunger) + "/100 | 精力 " +
           std::to_string(attrs.energy) + "/100 | 情绪 " + std::to_string(attrs.mood) + "/100";
}

std::string formatBeforeAfter(const BehaviorRecord& record) {
    std::vector<std::string> parts;
    parts.push_back("饥饿 " + std::to_string(record.before.hunger) + " -> " +
                    std::to_string(record.after.hunger) + " (" +
                    formatSigned(record.after.hunger - record.before.hunger) + ")");
    parts.push_back("精力 " + std::to_string(record.before.energy) + " -> " +
                    std::to_string(record.after.energy) + " (" +
                    formatSigned(record.after.energy - record.before.energy) + ")");
    parts.push_back("情绪 " + std::to_string(record.before.mood) + " -> " +
                    std::to_string(record.after.mood) + " (" +
                    formatSigned(record.after.mood - record.before.mood) + ")");
    return joinStrings(parts, " | ");
}

std::string formatTurn(const BehaviorRecord& record) {
    std::vector<std::string> lines;
    lines.push_back("[第 " + std::to_string(record.turn) + " 回合] 操作：" +
                    commandLabel(record.command) + " -> 当前行为：" +
                    petStateLabel(record.state));

    const std::optional<PetState> expected = directBehavior(record.command);
    if (expected.has_value() && record.state != *expected) {
        lines.push_back("  状态机接管：你选择了“" + commandLabel(record.command) +
                        "”，但本轮实际执行“" + petStateLabel(record.state) + "”。");
    }
    lines.push_back("  触发原因：" + record.reason);
    lines.push_back("  属性变化：" + formatBeforeAfter(record));
    lines.push_back("  效果说明：" + record.effectNote);
    lines.push_back("  最新属性：" + formatAttrLine(record.after) + " | 玩耍偏好 " +
                    std::to_string(record.preferenceAfter) + "/" +
                    std::to_string(kMaxPlayPreference));
    if (record.scores.has_value()) {
        std::vector<std::string> scoreParts;
        for (PetState state : kBehaviorPriority) {
            scoreParts.push_back(petStateLabel(state) + " " +
                                 std::to_string(record.scores->at(state)));
        }
        lines.push_back("  行为评分：" + joinStrings(scoreParts, "、"));
    }
    return joinStrings(lines, "\n");
}

void printStatus(const Pet& pet, std::ostream& out) {
    out << "\n================ 宠物状态 ================\n";
    out << "名字：" << pet.name() << "\n";
    out << "已完成回合：" << pet.turnsCompleted() << "\n";
    out << "当前状态：" << petStateLabel(pet.state()) << "\n";
    out << "饥饿 " << formatBar(pet.hunger()) << " " << std::setw(3) << pet.hunger()
        << "/100  （0=饱足，100=极饿）\n";
    out << "精力 " << formatBar(pet.energy()) << " " << std::setw(3) << pet.energy()
        << "/100  （0=耗尽，100=充沛）\n";
    out << "情绪 " << formatBar(pet.mood()) << " " << std::setw(3) << pet.mood()
        << "/100  （0=低落，100=开心）\n";
    out << "玩耍偏好：" << pet.playPreference() << "/" << kMaxPlayPreference
        << "（每次玩耍 +2，只影响“等待”回合的评分）\n";
    out << "上次触发原因：" << pet.lastReason() << "\n";
    out << "==========================================\n";
}

void printHistory(const Pet& pet, std::ostream& out, std::size_t limit) {
    const std::vector<BehaviorRecord>& records = pet.history();
    if (records.empty()) {
        out << "还没有行为记录，先输入 1-4 让它动起来吧。\n";
        return;
    }
    const std::size_t shownCount = std::min(limit, records.size());
    const std::size_t start = records.size() - shownCount;
    out << "\n================ 行为记录（共 " << records.size() << " 条，显示最近 "
        << shownCount << " 条） ================\n";
    for (std::size_t i = start; i < records.size(); ++i) {
        const BehaviorRecord& record = records[i];
        out << "第 " << record.turn << " 回合 | 操作：" << commandLabel(record.command)
            << " | 行为：" << petStateLabel(record.state) << "\n";
        out << "  属性(饥饿/精力/情绪)：" << record.before.hunger << "/" << record.before.energy
            << "/" << record.before.mood << " -> " << record.after.hunger << "/"
            << record.after.energy << "/" << record.after.mood << " | 偏好 "
            << record.preferenceAfter << "/" << kMaxPlayPreference << "\n";
        out << "  原因：" << record.reason << "\n";
    }
    out << std::string(72, '=') << "\n";
}

void printMenu(std::ostream& out) {
    out << "---------------- 操作菜单 ----------------\n";
    out << "1 喂食    2 玩耍    3 休息    4 等待一回合\n";
    out << "5 状态    6 行为记录 7 保存    8 帮助\n";
    out << "0 保存并退出\n";
    out << "------------------------------------------\n";
}

void printHelp(std::ostream& out) {
    out << R"(================ 操作与规则帮助 ================
指令：1/feed 喂食，2/play 玩耍，3/rest 休息，4/wait 等待，
      5/status 状态，6/history 记录，7/save 保存，8/help 帮助，0/quit 退出。

属性（均为 0..100，超出会被限制在边界）：
  饥饿值：0=饱足，100=极饿；精力：0=耗尽，100=充沛；情绪：0=低落，100=开心。

行为效果：
  进食：饥饿 -32，精力 -2，情绪 +5；若进食前饥饿已是 0，则吃撑：情绪 -8，精力 -1，饥饿仍为 0。
  玩耍：饥饿 +10，精力 -24，情绪 +9，玩耍偏好 +2（上限 20）。
  睡眠：饥饿 +5，精力 +26，情绪 +2。
  空闲：饥饿 +5，精力 -3，情绪 -2。

状态机硬性优先级：睡眠 > 进食 > 玩耍 > 空闲
  1) 上回合在睡眠且精力 < 50：继续睡眠，本轮喂食/玩耍/休息都不执行。
  2) 精力 <= 20：强制睡眠，即使同时饥饿也先睡。
  3) 饥饿值 >= 75 且精力 > 20：强制进食，覆盖玩耍/休息/等待。
  4) 其余情况：喂食->进食，玩耍->玩耍，休息->睡眠；
     选择“等待”时按评分选最高分，同分按上述优先级打破平局。

“等待”评分（整数运算，无随机数）：
  空闲 = 40
  睡眠 = 20 + 2 * max(0, 45 - 精力)
  进食 = 20 + 2 * max(0, 饥饿 - 55)
  玩耍 = 20 + 2 * max(0, 45 - 情绪) + 玩耍偏好
================================================
)";
}

// ---------------------------------------------------------------------------
// 创建宠物、交互循环、命令行参数
// ---------------------------------------------------------------------------

Pet createPetInteractively(const std::optional<std::string>& name, std::istream& in,
                           std::ostream& out) {
    if (name.has_value()) {
        return Pet(*name);
    }

    out << "请给宠物起个名字（1-" << kMaxNameLength << " 个字符，直接回车使用“"
        << kDefaultName << "”）：" << std::flush;
    std::string raw;
    if (!std::getline(in, raw)) {
        out << "\n";
        raw.clear();
    }

    std::string candidate = normalizeName(raw);
    if (candidate.empty()) {
        candidate = kDefaultName;
    }
    while (true) {
        try {
            return Pet(candidate);
        } catch (const PetError& exc) {
            out << "名字不合法：" << exc.what() << "\n";
            out << "请重新输入名字：" << std::flush;
            if (!std::getline(in, raw)) {
                out << "\n";
                candidate = kDefaultName;
            } else {
                candidate = normalizeName(raw);
                if (candidate.empty()) {
                    candidate = kDefaultName;
                }
            }
        }
    }
}

int runInteractive(Pet& pet, const SaveRepository& repo, std::istream& in, std::ostream& out) {
    bool saveWarningShown = false;

    while (true) {
        out << "\n> " << std::flush;
        std::string raw;
        if (!std::getline(in, raw)) {
            out << "\n检测到输入结束，正在保存存档...\n";
            break;
        }

        const std::optional<Command> command = parseCommand(raw);
        if (!command.has_value()) {
            if (!trimCopy(raw).empty()) {
                out << "无法识别的指令，请输入 8 查看帮助。\n";
            }
            continue;
        }

        if (*command == Command::Quit) {
            out << "正在保存并退出...\n";
            break;
        }

        if (*command == Command::Status) {
            printStatus(pet, out);
            continue;
        }

        if (*command == Command::History) {
            printHistory(pet, out);
            continue;
        }

        if (*command == Command::Help) {
            printHelp(out);
            continue;
        }

        if (*command == Command::Save) {
            try {
                repo.save(pet);
                out << "已保存到：" << displayPath(repo.path()) << "\n";
            } catch (const SaveError& exc) {
                out << "保存失败：" << exc.what() << "\n";
            }
            continue;
        }

        // 会推进回合的指令：喂食 / 玩耍 / 休息 / 等待
        try {
            const BehaviorRecord record = pet.performTurn(*command);
            out << formatTurn(record) << "\n";
            try {
                repo.save(pet);
                saveWarningShown = false;
            } catch (const SaveError& exc) {
                if (!saveWarningShown) {
                    out << "警告：自动保存失败（之后仍会重试）：" << exc.what() << "\n";
                    saveWarningShown = true;
                }
            }
        } catch (const std::exception& exc) {
            out << "操作失败：" << exc.what() << "\n";
        }
    }

    // 离开循环时做一次最终保存（正常退出或输入结束都会走到这里）
    try {
        repo.save(pet);
        out << "存档已保存：" << displayPath(repo.path()) << "（第 " << pet.turnsCompleted()
            << " 回合，" << pet.history().size() << " 条行为记录）\n";
        return 0;
    } catch (const SaveError& exc) {
        out << "保存失败：" << exc.what() << "\n";
        return 1;
    }
}
