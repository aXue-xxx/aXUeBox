#pragma once

// PetCommon.h —— 公共常量、异常类型与基础工具函数声明
// 对应实现见 PetCommon.cpp

#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// ---------------------------------------------------------------------------
// 常量与异常
// ---------------------------------------------------------------------------

constexpr int kAttrMin = 0;
constexpr int kAttrMax = 100;
constexpr int kInitialHunger = 40;
constexpr int kInitialEnergy = 70;
constexpr int kInitialMood = 70;
constexpr int kMaxNameLength = 12;
inline const std::string kDefaultName = "团子";

// 硬性状态转换阈值
constexpr int kFatigueLimit = 20;   // 精力 <= 20：强制睡眠（最高优先级）
constexpr int kHungerLimit = 75;    // 饥饿值 >= 75：强制进食（仅次于强制睡眠）
constexpr int kWakeEnergy = 50;     // 睡眠状态下精力 < 50：继续睡眠，达到 50 才苏醒

// 行为效果
constexpr int kFeedHungerRelief = 32;
constexpr int kFeedEnergyCost = 2;
constexpr int kFeedMoodGain = 5;
constexpr int kOverfeedMoodLoss = 8;
constexpr int kOverfeedEnergyCost = 1;

constexpr int kPlayHungerGain = 10;
constexpr int kPlayEnergyCost = 24;
constexpr int kPlayMoodGain = 9;
constexpr int kPlayPreferenceGain = 2;
constexpr int kMaxPlayPreference = 20;

constexpr int kSleepHungerGain = 5;
constexpr int kSleepEnergyGain = 26;
constexpr int kSleepMoodGain = 2;

constexpr int kIdleHungerGain = 5;
constexpr int kIdleEnergyCost = 3;
constexpr int kIdleMoodLoss = 2;

inline const std::string kInitialReason = "刚刚来到新家，正在熟悉环境。";
constexpr int kSaveVersion = 1;
constexpr std::size_t kHistoryDisplayLimit = 15;

class PetError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class SaveError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class JsonError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// ---------------------------------------------------------------------------
// 基础工具
// ---------------------------------------------------------------------------

int clampInt(int value, int low = kAttrMin, int high = kAttrMax);
bool isAsciiSpace(unsigned char c);
bool isAsciiDigit(char c);
std::string toLowerAscii(std::string text);
std::string trimCopy(const std::string& text);
std::string normalizeName(const std::string& raw);
bool isValidUtf8(std::string_view text);
std::size_t utf8CodePointCount(std::string_view text);
std::string validateName(const std::string& raw);
std::string joinStrings(const std::vector<std::string>& parts, const std::string& separator);
std::string displayPath(const std::filesystem::path& path);

#ifdef _WIN32
void setupConsoleUtf8();
#endif
std::string argumentToUtf8(const char* argument);
std::filesystem::path pathFromUtf8(const std::string& text);
