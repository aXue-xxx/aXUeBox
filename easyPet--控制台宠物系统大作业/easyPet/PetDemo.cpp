// PetDemo.cpp —— --demo 验收演示实现

#include "PetDemo.h"

#include "Pet.h"
#include "PetCommon.h"
#include "PetConsole.h"
#include "PetSave.h"

#include <array>
#include <filesystem>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 验收演示（--demo）
// ---------------------------------------------------------------------------

void demoRequire(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("演示断言失败：" + message);
    }
}

void demoHeader(std::ostream& out, const std::string& title) {
    out << "\n" << std::string(70, '=') << "\n" << title << "\n" << std::string(70, '=') << "\n";
}

void demoContinuousFeeding(std::ostream& out) {
    demoHeader(out, "演示 1/6：连续喂食（饥饿值触底 + 吃撑惩罚）");
    Pet pet("团子");
    out << "初始：" << formatAttrLine(pet.attributes()) << "，状态：" << petStateLabel(pet.state())
        << "\n";
    std::vector<BehaviorRecord> records;
    for (int i = 0; i < 4; ++i) {
        records.push_back(pet.performTurn(Command::Feed));
    }
    for (const BehaviorRecord& record : records) {
        out << "  第 " << record.turn << " 回合 喂食 -> " << petStateLabel(record.state) << "："
            << formatBeforeAfter(record) << "\n";
        if (record.effectNote.find("吃撑") != std::string::npos) {
            out << "    " << record.effectNote << "\n";
        }
    }
    const std::array<int, 4> expectedHunger{8, 0, 0, 0};
    for (std::size_t i = 0; i < records.size(); ++i) {
        demoRequire(records[i].state == PetState::Eating, "连续喂食应保持进食状态");
        demoRequire(records[i].after.hunger == expectedHunger[i], "连续喂食饥饿值序列应为 8,0,0,0");
    }
    demoRequire(records[2].after.mood == 72 && records[3].after.mood == 64,
                "第 3、4 次吃撑后情绪应为 72、64");
    out << "结论：连续喂食时饥饿值停在 0 下限；从第 3 次起吃撑，情绪每次 -8。\n";
    out << "最终：" << formatAttrLine(pet.attributes()) << "\n";
}

void demoHungryAndTired(std::ostream& out) {
    demoHeader(out, "演示 2/6：又饿又困（硬性优先级：睡眠 > 进食 > 玩耍 > 空闲）");
    Pet pet("团团", 85, 15, 60);
    out << "初始：" << formatAttrLine(pet.attributes()) << "（同时越过疲劳线与饥饿线）\n";
    for (int i = 0; i < 3; ++i) {
        const BehaviorRecord record = pet.performTurn(Command::Wait);
        out << "  第 " << record.turn << " 回合 等待 -> " << petStateLabel(record.state) << "："
            << record.reason << "\n";
        out << "    " << formatBeforeAfter(record) << "\n";
    }
    const std::vector<BehaviorRecord>& records = pet.history();
    demoRequire(records[0].state == PetState::Sleeping &&
                    records[0].reason.find("同时饥饿值 85") != std::string::npos,
                "同时又饿又困时应优先睡眠并说明两条警戒线");
    demoRequire(records[0].after.energy == 41, "第一次睡眠后精力应为 41");
    demoRequire(records[1].state == PetState::Sleeping &&
                    records[1].reason.find("苏醒线") != std::string::npos,
                "精力低于 50 时应继续睡眠");
    demoRequire(records[2].state == PetState::Eating, "苏醒且饥饿 >= 75 后应进食");
    out << "结论：同时又饿又困时先睡眠；精力恢复到 67（>= 50）苏醒后，下一轮才进食。\n";
}

void demoBounds(std::ostream& out) {
    demoHeader(out, "演示 3/6：属性上下限（所有变化限制在 0..100）");
    struct Row {
        std::string label;
        std::string action;
        std::string change;
        std::string result;
    };
    std::vector<Row> rows;

    {
        Pet pet("下限饥饿", 3, 70, 60);
        const BehaviorRecord record = pet.performTurn(Command::Feed);
        demoRequire(record.before.hunger == 3 && record.after.hunger == 0, "饥饿下限应钳制在 0");
        rows.push_back({"饥饿下限", "喂食", "饥饿 3 -> 0", "钳制在 0"});
    }
    {
        Pet pet("上限饥饿", 97, 15, 50);
        const BehaviorRecord record = pet.performTurn(Command::Wait);
        demoRequire(record.state == PetState::Sleeping, "精力 15 应强制睡眠");
        demoRequire(record.before.hunger == 97 && record.after.hunger == 100, "饥饿上限应钳制在 100");
        rows.push_back({"饥饿上限", "等待(强制睡眠)", "饥饿 97 -> 100", "钳制在 100"});
    }
    {
        Pet pet("下限精力");
        (void)pet.performTurn(Command::Play);
        (void)pet.performTurn(Command::Play);
        const BehaviorRecord record = pet.performTurn(Command::Play);
        demoRequire(record.state == PetState::Playing, "第 3 次玩耍应可执行");
        demoRequire(record.before.energy == 22 && record.after.energy == 0, "精力下限应钳制在 0");
        rows.push_back({"精力下限", "连续玩耍第 3 次", "精力 22 -> 0", "钳制在 0"});
    }
    {
        Pet pet("上限精力", 20, 95, 60);
        const BehaviorRecord record = pet.performTurn(Command::Rest);
        demoRequire(record.before.energy == 95 && record.after.energy == 100, "精力上限应钳制在 100");
        rows.push_back({"精力上限", "休息", "精力 95 -> 100", "钳制在 100"});
    }
    {
        Pet pet("下限情绪", 0, 60, 4);
        const BehaviorRecord record = pet.performTurn(Command::Feed);
        demoRequire(record.before.mood == 4 && record.after.mood == 0, "情绪下限应钳制在 0");
        demoRequire(record.after.hunger == 0, "吃饱后再喂饥饿值应仍为 0");
        rows.push_back({"情绪下限", "喂食(已吃饱吃撑)", "情绪 4 -> 0", "钳制在 0"});
    }
    {
        Pet pet("上限情绪", 20, 60, 96);
        const BehaviorRecord record = pet.performTurn(Command::Play);
        demoRequire(record.before.mood == 96 && record.after.mood == 100, "情绪上限应钳制在 100");
        rows.push_back({"情绪上限", "玩耍", "情绪 96 -> 100", "钳制在 100"});
    }

    for (const Row& row : rows) {
        out << "  " << row.label << " | " << row.action << " | " << row.change << " | "
            << row.result << "\n";
    }
    out << "结论：6 个边界场景都只在 0 或 100 处停住，不会越界（初始值特意设在边界附近）。\n";
}

Pet replayScript(const std::vector<Command>& commands) {
    Pet pet("回放");
    for (Command command : commands) {
        (void)pet.performTurn(command);
    }
    return pet;
}

void demoDeterminism(std::ostream& out) {
    demoHeader(out, "演示 4/6：相同初始状态 + 相同操作顺序 => 完全一致");
    const std::vector<Command> commands{
        Command::Feed, Command::Feed, Command::Play, Command::Play, Command::Play,
        Command::Wait, Command::Wait, Command::Feed, Command::Rest, Command::Wait,
    };
    const Pet first = replayScript(commands);
    const Pet second = replayScript(commands);
    demoRequire(first.history() == second.history(), "两次重放的历史记录应完全一致");
    const std::string firstJson = serializeSaveDocument(first);
    const std::string secondJson = serializeSaveDocument(second);
    demoRequire(firstJson == secondJson, "两次重放的完整序列化结果应逐字符一致");

    std::vector<std::string> labels;
    for (Command command : commands) {
        labels.push_back(commandLabel(command));
    }
    out << "操作序列：" << joinStrings(labels, " -> ") << "\n";
    out << "两份结果：第 " << first.turnsCompleted() << " 回合，最终 "
        << formatAttrLine(first.attributes()) << "，状态 " << petStateLabel(first.state())
        << "，玩耍偏好 " << first.playPreference() << "/" << kMaxPlayPreference << "\n";
    out << "序列化后的完整状态（含历史）逐字符一致：true\n";
    out << "结论：全程无随机数，评分、平局规则与取整方式固定，重放结果完全相同。\n";
}

void demoPersistence(std::ostream& out) {
    demoHeader(out, "演示 5/6：存档、读档与继续游戏");
    TempDirectory tempDir;
    const SaveRepository repo(tempDir.path() / "pet_save.json");

    Pet pet("团子");
    for (Command command : {Command::Feed, Command::Play, Command::Play, Command::Rest, Command::Wait}) {
        (void)pet.performTurn(command);
    }
    const std::string before = serializeSaveDocument(pet);
    repo.save(pet);
    const std::optional<Pet> restoredOpt = repo.load();
    demoRequire(restoredOpt.has_value(), "读档结果不应为空");
    Pet restored = *restoredOpt;
    demoRequire(serializeSaveDocument(restored) == before, "读档快照应与退出前逐字段一致");
    demoRequire(restored.history() == pet.history(), "读档后的历史记录应与退出前一致");

    out << "退出前：第 " << pet.turnsCompleted() << " 回合，" << formatAttrLine(pet.attributes())
        << "，状态 " << petStateLabel(pet.state()) << "，历史 " << pet.history().size() << " 条\n";
    out << "存档文件：" << repo.path().filename().string() << "，"
        << std::filesystem::file_size(repo.path()) << " 字节\n";
    out << "读档后：第 " << restored.turnsCompleted() << " 回合，"
        << formatAttrLine(restored.attributes()) << "，状态 " << petStateLabel(restored.state())
        << "，历史 " << restored.history().size() << " 条\n";
    out << "  -> 读档快照与退出前逐字段一致。\n";

    for (Command command : {Command::Play, Command::Wait, Command::Feed, Command::Wait}) {
        const BehaviorRecord originalRecord = pet.performTurn(command);
        const BehaviorRecord restoredRecord = restored.performTurn(command);
        demoRequire(originalRecord == restoredRecord, "读档后继续同一指令应得到相同记录");
    }
    demoRequire(serializeSaveDocument(pet) == serializeSaveDocument(restored),
                "读档后继续 4 回合应与原实例完全一致");
    out << "读档后继续 4 回合（玩耍 -> 等待 -> 喂食 -> 等待）：双方均到第 "
        << restored.turnsCompleted() << " 回合\n";
    out << "继续后的最终属性：" << formatAttrLine(restored.attributes()) << "；状态 "
        << petStateLabel(restored.state()) << "\n";
    out << "结论：JSON 存档完整保存属性、状态、偏好与历史；读档后可无缝继续，结果与原实例一致。\n";
}

void demoPreference(std::ostream& out) {
    demoHeader(out, "演示 6/6：可选拓展——历史偏好改变自主行为（“等待”评分）");
    Pet fresh("新手宠物", 40, 55, 60, PetState::Idle, kInitialReason, 0);
    Pet fond("爱玩宠物", 40, 55, 60, PetState::Idle, kInitialReason, 20);
    const BehaviorRecord freshRecord = fresh.performTurn(Command::Wait);
    const BehaviorRecord fondRecord = fond.performTurn(Command::Wait);

    out << "相同属性（饥饿 40、精力 55、情绪 60），只改变历史形成的玩耍偏好：\n";
    auto formatScores = [](const std::map<PetState, int>& scores) {
        std::vector<std::string> parts;
        for (PetState state : kBehaviorPriority) {
            parts.push_back(petStateLabel(state) + " " + std::to_string(scores.at(state)));
        }
        return joinStrings(parts, "、");
    };
    out << "  偏好  0/20（新宠物）   -> 等待结果：" << petStateLabel(freshRecord.state)
        << "；评分：" << formatScores(*freshRecord.scores) << "\n";
    out << "  偏好 20/20（玩耍 10 次）-> 等待结果：" << petStateLabel(fondRecord.state)
        << "；评分：" << formatScores(*fondRecord.scores) << "\n";
    demoRequire(freshRecord.state == PetState::Idle, "偏好 0 的宠物等待应选择空闲");
    demoRequire(fondRecord.state == PetState::Playing, "偏好 20 的宠物等待应选择玩耍");
    demoRequire(fondRecord.scores->at(PetState::Playing) == 40 &&
                    fondRecord.scores->at(PetState::Idle) == 40,
                "偏好 20 时玩耍与空闲应同为 40 分");
    out << "结论：新宠物“玩耍 20 < 空闲 40”选择空闲；爱玩宠物“玩耍 40 = 空闲 40”，\n";
    out << "      按优先级“玩耍 > 空闲”打破平局而选择玩耍——历史偏好确实改变了行为。\n";
}

void runAcceptanceDemo(std::ostream& out) {
    out << "虚拟宠物系统（C++17）- 验收演示（使用临时目录，不会改动正式存档）\n";
    demoContinuousFeeding(out);
    demoHungryAndTired(out);
    demoBounds(out);
    demoDeterminism(out);
    demoPersistence(out);
    demoPreference(out);
    demoHeader(out, "验收演示全部通过");
    out << "覆盖内容：连续喂食、又饿又困的优先级、属性上下限、确定性、读档恢复、历史偏好评分。\n";
}
