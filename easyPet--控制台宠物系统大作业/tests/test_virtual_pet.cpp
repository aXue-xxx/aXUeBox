// test_virtual_pet.cpp
// 虚拟宠物系统（C++17）自动化测试：单元测试 + 存档测试 + 交互循环测试
//
// 在仓库根目录（D://repos//easyPet）下编译与运行（GCC / MinGW）：
//   g++ -std=c++17 -O2 -Wall -Wextra -pedantic -IeasyPet tests/test_virtual_pet.cpp ^
//       easyPet/PetCommon.cpp easyPet/Pet.cpp easyPet/Json.cpp easyPet/PetSave.cpp ^
//       easyPet/PetConsole.cpp easyPet/PetCli.cpp easyPet/PetDemo.cpp -o test_virtual_pet.exe
//   .\test_virtual_pet.exe

#include "Json.h"
#include "Pet.h"
#include "PetCli.h"
#include "PetCommon.h"
#include "PetConsole.h"
#include "PetDemo.h"
#include "PetSave.h"

#include <fstream>
#include <functional>
#include <set>

// ---------------------------------------------------------------------------
// 测试小工具
// ---------------------------------------------------------------------------

int gChecks = 0;
int gFailures = 0;

void reportFailure(const char* file, int line, const std::string& message) {
    ++gFailures;
    std::cerr << "  [FAIL] " << file << ":" << line << " -> " << message << "\n";
}

std::ostream& operator<<(std::ostream& out, PetState state) {
    return out << petStateName(state);
}

std::ostream& operator<<(std::ostream& out, Command command) {
    return out << commandName(command);
}

std::ostream& operator<<(std::ostream& out, const Attributes& attrs) {
    return out << "Attributes(" << attrs.hunger << "," << attrs.energy << "," << attrs.mood << ")";
}

#define CHECK(condition)                                                                      \
    do {                                                                                      \
        ++gChecks;                                                                            \
        if (!(condition)) {                                                                   \
            reportFailure(__FILE__, __LINE__, std::string("CHECK 失败: ") + #condition);      \
        }                                                                                     \
    } while (false)

#define CHECK_EQ(actual, expected)                                                            \
    do {                                                                                      \
        ++gChecks;                                                                            \
        const auto& actualValue_ = (actual);                                                  \
        const auto& expectedValue_ = (expected);                                              \
        if (!(actualValue_ == expectedValue_)) {                                              \
            std::ostringstream message_;                                                      \
            message_ << "CHECK_EQ 失败: " #actual " == " #expected                            \
                     << "，实际 = " << actualValue_ << "，期望 = " << expectedValue_;         \
            reportFailure(__FILE__, __LINE__, message_.str());                                \
        }                                                                                     \
    } while (false)

#define CHECK_THROWS_AS(expression, ExceptionType)                                            \
    do {                                                                                      \
        ++gChecks;                                                                            \
        bool threwExpected_ = false;                                                          \
        try {                                                                                 \
            (void)(expression);                                                               \
        } catch (const ExceptionType&) {                                                      \
            threwExpected_ = true;                                                            \
        } catch (const std::exception& exc_) {                                                \
            reportFailure(__FILE__, __LINE__,                                                 \
                          std::string("期望抛出 " #ExceptionType "，实际抛出：") + exc_.what()); \
            threwExpected_ = true;                                                            \
        }                                                                                     \
        if (!threwExpected_) {                                                                \
            reportFailure(__FILE__, __LINE__,                                                 \
                          std::string("期望抛出 " #ExceptionType "，但没有抛出：") + #expression); \
        }                                                                                     \
    } while (false)

void runTest(const std::string& name, const std::function<void()>& body) {
    const int failuresBefore = gFailures;
    const int checksBefore = gChecks;
    try {
        body();
    } catch (const std::exception& exc) {
        reportFailure(__FILE__, __LINE__, std::string("未捕获异常：") + exc.what());
    } catch (...) {
        reportFailure(__FILE__, __LINE__, "未捕获的未知异常");
    }
    std::cout << (gFailures == failuresBefore ? "[PASS] " : "[FAIL] ") << name << " ("
              << (gChecks - checksBefore) << " checks)\n";
}

Attributes attrs(int hunger, int energy, int mood) {
    return Attributes{hunger, energy, mood};
}

Pet makePet(const std::string& name = "测试", int hunger = 40, int energy = 70, int mood = 70,
            PetState state = PetState::Idle, int playPreference = 0) {
    return Pet(name, hunger, energy, mood, state, kInitialReason, playPreference);
}

bool contains(const std::string& text, const std::string& needle) {
    return text.find(needle) != std::string::npos;
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::in | std::ios::binary);
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

void writeFile(const std::filesystem::path& path, const std::string& text) {
    std::ofstream out(path, std::ios::out | std::ios::binary | std::ios::trunc);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
}

// ---------------------------------------------------------------------------
// 宠物与封装
// ---------------------------------------------------------------------------

void testCreateDefaultsAndNameNormalization() {
    Pet pet("  小   白  ");
    CHECK_EQ(pet.name(), std::string("小 白"));
    CHECK_EQ(pet.hunger(), 40);
    CHECK_EQ(pet.energy(), 70);
    CHECK_EQ(pet.mood(), 70);
    CHECK_EQ(pet.playPreference(), 0);
    CHECK_EQ(pet.turnsCompleted(), 0);
    CHECK_EQ(pet.state(), PetState::Idle);
    CHECK(pet.history().empty());
    CHECK_EQ(pet.lastReason(), kInitialReason);
    CHECK(pet.attributes() == attrs(40, 70, 70));

    // 名字长度按 Unicode 码点计算，而不是按 UTF-8 字节数
    Pet twelveChinese("一二三四五六七八九十一二");
    CHECK_EQ(utf8CodePointCount(twelveChinese.name()), static_cast<std::size_t>(12));
    Pet twelveEmoji("😀😀😀😀😀😀😀😀😀😀😀😀");
    CHECK_EQ(utf8CodePointCount(twelveEmoji.name()), static_cast<std::size_t>(12));
    CHECK(twelveEmoji.name().size() > 12);  // 每个 emoji 占 4 字节，但只有 12 个字符
}

void testInvalidConstructorInputs() {
    CHECK_THROWS_AS(Pet(""), PetError);
    CHECK_THROWS_AS(Pet("   "), PetError);
    CHECK_THROWS_AS(Pet("一二三四五六七八九十一二三"), PetError);  // 13 个字符
    CHECK_THROWS_AS(Pet(std::string("\xFF")), PetError);             // 非法 UTF-8
    CHECK_THROWS_AS(Pet("合法", -1), PetError);
    CHECK_THROWS_AS(Pet("合法", 101), PetError);
    CHECK_THROWS_AS(Pet("合法", 40, 101), PetError);
    CHECK_THROWS_AS(Pet("合法", 40, 70, -1), PetError);
    CHECK_THROWS_AS(Pet("合法", 40, 70, 70, PetState::Idle, kInitialReason, 21), PetError);
    CHECK_THROWS_AS(Pet("合法", 40, 70, 70, PetState::Idle, kInitialReason, 0, -1), PetError);
    CHECK_THROWS_AS(Pet("合法", 40, 70, 70, PetState::Idle, kInitialReason, 0, 1), PetError);

    std::vector<BehaviorRecord> badHistory(1);
    badHistory[0].turn = 2;
    CHECK_THROWS_AS(
        Pet("合法", 40, 70, 70, PetState::Idle, kInitialReason, 0, 1, badHistory), PetError);
}

void testSingleAndContinuousFeeding() {
    Pet pet("团子");
    std::vector<BehaviorRecord> records;
    for (int i = 0; i < 4; ++i) {
        records.push_back(pet.performTurn(Command::Feed));
    }

    CHECK_EQ(records[0].turn, 1);
    CHECK_EQ(records[0].command, Command::Feed);
    CHECK_EQ(records[0].state, PetState::Eating);
    CHECK(records[0].before == attrs(40, 70, 70));
    CHECK(records[0].after == attrs(8, 68, 75));
    CHECK(!records[0].scores.has_value());
    CHECK(contains(records[0].reason, "进入进食"));

    const int expectedHunger[4] = {8, 0, 0, 0};
    const int expectedEnergy[4] = {68, 66, 65, 64};
    const int expectedMood[4] = {75, 80, 72, 64};
    for (int i = 0; i < 4; ++i) {
        CHECK_EQ(records[i].after.hunger, expectedHunger[i]);
        CHECK_EQ(records[i].after.energy, expectedEnergy[i]);
        CHECK_EQ(records[i].after.mood, expectedMood[i]);
        CHECK_EQ(records[i].state, PetState::Eating);
    }
    CHECK(!contains(records[1].effectNote, "吃撑"));
    CHECK(contains(records[2].effectNote, "吃撑"));
    CHECK(contains(records[3].effectNote, "吃撑"));
    CHECK(contains(records[2].effectNote, "下限 0"));

    CHECK(pet.history() == records);
    CHECK_EQ(pet.history().size(), static_cast<std::size_t>(4));
    CHECK_EQ(pet.turnsCompleted(), 4);
    CHECK(pet.attributes() == attrs(0, 64, 64));
    CHECK_EQ(pet.state(), PetState::Eating);
    CHECK_EQ(pet.lastReason(), records.back().reason);
}

void testDirectCommandsMapToBehaviorsOnFreshPet() {
    Pet feedPet("A");
    const BehaviorRecord feedRecord = feedPet.performTurn(Command::Feed);
    CHECK_EQ(feedRecord.state, PetState::Eating);
    CHECK(feedRecord.after == attrs(8, 68, 75));

    Pet playPet("B");
    const BehaviorRecord playRecord = playPet.performTurn(Command::Play);
    CHECK_EQ(playRecord.state, PetState::Playing);
    CHECK(playRecord.after == attrs(50, 46, 79));
    CHECK_EQ(playPet.playPreference(), 2);

    Pet restPet("C");
    const BehaviorRecord restRecord = restPet.performTurn(Command::Rest);
    CHECK_EQ(restRecord.state, PetState::Sleeping);
    CHECK(restRecord.after == attrs(45, 96, 72));

    Pet waitPet("D");
    const BehaviorRecord waitRecord = waitPet.performTurn(Command::Wait);
    CHECK_EQ(waitRecord.state, PetState::Idle);
    CHECK(waitRecord.after == attrs(45, 67, 68));
    CHECK(waitRecord.scores.has_value());
    CHECK_EQ(waitRecord.scores->at(PetState::Sleeping), 20);
    CHECK_EQ(waitRecord.scores->at(PetState::Eating), 20);
    CHECK_EQ(waitRecord.scores->at(PetState::Playing), 20);
    CHECK_EQ(waitRecord.scores->at(PetState::Idle), 40);
}

void testOnlyTurnCommandsAdvanceTurns() {
    Pet pet("团子");
    for (Command command : {Command::Status, Command::History, Command::Save, Command::Help,
                            Command::Quit}) {
        CHECK_THROWS_AS(pet.performTurn(command), std::invalid_argument);
    }
    CHECK_EQ(pet.turnsCompleted(), 0);
    CHECK(pet.history().empty());
}

void testParseCommandAliases() {
    CHECK(parseCommand("1") == Command::Feed);
    CHECK(parseCommand("feed") == Command::Feed);
    CHECK(parseCommand("  FEED  ") == Command::Feed);
    CHECK(parseCommand("喂食") == Command::Feed);
    CHECK(parseCommand("2") == Command::Play);
    CHECK(parseCommand("PLAY") == Command::Play);
    CHECK(parseCommand("3") == Command::Rest);
    CHECK(parseCommand("4") == Command::Wait);
    CHECK(parseCommand("5") == Command::Status);
    CHECK(parseCommand("6") == Command::History);
    CHECK(parseCommand("7") == Command::Save);
    CHECK(parseCommand("8") == Command::Help);
    CHECK(parseCommand("?") == Command::Help);
    CHECK(parseCommand("0") == Command::Quit);
    CHECK(parseCommand("QUIT") == Command::Quit);
    CHECK(parseCommand("退出") == Command::Quit);

    CHECK(!parseCommand("").has_value());
    CHECK(!parseCommand("   ").has_value());
    CHECK(!parseCommand("fly").has_value());
    CHECK(!parseCommand("9").has_value());
    CHECK(!parseCommand("喂食吧").has_value());
}

// ---------------------------------------------------------------------------
// 状态机与行为评分
// ---------------------------------------------------------------------------

void testHungryAndTiredPrefersSleepThenEats() {
    Pet pet("团团", 85, 15, 60);

    const BehaviorRecord first = pet.performTurn(Command::Wait);
    CHECK_EQ(first.state, PetState::Sleeping);
    CHECK(!first.scores.has_value());  // 硬性规则生效，不走评分
    CHECK(contains(first.reason, "疲劳警戒线"));
    CHECK(contains(first.reason, "同时饥饿值 85 >= 75"));
    CHECK(first.after == attrs(90, 41, 62));

    const BehaviorRecord second = pet.performTurn(Command::Wait);
    CHECK_EQ(second.state, PetState::Sleeping);
    CHECK(contains(second.reason, "苏醒线"));
    CHECK(contains(second.reason, "仍按"));
    CHECK(second.after == attrs(95, 67, 64));

    const BehaviorRecord third = pet.performTurn(Command::Wait);
    CHECK_EQ(third.state, PetState::Eating);
    CHECK(contains(third.reason, "饥饿警戒线"));
    CHECK(third.after == attrs(63, 65, 69));
}

void testUrgentNeedsOverrideDirectCommands() {
    Pet hungry("饿", 75, 50, 60);
    const BehaviorRecord playRecord = hungry.performTurn(Command::Play);
    CHECK_EQ(playRecord.state, PetState::Eating);
    CHECK(playRecord.before == attrs(75, 50, 60));
    CHECK(playRecord.after == attrs(43, 48, 65));
    CHECK(contains(playRecord.reason, "先进食"));
    CHECK(!playRecord.scores.has_value());

    Pet hungryRest("饿2", 80, 30, 60);
    CHECK_EQ(hungryRest.performTurn(Command::Rest).state, PetState::Eating);

    // 同时触发两条硬性规则：精力 <= 20 的睡眠优先于饥饿 >= 75
    Pet both("又饿又困", 90, 20, 60);
    const BehaviorRecord bothRecord = both.performTurn(Command::Feed);
    CHECK_EQ(bothRecord.state, PetState::Sleeping);
    CHECK(contains(bothRecord.reason, "同时饥饿值 90 >= 75"));
    CHECK(bothRecord.after == attrs(95, 46, 62));

    for (Command command : {Command::Feed, Command::Play, Command::Rest}) {
        Pet tired("困", 40, 20, 60);
        const BehaviorRecord record = tired.performTurn(command);
        CHECK_EQ(record.state, PetState::Sleeping);
        CHECK(contains(record.reason, "疲劳警戒线"));
        CHECK(record.after == attrs(45, 46, 62));
    }
}

void testSleepContinuationAndWakeLine() {
    Pet pet("睡", 40, 22, 60);

    const BehaviorRecord first = pet.performTurn(Command::Rest);
    CHECK_EQ(first.state, PetState::Sleeping);
    CHECK(first.after == attrs(45, 48, 62));  // 低于苏醒线 50

    const BehaviorRecord second = pet.performTurn(Command::Play);
    CHECK_EQ(second.state, PetState::Sleeping);
    CHECK(contains(second.reason, "继续睡眠恢复体力"));
    CHECK(second.after == attrs(50, 74, 64));  // 玩耍未执行
    CHECK_EQ(pet.playPreference(), 0);

    const BehaviorRecord third = pet.performTurn(Command::Play);
    CHECK_EQ(third.state, PetState::Playing);
    CHECK(third.after == attrs(60, 50, 73));
    CHECK_EQ(pet.playPreference(), 2);

    // 精力恰好 50：已苏醒，可以执行指令
    Pet awake("醒", 40, 50, 60, PetState::Sleeping, kInitialReason);
    CHECK_EQ(awake.performTurn(Command::Play).state, PetState::Playing);
}

void testContinuationNoteWhenAlsoHungry() {
    Pet pet("饿睡", 85, 22, 60, PetState::Sleeping, kInitialReason);
    const BehaviorRecord first = pet.performTurn(Command::Feed);
    CHECK_EQ(first.state, PetState::Sleeping);
    CHECK(contains(first.reason, "继续睡眠恢复体力"));
    CHECK(contains(first.reason, "仍按"));
    CHECK(first.after == attrs(90, 48, 62));  // 喂食未执行

    const BehaviorRecord second = pet.performTurn(Command::Wait);
    CHECK_EQ(second.state, PetState::Sleeping);  // 精力 48 仍低于苏醒线 50
    CHECK(second.after == attrs(95, 74, 64));

    const BehaviorRecord third = pet.performTurn(Command::Play);
    CHECK_EQ(third.state, PetState::Eating);  // 醒了，但饥饿 95 >= 75 覆盖玩耍
}

void testWaitScoringAndTieBreaking() {
    // 饥饿 65：进食 40 = 空闲 40，按优先级“进食 > 空闲”选进食
    Pet hungryTie("平局饿", 65, 40, 60);
    const BehaviorRecord hungryRecord = hungryTie.performTurn(Command::Wait);
    CHECK(hungryRecord.scores.has_value());
    CHECK_EQ(hungryRecord.scores->at(PetState::Sleeping), 30);
    CHECK_EQ(hungryRecord.scores->at(PetState::Eating), 40);
    CHECK_EQ(hungryRecord.scores->at(PetState::Playing), 20);
    CHECK_EQ(hungryRecord.scores->at(PetState::Idle), 40);
    CHECK_EQ(hungryRecord.state, PetState::Eating);

    // 精力 35：睡眠 40 = 空闲 40，按优先级“睡眠 > 空闲”选睡眠
    Pet sleepyTie("平局困", 50, 35, 60);
    const BehaviorRecord sleepyRecord = sleepyTie.performTurn(Command::Wait);
    CHECK_EQ(sleepyRecord.scores->at(PetState::Sleeping), 40);
    CHECK_EQ(sleepyRecord.scores->at(PetState::Idle), 40);
    CHECK_EQ(sleepyRecord.state, PetState::Sleeping);

    // 情绪 30：玩耍 50 > 空闲 40，即使没有玩耍偏好也自主选择玩耍
    Pet sadPet = makePet("不开心", 40, 55, 30, PetState::Idle, 0);
    const BehaviorRecord sadRecord = sadPet.performTurn(Command::Wait);
    CHECK_EQ(sadRecord.scores->at(PetState::Playing), 50);
    CHECK_EQ(sadRecord.state, PetState::Playing);
    CHECK(sadRecord.after == attrs(50, 31, 39));
    CHECK_EQ(sadPet.playPreference(), 2);

    // 临界值：饥饿 60 时进食仅 30 分，仍小于空闲 40；精力 45 时睡眠只有 20 分
    Pet critical = makePet("临界", 60, 45, 60, PetState::Idle, 0);
    const BehaviorRecord criticalRecord = critical.performTurn(Command::Wait);
    CHECK_EQ(criticalRecord.scores->at(PetState::Sleeping), 20);
    CHECK_EQ(criticalRecord.scores->at(PetState::Eating), 30);
    CHECK_EQ(criticalRecord.scores->at(PetState::Playing), 20);
    CHECK_EQ(criticalRecord.scores->at(PetState::Idle), 40);
    CHECK_EQ(criticalRecord.state, PetState::Idle);
}

void testPlayPreferenceChangesAutonomousBehavior() {
    Pet fresh("新手", 40, 55, 60, PetState::Idle, kInitialReason, 0);
    Pet almost("常玩", 40, 55, 60, PetState::Idle, kInitialReason, 18);
    Pet fond("爱玩", 40, 55, 60, PetState::Idle, kInitialReason, 20);

    const BehaviorRecord freshRecord = fresh.performTurn(Command::Wait);
    const BehaviorRecord almostRecord = almost.performTurn(Command::Wait);
    const BehaviorRecord fondRecord = fond.performTurn(Command::Wait);

    CHECK_EQ(freshRecord.state, PetState::Idle);
    CHECK_EQ(freshRecord.scores->at(PetState::Playing), 20);

    CHECK_EQ(almostRecord.state, PetState::Idle);
    CHECK_EQ(almostRecord.scores->at(PetState::Playing), 38);

    CHECK_EQ(fondRecord.state, PetState::Playing);
    CHECK_EQ(fondRecord.scores->at(PetState::Playing), 40);
    CHECK_EQ(fondRecord.scores->at(PetState::Idle), 40);
    CHECK(contains(fondRecord.reason, "平局"));
}

void testEachPlayAddsTwoPreferenceAndCapsAtTwenty() {
    Pet pet("玩咖", 0, 100, 0);

    auto chooseCommand = [](const Pet& p) {
        if (p.energy() <= kFatigueLimit ||
            (p.state() == PetState::Sleeping && p.energy() < kWakeEnergy)) {
            return Command::Rest;
        }
        if (p.hunger() >= kHungerLimit) {
            return Command::Feed;
        }
        return Command::Play;
    };

    for (int step = 0; step < 200 && pet.playPreference() < kMaxPlayPreference; ++step) {
        (void)pet.performTurn(chooseCommand(pet));
    }
    CHECK_EQ(pet.playPreference(), 20);
    int playCount = 0;
    for (const BehaviorRecord& record : pet.history()) {
        if (record.state == PetState::Playing) {
            ++playCount;
        }
    }
    CHECK_EQ(playCount, 10);

    bool extraPlayed = false;
    for (int step = 0; step < 80 && !extraPlayed; ++step) {
        const BehaviorRecord record = pet.performTurn(chooseCommand(pet));
        if (record.state == PetState::Playing) {
            extraPlayed = true;
            CHECK_EQ(pet.playPreference(), 20);  // 达到上限后不再增长
        }
    }
    CHECK(extraPlayed);
}

void testSeededReplayIsDeterministic() {
    const std::vector<Command> commands{
        Command::Feed, Command::Feed, Command::Play, Command::Play, Command::Play,
        Command::Wait, Command::Wait, Command::Feed, Command::Rest, Command::Wait,
    };
    const Pet first = replayScript(commands);
    const Pet second = replayScript(commands);

    CHECK(first.history() == second.history());
    CHECK_EQ(serializeSaveDocument(first), serializeSaveDocument(second));
    CHECK_EQ(first.turnsCompleted(), 10);
    CHECK(first.attributes() == attrs(13, 88, 98));
    CHECK_EQ(first.playPreference(), 4);
    CHECK_EQ(first.state(), PetState::Idle);
}

// ---------------------------------------------------------------------------
// 属性边界
// ---------------------------------------------------------------------------

void testSixBoundaryScenarios() {
    {
        Pet pet("饥饿下限", 3, 70, 60);
        const BehaviorRecord record = pet.performTurn(Command::Feed);
        CHECK_EQ(record.before.hunger, 3);
        CHECK_EQ(record.after.hunger, 0);
    }
    {
        Pet pet("饥饿上限", 97, 15, 50);
        const BehaviorRecord record = pet.performTurn(Command::Wait);
        CHECK_EQ(record.state, PetState::Sleeping);
        CHECK_EQ(record.before.hunger, 97);
        CHECK_EQ(record.after.hunger, 100);
    }
    {
        Pet pet("精力下限");
        CHECK_EQ(pet.performTurn(Command::Play).state, PetState::Playing);
        (void)pet.performTurn(Command::Play);
        const BehaviorRecord record = pet.performTurn(Command::Play);
        CHECK_EQ(record.state, PetState::Playing);
        CHECK_EQ(record.before.energy, 22);
        CHECK_EQ(record.after.energy, 0);
        CHECK_EQ(pet.energy(), 0);
        // 精力归零后的下一回合被强制睡眠
        const BehaviorRecord next = pet.performTurn(Command::Play);
        CHECK_EQ(next.state, PetState::Sleeping);
        CHECK_EQ(next.after.energy, 26);
    }
    {
        Pet pet("精力上限", 20, 95, 60);
        const BehaviorRecord record = pet.performTurn(Command::Rest);
        CHECK_EQ(record.before.energy, 95);
        CHECK_EQ(record.after.energy, 100);
    }
    {
        Pet pet("情绪下限", 0, 60, 4);
        const BehaviorRecord record = pet.performTurn(Command::Feed);
        CHECK_EQ(record.before.mood, 4);
        CHECK_EQ(record.after.mood, 0);
        CHECK_EQ(record.before.hunger, 0);
        CHECK_EQ(record.after.hunger, 0);
    }
    {
        Pet pet("情绪上限", 20, 60, 96);
        const BehaviorRecord record = pet.performTurn(Command::Play);
        CHECK_EQ(record.before.mood, 96);
        CHECK_EQ(record.after.mood, 100);
    }
}

void testLongDeterministicRunNeverLeavesBounds() {
    Pet pet("耐玩");
    const std::array<Command, 10> cycle{
        Command::Feed, Command::Play, Command::Rest, Command::Wait, Command::Feed,
        Command::Play, Command::Play, Command::Wait, Command::Rest, Command::Rest,
    };
    std::set<int> observedValues;

    for (int index = 0; index < 300; ++index) {
        const BehaviorRecord record = pet.performTurn(cycle[static_cast<std::size_t>(index) % cycle.size()]);
        for (const Attributes& a : {record.before, record.after}) {
            CHECK(a.hunger >= 0 && a.hunger <= 100);
            CHECK(a.energy >= 0 && a.energy <= 100);
            CHECK(a.mood >= 0 && a.mood <= 100);
            observedValues.insert(a.hunger);
            observedValues.insert(a.energy);
            observedValues.insert(a.mood);
        }
        CHECK(record.preferenceAfter >= 0 && record.preferenceAfter <= kMaxPlayPreference);
        CHECK(!record.reason.empty());
        CHECK_EQ(record.turn, index + 1);
    }

    CHECK_EQ(pet.turnsCompleted(), 300);
    CHECK_EQ(pet.history().size(), static_cast<std::size_t>(300));
    CHECK(pet.hunger() >= 0 && pet.hunger() <= 100);
    CHECK(pet.energy() >= 0 && pet.energy() <= 100);
    CHECK(pet.mood() >= 0 && pet.mood() <= 100);
    CHECK(observedValues.count(0) == 1);
    CHECK(observedValues.count(100) == 1);
}

// ---------------------------------------------------------------------------
// JSON 与存档
// ---------------------------------------------------------------------------

void testJsonParserAndEscaping() {
    const JsonValue root = JsonParser(
        R"({"s":"\u56e2\u5b50 \ud83d\ude00","n":-12,"b":true,"f":false,"z":null,"a":[1,2,3],"o":{"k":"v"}})")
                               .parse();
    CHECK(root.isObject());
    const JsonValue* s = root.find("s");
    CHECK(s != nullptr && s->isString());
    CHECK_EQ(s->asString(), std::string("团子 😀"));
    CHECK_EQ(utf8CodePointCount(s->asString()), static_cast<std::size_t>(4));
    CHECK_EQ(root.find("n")->asInt(), -12LL);
    CHECK(root.find("b")->asBool());
    CHECK(!root.find("f")->asBool());
    CHECK(root.find("z")->isNull());
    CHECK_EQ(root.find("a")->asArray().size(), static_cast<std::size_t>(3));
    CHECK_EQ(root.find("a")->asArray()[2].asInt(), 3LL);
    CHECK_EQ(root.find("o")->find("k")->asString(), std::string("v"));
    CHECK(root.find("missing") == nullptr);

    CHECK_EQ(jsonEscape("A\"B\\C\n\t"), std::string("\"A\\\"B\\\\C\\n\\t\""));

    CHECK_THROWS_AS(JsonParser(R"({"a":1,"a":2})").parse(), JsonError);  // 重复键
    CHECK_THROWS_AS(JsonParser(R"({"a":1,})").parse(), JsonError);      // 尾随逗号
    CHECK_THROWS_AS(JsonParser(R"([1,2,]").parse(), JsonError);
    CHECK_THROWS_AS(JsonParser("01").parse(), JsonError);               // 前导零
    CHECK_THROWS_AS(JsonParser("1.5").parse(), JsonError);              // 只支持整数
    CHECK_THROWS_AS(JsonParser("1e3").parse(), JsonError);
    CHECK_THROWS_AS(JsonParser(R"("\ud800")").parse(), JsonError);      // 孤立高代理项
    CHECK_THROWS_AS(JsonParser(R"("\udc00")").parse(), JsonError);      // 孤立低代理项
    CHECK_THROWS_AS(JsonParser("\"a\nb\"").parse(), JsonError);         // 未转义控制字符
    CHECK_THROWS_AS(JsonParser("\"\xFF\"").parse(), JsonError);         // 非法 UTF-8
    CHECK_THROWS_AS(JsonParser("truex").parse(), JsonError);            // 末尾多余内容
    CHECK_THROWS_AS(JsonParser("").parse(), JsonError);
    CHECK_THROWS_AS(JsonParser("{\"a\":}").parse(), JsonError);
    CHECK_THROWS_AS(JsonParser("999999999999999999999999999").parse(), JsonError);  // 溢出

    // 负号与 long long 最小值边界
    CHECK_EQ(JsonParser("-9223372036854775808").parse().asInt(),
             std::numeric_limits<long long>::min());
}

void testRoundTripAndContinueAfterLoad() {
    TempDirectory tempDir("virtual_pet_cpp_test_");
    const SaveRepository repo(tempDir.path() / "pet_save.json");

    Pet pet("团子");
    for (Command command : {Command::Feed, Command::Play, Command::Play, Command::Rest,
                            Command::Wait, Command::Wait}) {
        (void)pet.performTurn(command);
    }
    repo.save(pet);
    CHECK(repo.exists());

    const std::optional<Pet> loadedOpt = repo.load();
    CHECK(loadedOpt.has_value());
    if (!loadedOpt.has_value()) {
        return;
    }
    Pet loaded = *loadedOpt;
    CHECK_EQ(serializeSaveDocument(loaded), serializeSaveDocument(pet));
    CHECK(loaded.history() == pet.history());
    CHECK(loaded.history().back().scores.has_value());  // 最后一条是带评分的等待记录

    for (Command command : {Command::Play, Command::Wait, Command::Feed, Command::Wait,
                            Command::Rest}) {
        const BehaviorRecord originalRecord = pet.performTurn(command);
        const BehaviorRecord loadedRecord = loaded.performTurn(command);
        CHECK(originalRecord == loadedRecord);
    }
    CHECK_EQ(serializeSaveDocument(loaded), serializeSaveDocument(pet));
    CHECK(loaded.history() == pet.history());
}

void testMissingSaveAndNestedDirectorySave() {
    TempDirectory tempDir("virtual_pet_cpp_test_");
    const SaveRepository missingRepo(tempDir.path() / "missing.json");
    CHECK(!missingRepo.exists());
    CHECK(!missingRepo.load().has_value());
    CHECK(!missingRepo.backupCorrupt().has_value());

    const std::filesystem::path nested = tempDir.path() / "nested" / "deeper" / "pet.json";
    const SaveRepository nestedRepo(nested);
    Pet pet("团子");
    (void)pet.performTurn(Command::Feed);
    nestedRepo.save(pet);
    CHECK(nestedRepo.exists());
    CHECK(std::filesystem::is_regular_file(nested));

    const std::optional<Pet> loaded = nestedRepo.load();
    CHECK(loaded.has_value());
    if (loaded.has_value()) {
        CHECK_EQ(loaded->name(), std::string("团子"));
        CHECK_EQ(loaded->turnsCompleted(), 1);
        CHECK_EQ(serializeSaveDocument(*loaded), serializeSaveDocument(pet));
    }

    // 再次保存会覆盖旧存档
    (void)pet.performTurn(Command::Play);
    nestedRepo.save(pet);
    const std::optional<Pet> reloaded = nestedRepo.load();
    CHECK(reloaded.has_value());
    if (reloaded.has_value()) {
        CHECK_EQ(reloaded->turnsCompleted(), 2);
    }
}

void testCorruptAndInvalidSavesRaiseSaveError() {
    TempDirectory tempDir("virtual_pet_cpp_test_");
    const std::filesystem::path path = tempDir.path() / "save.json";
    const SaveRepository repo(path);

    auto errorOf = [&repo]() -> std::string {
        try {
            (void)repo.load();
        } catch (const SaveError& exc) {
            return exc.what();
        } catch (const std::exception& exc) {
            return std::string("<wrong exception> ") + exc.what();
        }
        return "<no exception>";
    };

    writeFile(path, "{not valid json");
    CHECK(contains(errorOf(), "JSON"));

    writeFile(path, "");
    CHECK(contains(errorOf(), "JSON"));

    writeFile(path, "[]");
    CHECK(contains(errorOf(), "校验失败"));

    writeFile(path, R"({"version": 2, "pet": {}})");
    CHECK(contains(errorOf(), "版本"));

    writeFile(path, R"({"version": 1})");
    CHECK(contains(errorOf(), "校验失败"));

    writeFile(path, R"({"version": 1, "pet": []})");
    CHECK(contains(errorOf(), "校验失败"));

    {
        std::ofstream out(path, std::ios::out | std::ios::binary | std::ios::trunc);
        const unsigned char badBytes[] = {0xFF, 0xFE, 0x00, 0x00};
        out.write(reinterpret_cast<const char*>(badBytes), sizeof(badBytes));
    }
    CHECK(contains(errorOf(), "JSON"));
}

void testTamperedSaveFieldsAreRejected() {
    TempDirectory tempDir("virtual_pet_cpp_test_");
    const std::filesystem::path path = tempDir.path() / "save.json";
    const SaveRepository repo(path);

    Pet base("团子");
    (void)base.performTurn(Command::Feed);
    const std::string valid = serializeSaveDocument(base);

    auto errorAfterReplace = [&](const std::string& from, const std::string& to) -> std::string {
        const std::size_t position = valid.find(from);
        if (position == std::string::npos) {
            reportFailure(__FILE__, __LINE__, "测试构造失败：找不到片段 " + from);
            return "<not found>";
        }
        std::string text = valid;
        text.replace(position, from.size(), to);
        writeFile(path, text);
        try {
            (void)repo.load();
        } catch (const SaveError& exc) {
            return exc.what();
        }
        return "<no exception>";
    };

    CHECK(contains(errorAfterReplace("    \"hunger\": 8,\n", "    \"hunger\": 99,\n"),
                   "当前属性与最后一条行为记录"));
    CHECK(contains(errorAfterReplace("    \"state\": \"EATING\",\n", "    \"state\": \"IDLE\",\n"),
                   "状态不一致"));
    CHECK(contains(errorAfterReplace("        \"turn\": 1,\n", "        \"turn\": 5,\n"),
                   "turn 应为 1"));
    CHECK(contains(errorAfterReplace("    \"play_preference\": 0,\n", ""), "缺少字段"));
    CHECK(contains(errorAfterReplace("    \"last_reason\": \"", "    \"last_reason\": \"X"),
                   "last_reason"));
    CHECK(contains(errorAfterReplace("        \"command\": \"FEED\",\n",
                                     "        \"command\": \"FLY\",\n"),
                   "未知操作"));
    CHECK(contains(errorAfterReplace("        \"state\": \"EATING\",\n",
                                     "        \"state\": \"FLYING\",\n"),
                   "未知状态"));
    CHECK(contains(errorAfterReplace("        \"turn\": 1,\n", "        \"turn\": 0,\n"),
                   "1..1000000000"));
    CHECK(contains(errorAfterReplace("  \"version\": 1,", "  \"version\": \"1\","),
                   "version 必须是整数"));
    CHECK(contains(errorAfterReplace("      \"scores\": null", "      \"scores\": {\"IDLE\": 40}"),
                   "四种行为"));

    // 把 pet 路径指向目录：读取与保存都应失败
    const SaveRepository dirRepo(tempDir.path());
    CHECK_THROWS_AS(dirRepo.load(), SaveError);
    CHECK_THROWS_AS(dirRepo.save(base), SaveError);
    CHECK(!std::filesystem::exists(std::filesystem::path(tempDir.path().string() + ".tmp")));
}

void testBackupCorruptCopiesWithoutRemovingOriginal() {
    TempDirectory tempDir("virtual_pet_cpp_test_");
    const std::filesystem::path path = tempDir.path() / "save.json";
    writeFile(path, "{broken");
    const SaveRepository repo(path);

    const std::optional<std::filesystem::path> backup = repo.backupCorrupt();
    CHECK(backup.has_value());
    if (backup.has_value()) {
        CHECK(std::filesystem::is_regular_file(*backup));
        CHECK(contains(backup->filename().string(), ".corrupt-"));
        CHECK(contains(backup->filename().string(), ".bak"));
        CHECK_EQ(readFile(*backup), std::string("{broken"));
    }
    CHECK_EQ(readFile(path), std::string("{broken"));  // 原文件不删除、不改动

    const std::optional<std::filesystem::path> secondBackup = repo.backupCorrupt();
    CHECK(secondBackup.has_value());
    if (backup.has_value() && secondBackup.has_value()) {
        CHECK(*backup != *secondBackup);  // 同一秒内重复备份也不会互相覆盖
    }
}

void testSerializedDocumentLoadsWithSameState() {
    TempDirectory tempDir("virtual_pet_cpp_test_");
    const SaveRepository repo(tempDir.path() / "save.json");

    // 名字里包含需要 JSON 转义的 ASCII 引号与反斜杠
    Pet pet("A\"B\\C");
    for (Command command : {Command::Play, Command::Wait, Command::Feed, Command::Wait}) {
        (void)pet.performTurn(command);
    }
    repo.save(pet);
    const std::string raw = readFile(repo.path());
    CHECK(contains(raw, "\\\"B\\\\C"));  // 文件中确实是转义后的 JSON
    const std::optional<Pet> loaded = repo.load();
    CHECK(loaded.has_value());
    if (loaded.has_value()) {
        CHECK_EQ(loaded->name(), pet.name());
        CHECK_EQ(serializeSaveDocument(*loaded), serializeSaveDocument(pet));
        CHECK(loaded->history() == pet.history());
    }
}

// ---------------------------------------------------------------------------
// 交互循环、创建宠物、命令行参数
// ---------------------------------------------------------------------------

void testInteractiveLoopNonTurnCommandsAndUnknownInput() {
    TempDirectory tempDir("virtual_pet_cpp_test_");
    const SaveRepository repo(tempDir.path() / "save.json");
    Pet pet("团子");
    (void)pet.performTurn(Command::Feed);

    std::istringstream in("5\n8\n6\nbogus\n\n0\n");
    std::ostringstream out;
    const int code = runInteractive(pet, repo, in, out);
    const std::string text = out.str();

    CHECK_EQ(code, 0);
    CHECK_EQ(pet.turnsCompleted(), 1);  // 查看状态/帮助/历史/未知输入都不推进回合
    CHECK(contains(text, "宠物状态"));
    CHECK(contains(text, "操作与规则帮助"));
    CHECK(contains(text, "行为记录"));
    CHECK(contains(text, "无法识别的指令"));
    CHECK(contains(text, "存档已保存"));
    CHECK(repo.exists());
    const std::optional<Pet> loaded = repo.load();
    CHECK(loaded.has_value());
    if (loaded.has_value()) {
        CHECK_EQ(loaded->turnsCompleted(), 1);
    }
}

void testInteractiveLoopPlaysAndAutosaves() {
    TempDirectory tempDir("virtual_pet_cpp_test_");
    const SaveRepository repo(tempDir.path() / "save.json");
    Pet pet("团子");

    std::istringstream in("1\n4\n0\n");
    std::ostringstream out;
    const int code = runInteractive(pet, repo, in, out);
    const std::string text = out.str();

    CHECK_EQ(code, 0);
    CHECK_EQ(pet.turnsCompleted(), 2);
    CHECK(contains(text, "[第 1 回合]"));
    CHECK(contains(text, "[第 2 回合]"));
    CHECK(contains(text, "当前行为：进食"));
    CHECK(contains(text, "当前行为：空闲"));
    CHECK(repo.exists());
    const std::optional<Pet> loaded = repo.load();
    CHECK(loaded.has_value());
    if (loaded.has_value()) {
        CHECK_EQ(loaded->turnsCompleted(), 2);
        CHECK(loaded->history() == pet.history());
    }
}

void testInteractiveLoopEofSaves() {
    TempDirectory tempDir("virtual_pet_cpp_test_");
    const SaveRepository repo(tempDir.path() / "save.json");
    Pet pet("团子");
    std::istringstream in("");
    std::ostringstream out;

    const int code = runInteractive(pet, repo, in, out);
    CHECK_EQ(code, 0);
    CHECK(contains(out.str(), "输入结束"));
    CHECK(contains(out.str(), "存档已保存"));
    CHECK(repo.exists());
    const std::optional<Pet> loaded = repo.load();
    CHECK(loaded.has_value());
    if (loaded.has_value()) {
        CHECK_EQ(loaded->turnsCompleted(), 0);
    }
}

void testCreatePetInteractively() {
    {
        std::istringstream in("   \n");
        std::ostringstream out;
        Pet pet = createPetInteractively(std::nullopt, in, out);
        CHECK_EQ(pet.name(), std::string("团子"));
        CHECK(contains(out.str(), "请给宠物起个名字"));
    }
    {
        std::istringstream in("这个名字实在是太长超过十二个字符了\n小白\n");
        std::ostringstream out;
        Pet pet = createPetInteractively(std::nullopt, in, out);
        CHECK_EQ(pet.name(), std::string("小白"));
        CHECK(contains(out.str(), "名字不合法"));
        CHECK(contains(out.str(), "请重新输入名字"));
    }
    {
        std::istringstream in("");
        std::ostringstream out;
        Pet pet = createPetInteractively(std::optional<std::string>("阿福"), in, out);
        CHECK_EQ(pet.name(), std::string("阿福"));
        CHECK(out.str().empty());  // 直接指定名字时不输出提示
    }
    {
        std::istringstream in("");
        std::ostringstream out;
        CHECK_THROWS_AS(createPetInteractively(std::optional<std::string>(""), in, out), PetError);
    }
    {
        // 名字输入遇到 EOF：使用默认名字
        std::istringstream in("太长太长太长太长太长太长太长\n");
        std::ostringstream out;
        Pet pet = createPetInteractively(std::nullopt, in, out);
        CHECK_EQ(pet.name(), std::string("团子"));
    }
}

void testParseArguments() {
    {
        CliOptions options;
        std::string error;
        const auto result = parseArguments({"--save", "x.json", "--new", "--name", "团子"}, options, error);
        CHECK(result == ArgParseResult::Ok);
        CHECK_EQ(options.savePath.string(), std::string("x.json"));
        CHECK(options.newGame);
        CHECK(!options.demo);
        CHECK(options.name.has_value() && *options.name == "团子");
        CHECK(error.empty());
    }
    {
        CliOptions options;
        std::string error;
        const auto result = parseArguments({"--save=y.json", "--demo", "--name=小白"}, options, error);
        CHECK(result == ArgParseResult::Ok);
        CHECK_EQ(options.savePath.string(), std::string("y.json"));
        CHECK(options.demo);
        CHECK(options.name.has_value() && *options.name == "小白");
    }
    {
        CliOptions options;
        std::string error;
        CHECK(parseArguments({}, options, error) == ArgParseResult::Ok);
        CHECK_EQ(options.savePath.string(), std::string("pet_save.json"));
        CHECK(parseArguments({"--help"}, options, error) == ArgParseResult::Help);
        CHECK(parseArguments({"-h"}, options, error) == ArgParseResult::Help);
    }
    {
        CliOptions options;
        std::string error;
        CHECK(parseArguments({"--unknown"}, options, error) == ArgParseResult::Error);
        CHECK(contains(error, "未知参数"));
        CHECK(parseArguments({"--save"}, options, error) == ArgParseResult::Error);
        CHECK(contains(error, "--save 需要一个路径参数"));
        CHECK(parseArguments({"--name"}, options, error) == ArgParseResult::Error);
        CHECK(contains(error, "--name 需要一个名字参数"));
        CHECK(parseArguments({"--save="}, options, error) == ArgParseResult::Error);
        CHECK(contains(error, "路径不能为空"));
    }
}

void testAcceptanceDemoRuns() {
    std::ostringstream out;
    bool succeeded = true;
    try {
        runAcceptanceDemo(out);
    } catch (const std::exception& exc) {
        succeeded = false;
        reportFailure(__FILE__, __LINE__, std::string("验收演示抛出异常：") + exc.what());
    }
    CHECK(succeeded);
    CHECK(contains(out.str(), "演示 1/6"));
    CHECK(contains(out.str(), "演示 6/6"));
    CHECK(contains(out.str(), "验收演示全部通过"));
}

// ---------------------------------------------------------------------------
// 入口
// ---------------------------------------------------------------------------

int main() {
    std::cout << "虚拟宠物系统（C++17）自动化测试\n";
    std::cout << "============================================================\n";

    runTest("创建宠物：默认属性与名字规范化", testCreateDefaultsAndNameNormalization);
    runTest("非法构造参数校验", testInvalidConstructorInputs);
    runTest("单次喂食与连续喂食触底/吃撑", testSingleAndContinuousFeeding);
    runTest("直接指令映射到行为", testDirectCommandsMapToBehaviorsOnFreshPet);
    runTest("非回合指令不推进回合", testOnlyTurnCommandsAdvanceTurns);
    runTest("解析指令别名", testParseCommandAliases);
    runTest("又饿又困：先睡、继续睡、醒后进食", testHungryAndTiredPrefersSleepThenEats);
    runTest("硬性规则覆盖直接指令", testUrgentNeedsOverrideDirectCommands);
    runTest("睡眠延续与苏醒线", testSleepContinuationAndWakeLine);
    runTest("睡眠延续且同时饥饿", testContinuationNoteWhenAlsoHungry);
    runTest("等待评分与平局打破", testWaitScoringAndTieBreaking);
    runTest("历史偏好改变自主行为", testPlayPreferenceChangesAutonomousBehavior);
    runTest("每次玩耍偏好 +2 并封顶 20", testEachPlayAddsTwoPreferenceAndCapsAtTwenty);
    runTest("固定序列重放确定性", testSeededReplayIsDeterministic);
    runTest("六种属性边界场景", testSixBoundaryScenarios);
    runTest("300 回合长跑不越界", testLongDeterministicRunNeverLeavesBounds);
    runTest("JSON 解析、转义与错误处理", testJsonParserAndEscaping);
    runTest("存档往返、读档继续一致", testRoundTripAndContinueAfterLoad);
    runTest("缺失存档与嵌套目录保存", testMissingSaveAndNestedDirectorySave);
    runTest("损坏及非法存档抛 SaveError", testCorruptAndInvalidSavesRaiseSaveError);
    runTest("篡改存档字段被拒绝", testTamperedSaveFieldsAreRejected);
    runTest("损坏存档备份不删除原文件", testBackupCorruptCopiesWithoutRemovingOriginal);
    runTest("含转义字符的名字存档往返", testSerializedDocumentLoadsWithSameState);
    runTest("交互循环：非回合指令与未知输入", testInteractiveLoopNonTurnCommandsAndUnknownInput);
    runTest("交互循环：回合推进与自动保存", testInteractiveLoopPlaysAndAutosaves);
    runTest("交互循环：EOF 保存", testInteractiveLoopEofSaves);
    runTest("交互创建宠物：默认、重试与 EOF", testCreatePetInteractively);
    runTest("命令行参数解析", testParseArguments);
    runTest("验收演示整体运行", testAcceptanceDemoRuns);

    std::cout << "============================================================\n";
    std::cout << "共 " << gChecks << " 项检查，失败 " << gFailures << " 项\n";
    if (gFailures == 0) {
        std::cout << "全部测试通过\n";
        return 0;
    }
    std::cout << "存在失败测试\n";
    return 1;
}
