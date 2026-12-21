#pragma once

// Pet.h —— 领域核心：状态/指令枚举、值对象、行为选择器与 Pet 实体
// 对应实现见 Pet.cpp

#include "PetCommon.h"

#include <array>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 枚举与转换
// ---------------------------------------------------------------------------

enum class PetState {
    Sleeping,
    Eating,
    Playing,
    Idle
};

// 固定优先级：越靠前优先级越高，同时用于硬性判定顺序和平局打破
inline constexpr std::array<PetState, 4> kBehaviorPriority{
    PetState::Sleeping, PetState::Eating, PetState::Playing, PetState::Idle};

enum class Command {
    Feed,
    Play,
    Rest,
    Wait,
    Status,
    History,
    Save,
    Help,
    Quit
};

std::string petStateLabel(PetState state);
std::string petStateName(PetState state);
std::optional<PetState> petStateFromName(const std::string& name);
std::string commandLabel(Command command);
std::string commandWord(Command command);
std::string commandName(Command command);
std::optional<Command> commandFromName(const std::string& name);
bool isTurnCommand(Command command);

// 直接指令（未被硬性规则接管时）对应的目标状态
std::optional<PetState> directBehavior(Command command);

const std::string& priorityText();
std::optional<Command> parseCommand(const std::string& raw);

// ---------------------------------------------------------------------------
// 值对象
// ---------------------------------------------------------------------------

struct Attributes {
    int hunger = 0;
    int energy = 0;
    int mood = 0;
};

bool operator==(const Attributes& lhs, const Attributes& rhs);
bool operator!=(const Attributes& lhs, const Attributes& rhs);

struct BehaviorRecord {
    int turn = 0;
    Command command = Command::Wait;
    PetState state = PetState::Idle;
    std::string reason;
    Attributes before;
    Attributes after;
    std::string effectNote;
    int preferenceAfter = 0;
    std::optional<std::map<PetState, int>> scores;
};

bool operator==(const BehaviorRecord& lhs, const BehaviorRecord& rhs);
bool operator!=(const BehaviorRecord& lhs, const BehaviorRecord& rhs);

struct BehaviorDecision {
    PetState state = PetState::Idle;
    std::string reason;
    std::optional<std::map<PetState, int>> scores;
};

// ---------------------------------------------------------------------------
// 状态机 / 行为选择
// ---------------------------------------------------------------------------

class BehaviorSelector {
public:
    // 四种行为的基础评分参数
    static constexpr int kIdleScore = 40;
    static constexpr int kBaseScore = 20;
    static constexpr int kNeedWeight = 2;
    static constexpr int kNeedReference = 45;
    static constexpr int kHungerReference = 55;

    // 判定顺序（严格按此顺序，先命中先返回）：
    // 1. 当前为睡眠状态且精力 < 50：继续睡眠（恢复期不响应新指令）。
    // 2. 精力 <= 20：立即睡眠（最高硬性优先级，即使同时饥饿也先睡）。
    // 3. 饥饿值 >= 75：进食（第二硬性优先级，覆盖玩耍/等待/休息）。
    // 4. 喂食 -> 进食；玩耍 -> 玩耍；休息 -> 睡眠。
    // 5. 等待 -> 对四种行为评分，取最高分；同分按 kBehaviorPriority 打破平局。
    BehaviorDecision decide(PetState currentState, const Attributes& attrs, Command command,
                            int playPreference = 0) const;

    // 给四种行为打分（全部为整数，保证确定性）：
    //   空闲：固定 40
    //   睡眠：20 + 2 * max(0, 45 - 精力)
    //   进食：20 + 2 * max(0, 饥饿 - 55)
    //   玩耍：20 + 2 * max(0, 45 - 情绪) + min(20, 玩耍偏好)
    std::map<PetState, int> score(const Attributes& attrs, int playPreference) const;
};

// ---------------------------------------------------------------------------
// 宠物实体
// ---------------------------------------------------------------------------

class Pet {
public:
    explicit Pet(std::string name,
                 int hunger = kInitialHunger,
                 int energy = kInitialEnergy,
                 int mood = kInitialMood,
                 PetState state = PetState::Idle,
                 std::string lastReason = kInitialReason,
                 int playPreference = 0,
                 int turnsCompleted = 0,
                 std::vector<BehaviorRecord> history = {});

    // ---- 只读接口：外部无法直接修改属性 ----

    const std::string& name() const noexcept { return name_; }
    int turnsCompleted() const noexcept { return turnsCompleted_; }
    int hunger() const noexcept { return hunger_; }
    int energy() const noexcept { return energy_; }
    int mood() const noexcept { return mood_; }
    PetState state() const noexcept { return state_; }
    const std::string& lastReason() const noexcept { return lastReason_; }
    int playPreference() const noexcept { return playPreference_; }
    const std::vector<BehaviorRecord>& history() const noexcept { return history_; }

    Attributes attributes() const {
        return Attributes{hunger_, energy_, mood_};
    }

    // 推进一回合：状态机判定 -> 执行行为效果 -> 更新属性与历史
    BehaviorRecord performTurn(Command command,
                               const BehaviorSelector& selector = BehaviorSelector());

private:
    std::string name_;
    int turnsCompleted_;
    int hunger_;
    int energy_;
    int mood_;
    PetState state_;
    std::string lastReason_;
    int playPreference_;
    std::vector<BehaviorRecord> history_;

    static void checkRange(int value, const std::string& label, int low, int high);

    // 执行行为对应的数值变化，所有属性都用 clampInt 限制在 0..100
    std::string applyEffect(PetState behavior);
};
