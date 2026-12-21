// Pet.cpp —— 领域核心实现：枚举转换、行为评分、Pet 状态推进与属性结算

#include "Pet.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

// ---------------------------------------------------------------------------
// 枚举与转换
// ---------------------------------------------------------------------------

std::string petStateLabel(PetState state) {
    switch (state) {
        case PetState::Sleeping: return "睡眠";
        case PetState::Eating: return "进食";
        case PetState::Playing: return "玩耍";
        case PetState::Idle: return "空闲";
    }
    return "未知";
}

std::string petStateName(PetState state) {
    switch (state) {
        case PetState::Sleeping: return "SLEEPING";
        case PetState::Eating: return "EATING";
        case PetState::Playing: return "PLAYING";
        case PetState::Idle: return "IDLE";
    }
    return "UNKNOWN";
}

std::optional<PetState> petStateFromName(const std::string& name) {
    if (name == "SLEEPING") return PetState::Sleeping;
    if (name == "EATING") return PetState::Eating;
    if (name == "PLAYING") return PetState::Playing;
    if (name == "IDLE") return PetState::Idle;
    return std::nullopt;
}

std::string commandLabel(Command command) {
    switch (command) {
        case Command::Feed: return "喂食";
        case Command::Play: return "玩耍";
        case Command::Rest: return "休息";
        case Command::Wait: return "等待";
        case Command::Status: return "查看状态";
        case Command::History: return "行为记录";
        case Command::Save: return "保存";
        case Command::Help: return "帮助";
        case Command::Quit: return "退出";
    }
    return "未知";
}

std::string commandWord(Command command) {
    switch (command) {
        case Command::Feed: return "feed";
        case Command::Play: return "play";
        case Command::Rest: return "rest";
        case Command::Wait: return "wait";
        case Command::Status: return "status";
        case Command::History: return "history";
        case Command::Save: return "save";
        case Command::Help: return "help";
        case Command::Quit: return "quit";
    }
    return "unknown";
}

std::string commandName(Command command) {
    switch (command) {
        case Command::Feed: return "FEED";
        case Command::Play: return "PLAY";
        case Command::Rest: return "REST";
        case Command::Wait: return "WAIT";
        case Command::Status: return "STATUS";
        case Command::History: return "HISTORY";
        case Command::Save: return "SAVE";
        case Command::Help: return "HELP";
        case Command::Quit: return "QUIT";
    }
    return "UNKNOWN";
}

std::optional<Command> commandFromName(const std::string& name) {
    if (name == "FEED") return Command::Feed;
    if (name == "PLAY") return Command::Play;
    if (name == "REST") return Command::Rest;
    if (name == "WAIT") return Command::Wait;
    if (name == "STATUS") return Command::Status;
    if (name == "HISTORY") return Command::History;
    if (name == "SAVE") return Command::Save;
    if (name == "HELP") return Command::Help;
    if (name == "QUIT") return Command::Quit;
    return std::nullopt;
}

bool isTurnCommand(Command command) {
    return command == Command::Feed || command == Command::Play ||
           command == Command::Rest || command == Command::Wait;
}

// 直接指令（未被硬性规则接管时）对应的目标状态
std::optional<PetState> directBehavior(Command command) {
    switch (command) {
        case Command::Feed: return PetState::Eating;
        case Command::Play: return PetState::Playing;
        case Command::Rest: return PetState::Sleeping;
        default: return std::nullopt;
    }
}

const std::string& priorityText() {
    static const std::string text = [] {
        std::string result;
        for (std::size_t i = 0; i < kBehaviorPriority.size(); ++i) {
            if (i != 0) {
                result += " > ";
            }
            result += petStateLabel(kBehaviorPriority[i]);
        }
        return result;
    }();
    return text;
}

std::optional<Command> parseCommand(const std::string& raw) {
    const std::string key = toLowerAscii(trimCopy(raw));
    static const std::map<std::string, Command> aliases = {
        {"1", Command::Feed}, {"feed", Command::Feed}, {"f", Command::Feed}, {"喂食", Command::Feed}, {"喂", Command::Feed},
        {"2", Command::Play}, {"play", Command::Play}, {"p", Command::Play}, {"玩耍", Command::Play}, {"玩", Command::Play},
        {"3", Command::Rest}, {"rest", Command::Rest}, {"r", Command::Rest}, {"休息", Command::Rest}, {"睡", Command::Rest},
        {"4", Command::Wait}, {"wait", Command::Wait}, {"w", Command::Wait}, {"等待", Command::Wait}, {"等", Command::Wait},
        {"5", Command::Status}, {"status", Command::Status}, {"状态", Command::Status}, {"查看状态", Command::Status},
        {"6", Command::History}, {"history", Command::History}, {"记录", Command::History}, {"行为记录", Command::History},
        {"7", Command::Save}, {"save", Command::Save}, {"保存", Command::Save},
        {"8", Command::Help}, {"help", Command::Help}, {"h", Command::Help}, {"?", Command::Help}, {"帮助", Command::Help},
        {"0", Command::Quit}, {"quit", Command::Quit}, {"exit", Command::Quit}, {"q", Command::Quit}, {"退出", Command::Quit},
    };
    const auto it = aliases.find(key);
    if (it == aliases.end()) {
        return std::nullopt;
    }
    return it->second;
}

// ---------------------------------------------------------------------------
// 值对象
// ---------------------------------------------------------------------------

bool operator==(const Attributes& lhs, const Attributes& rhs) {
    return lhs.hunger == rhs.hunger && lhs.energy == rhs.energy && lhs.mood == rhs.mood;
}

bool operator!=(const Attributes& lhs, const Attributes& rhs) {
    return !(lhs == rhs);
}

bool operator==(const BehaviorRecord& lhs, const BehaviorRecord& rhs) {
    return lhs.turn == rhs.turn && lhs.command == rhs.command && lhs.state == rhs.state &&
           lhs.reason == rhs.reason && lhs.before == rhs.before && lhs.after == rhs.after &&
           lhs.effectNote == rhs.effectNote && lhs.preferenceAfter == rhs.preferenceAfter &&
           lhs.scores == rhs.scores;
}

bool operator!=(const BehaviorRecord& lhs, const BehaviorRecord& rhs) {
    return !(lhs == rhs);
}

// ---------------------------------------------------------------------------
// 状态机 / 行为选择
// ---------------------------------------------------------------------------

BehaviorDecision BehaviorSelector::decide(PetState currentState, const Attributes& attrs,
                                          Command command, int playPreference) const {
    if (!isTurnCommand(command)) {
        throw std::invalid_argument(commandLabel(command) + " 不是会推进回合的操作");
    }

    // 规则 1：睡眠恢复期继续睡眠
    if (currentState == PetState::Sleeping && attrs.energy < kWakeEnergy) {
        std::string reason = "上回合处于睡眠且精力 " + std::to_string(attrs.energy) + " < " +
                             std::to_string(kWakeEnergy) + "（苏醒线），继续睡眠恢复体力";
        if (attrs.hunger >= kHungerLimit) {
            reason += "；虽然饥饿值已达 " + std::to_string(attrs.hunger) + " >= " +
                      std::to_string(kHungerLimit) + "，仍按“" + priorityText() + "”先睡醒再进食";
        }
        return BehaviorDecision{PetState::Sleeping, reason, std::nullopt};
    }

    // 规则 2：疲劳硬性优先级最高
    if (attrs.energy <= kFatigueLimit) {
        std::string reason;
        if (attrs.hunger >= kHungerLimit) {
            reason = "精力 " + std::to_string(attrs.energy) + " <= " +
                     std::to_string(kFatigueLimit) + "（疲劳警戒线），同时饥饿值 " +
                     std::to_string(attrs.hunger) + " >= " + std::to_string(kHungerLimit) +
                     "（饥饿警戒线）；按优先级“" + priorityText() + "”先睡眠";
        } else {
            reason = "精力 " + std::to_string(attrs.energy) + " <= " +
                     std::to_string(kFatigueLimit) + "（疲劳警戒线）；按优先级“" +
                     priorityText() + "”立即睡眠";
        }
        return BehaviorDecision{PetState::Sleeping, reason, std::nullopt};
    }

    // 规则 3：饥饿硬性优先级次之（此时精力一定 > 20）
    if (attrs.hunger >= kHungerLimit) {
        const std::string reason =
            "饥饿值 " + std::to_string(attrs.hunger) + " >= " + std::to_string(kHungerLimit) +
            "（饥饿警戒线），且精力 " + std::to_string(attrs.energy) + " > " +
            std::to_string(kFatigueLimit) + "；按优先级“" + priorityText() + "”先进食";
        return BehaviorDecision{PetState::Eating, reason, std::nullopt};
    }

    // 规则 4：直接指令对应状态
    if (command == Command::Feed) {
        return BehaviorDecision{
            PetState::Eating,
            "主人喂食；精力 " + std::to_string(attrs.energy) + " > " +
                std::to_string(kFatigueLimit) + " 且饥饿值 " + std::to_string(attrs.hunger) +
                " < " + std::to_string(kHungerLimit) + "，未触发硬性覆盖，进入进食",
            std::nullopt};
    }
    if (command == Command::Play) {
        return BehaviorDecision{
            PetState::Playing,
            "主人发起玩耍；精力 " + std::to_string(attrs.energy) + " > " +
                std::to_string(kFatigueLimit) + " 且饥饿值 " + std::to_string(attrs.hunger) +
                " < " + std::to_string(kHungerLimit) + "，进入玩耍",
            std::nullopt};
    }
    if (command == Command::Rest) {
        return BehaviorDecision{
            PetState::Sleeping,
            "主人安排休息；精力 " + std::to_string(attrs.energy) + " > " +
                std::to_string(kFatigueLimit) + " 且饥饿值 " + std::to_string(attrs.hunger) +
                " < " + std::to_string(kHungerLimit) + "，进入睡眠",
            std::nullopt};
    }

    // 规则 5：等待回合 -> 行为评分
    std::map<PetState, int> behaviorScores = score(attrs, playPreference);
    PetState bestState = kBehaviorPriority[0];
    for (std::size_t i = 1; i < kBehaviorPriority.size(); ++i) {
        const PetState candidate = kBehaviorPriority[i];
        if (behaviorScores.at(candidate) > behaviorScores.at(bestState)) {
            bestState = candidate;  // 同分不替换，从而保留更高优先级
        }
    }
    std::vector<std::string> scoreParts;
    for (PetState state : kBehaviorPriority) {
        scoreParts.push_back(petStateLabel(state) + " " + std::to_string(behaviorScores.at(state)));
    }
    const std::string reason =
        "等待回合，按属性与偏好评分：" + joinStrings(scoreParts, "、") + "；选择最高分“" +
        petStateLabel(bestState) + "”，平局按“" + priorityText() + "”处理";
    return BehaviorDecision{bestState, reason, behaviorScores};
}

std::map<PetState, int> BehaviorSelector::score(const Attributes& attrs, int playPreference) const {
    const int preference = clampInt(playPreference, 0, kMaxPlayPreference);
    std::map<PetState, int> result;
    result[PetState::Sleeping] =
        kBaseScore + kNeedWeight * std::max(0, kNeedReference - attrs.energy);
    result[PetState::Eating] =
        kBaseScore + kNeedWeight * std::max(0, attrs.hunger - kHungerReference);
    result[PetState::Playing] =
        kBaseScore + kNeedWeight * std::max(0, kNeedReference - attrs.mood) + preference;
    result[PetState::Idle] = kIdleScore;
    return result;
}

// ---------------------------------------------------------------------------
// 宠物实体
// ---------------------------------------------------------------------------

Pet::Pet(std::string name,
         int hunger,
         int energy,
         int mood,
         PetState state,
         std::string lastReason,
         int playPreference,
         int turnsCompleted,
         std::vector<BehaviorRecord> history)
    : name_(validateName(name)),
      turnsCompleted_(turnsCompleted),
      hunger_(hunger),
      energy_(energy),
      mood_(mood),
      state_(state),
      lastReason_(std::move(lastReason)),
      playPreference_(playPreference),
      history_(std::move(history)) {
    checkRange(hunger_, "饥饿值", kAttrMin, kAttrMax);
    checkRange(energy_, "精力", kAttrMin, kAttrMax);
    checkRange(mood_, "情绪", kAttrMin, kAttrMax);
    checkRange(playPreference_, "玩耍偏好", 0, kMaxPlayPreference);
    checkRange(turnsCompleted_, "已完成回合", 0, 1000000000);
    if (history_.size() != static_cast<std::size_t>(turnsCompleted_)) {
        throw PetError("历史记录数量（" + std::to_string(history_.size()) +
                       "）必须等于已完成回合数（" + std::to_string(turnsCompleted_) + "）");
    }
    for (std::size_t i = 0; i < history_.size(); ++i) {
        const int expectedTurn = static_cast<int>(i + 1);
        if (history_[i].turn != expectedTurn) {
            throw PetError("第 " + std::to_string(expectedTurn) + " 条历史记录的回合号应为 " +
                           std::to_string(expectedTurn) + "，实际为 " +
                           std::to_string(history_[i].turn));
        }
    }
}

BehaviorRecord Pet::performTurn(Command command, const BehaviorSelector& selector) {
    if (!isTurnCommand(command)) {
        throw std::invalid_argument("只有 喂食/玩耍/休息/等待 会推进回合");
    }

    const Attributes before = attributes();
    const BehaviorDecision decision = selector.decide(state_, before, command, playPreference_);
    const std::string effectNote = applyEffect(decision.state);
    state_ = decision.state;
    lastReason_ = decision.reason;
    ++turnsCompleted_;

    BehaviorRecord record;
    record.turn = turnsCompleted_;
    record.command = command;
    record.state = decision.state;
    record.reason = decision.reason;
    record.before = before;
    record.after = attributes();
    record.effectNote = effectNote;
    record.preferenceAfter = playPreference_;
    record.scores = decision.scores;
    history_.push_back(record);
    return record;
}

void Pet::checkRange(int value, const std::string& label, int low, int high) {
    if (value < low || value > high) {
        throw PetError(label + " 必须是 " + std::to_string(low) + ".." + std::to_string(high) +
                       " 之间的整数，实际为 " + std::to_string(value));
    }
}

std::string Pet::applyEffect(PetState behavior) {
    if (behavior == PetState::Eating) {
        if (hunger_ == kAttrMin) {
            // 已经吃饱还继续喂：饥饿值停在下限 0，并触发“吃撑”惩罚
            mood_ = clampInt(mood_ - kOverfeedMoodLoss);
            energy_ = clampInt(energy_ - kOverfeedEnergyCost);
            return "吃撑：饥饿值已在下限 0，不再下降；情绪 -" +
                   std::to_string(kOverfeedMoodLoss) + "，精力 -" +
                   std::to_string(kOverfeedEnergyCost) + "。";
        }
        hunger_ = clampInt(hunger_ - kFeedHungerRelief);
        energy_ = clampInt(energy_ - kFeedEnergyCost);
        mood_ = clampInt(mood_ + kFeedMoodGain);
        return "进食：饥饿 -" + std::to_string(kFeedHungerRelief) + "（最低 0），精力 -" +
               std::to_string(kFeedEnergyCost) + "，情绪 +" + std::to_string(kFeedMoodGain) +
               "（最高 100）。";
    }

    if (behavior == PetState::Playing) {
        hunger_ = clampInt(hunger_ + kPlayHungerGain);
        energy_ = clampInt(energy_ - kPlayEnergyCost);
        mood_ = clampInt(mood_ + kPlayMoodGain);
        playPreference_ = std::min(kMaxPlayPreference, playPreference_ + kPlayPreferenceGain);
        return "玩耍：饥饿 +" + std::to_string(kPlayHungerGain) + "，精力 -" +
               std::to_string(kPlayEnergyCost) + "，情绪 +" + std::to_string(kPlayMoodGain) +
               "，玩耍偏好 +" + std::to_string(kPlayPreferenceGain) + "（最高 " +
               std::to_string(kMaxPlayPreference) + "）。";
    }

    if (behavior == PetState::Sleeping) {
        hunger_ = clampInt(hunger_ + kSleepHungerGain);
        energy_ = clampInt(energy_ + kSleepEnergyGain);
        mood_ = clampInt(mood_ + kSleepMoodGain);
        return "睡眠：饥饿 +" + std::to_string(kSleepHungerGain) + "，精力 +" +
               std::to_string(kSleepEnergyGain) + "，情绪 +" + std::to_string(kSleepMoodGain) + "。";
    }

    // PetState::Idle
    hunger_ = clampInt(hunger_ + kIdleHungerGain);
    energy_ = clampInt(energy_ - kIdleEnergyCost);
    mood_ = clampInt(mood_ - kIdleMoodLoss);
    return "空闲：饥饿 +" + std::to_string(kIdleHungerGain) + "，精力 -" +
           std::to_string(kIdleEnergyCost) + "，情绪 -" + std::to_string(kIdleMoodLoss) + "。";
}
