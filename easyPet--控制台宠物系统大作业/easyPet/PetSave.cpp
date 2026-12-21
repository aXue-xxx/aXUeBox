// PetSave.cpp —— 存档序列化、严格反序列化、原子读写与临时目录实现

#include "PetSave.h"

#include <chrono>
#include <ctime>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

std::string attributesToJson(const Attributes& attrs) {
    return "{\"hunger\": " + std::to_string(attrs.hunger) + ", \"energy\": " +
           std::to_string(attrs.energy) + ", \"mood\": " + std::to_string(attrs.mood) + "}";
}

}  // namespace

// 生成 JSON 存档文档（version = 1）
std::string serializeSaveDocument(const Pet& pet) {
    std::string out;
    out += "{\n";
    out += "  \"version\": " + std::to_string(kSaveVersion) + ",\n";
    out += "  \"pet\": {\n";
    out += "    \"name\": " + jsonEscape(pet.name()) + ",\n";
    out += "    \"turns_completed\": " + std::to_string(pet.turnsCompleted()) + ",\n";
    out += "    \"hunger\": " + std::to_string(pet.hunger()) + ",\n";
    out += "    \"energy\": " + std::to_string(pet.energy()) + ",\n";
    out += "    \"mood\": " + std::to_string(pet.mood()) + ",\n";
    out += "    \"state\": " + jsonEscape(petStateName(pet.state())) + ",\n";
    out += "    \"last_reason\": " + jsonEscape(pet.lastReason()) + ",\n";
    out += "    \"play_preference\": " + std::to_string(pet.playPreference()) + ",\n";
    out += "    \"history\": [";

    const std::vector<BehaviorRecord>& history = pet.history();
    if (!history.empty()) {
        out += "\n";
    }
    for (std::size_t i = 0; i < history.size(); ++i) {
        const BehaviorRecord& record = history[i];
        const std::string comma = (i + 1 < history.size()) ? "," : "";
        out += "      {\n";
        out += "        \"turn\": " + std::to_string(record.turn) + ",\n";
        out += "        \"command\": " + jsonEscape(commandName(record.command)) + ",\n";
        out += "        \"state\": " + jsonEscape(petStateName(record.state)) + ",\n";
        out += "        \"reason\": " + jsonEscape(record.reason) + ",\n";
        out += "        \"before\": " + attributesToJson(record.before) + ",\n";
        out += "        \"after\": " + attributesToJson(record.after) + ",\n";
        out += "        \"effect_note\": " + jsonEscape(record.effectNote) + ",\n";
        out += "        \"preference_after\": " + std::to_string(record.preferenceAfter) + ",\n";
        if (record.scores.has_value()) {
            out += "        \"scores\": {\n";
            const std::map<PetState, int>& scores = *record.scores;
            for (std::size_t j = 0; j < kBehaviorPriority.size(); ++j) {
                const PetState state = kBehaviorPriority[j];
                out += "          " + jsonEscape(petStateName(state)) + ": " +
                       std::to_string(scores.at(state)) +
                       (j + 1 < kBehaviorPriority.size() ? "," : "") + "\n";
            }
            out += "        }\n";
        } else {
            out += "        \"scores\": null\n";
        }
        out += "      }" + comma + "\n";
    }
    if (!history.empty()) {
        out += "    ";
    }
    out += "]\n";
    out += "  }\n";
    out += "}\n";
    return out;
}

// ---- 从 JSON 构造 Pet（严格校验） ----

namespace {

const JsonValue* requireField(const JsonValue& object, const std::string& key,
                              const std::string& context) {
    const JsonValue* value = object.find(key);
    if (value == nullptr) {
        throw std::runtime_error(context + " 缺少字段 " + key);
    }
    return value;
}

int requireIntField(const JsonValue& object, const std::string& key, long long low, long long high,
                    const std::string& context) {
    const JsonValue& value = *requireField(object, key, context);
    if (!value.isInt()) {
        throw std::runtime_error(context + "." + key + " 必须是整数");
    }
    const long long number = value.asInt();
    if (number < low || number > high) {
        throw std::runtime_error(context + "." + key + " 必须是 " + std::to_string(low) + ".." +
                                 std::to_string(high) + " 的整数，实际为 " +
                                 std::to_string(number));
    }
    return static_cast<int>(number);
}

std::string requireStringField(const JsonValue& object, const std::string& key,
                               const std::string& context) {
    const JsonValue& value = *requireField(object, key, context);
    if (!value.isString()) {
        throw std::runtime_error(context + "." + key + " 必须是字符串");
    }
    return value.asString();
}

Attributes attributesFromJson(const JsonValue& value, const std::string& context) {
    if (!value.isObject()) {
        throw std::runtime_error(context + " 必须是对象");
    }
    return Attributes{
        requireIntField(value, "hunger", kAttrMin, kAttrMax, context),
        requireIntField(value, "energy", kAttrMin, kAttrMax, context),
        requireIntField(value, "mood", kAttrMin, kAttrMax, context),
    };
}

std::optional<std::map<PetState, int>> scoresFromJson(const JsonValue& value,
                                                      const std::string& context) {
    if (value.isNull()) {
        return std::nullopt;
    }
    if (!value.isObject()) {
        throw std::runtime_error(context + " 必须是对象或 null");
    }
    const JsonValue::Object& object = value.asObject();
    if (object.size() != kBehaviorPriority.size()) {
        throw std::runtime_error(context + " 必须且只能包含四种行为");
    }
    std::map<PetState, int> scores;
    for (const auto& entry : object) {
        const std::optional<PetState> state = petStateFromName(entry.first);
        if (!state.has_value()) {
            throw std::runtime_error(context + " 中存在未知状态：" + entry.first);
        }
        if (!entry.second.isInt()) {
            throw std::runtime_error(context + "." + entry.first + " 必须是整数");
        }
        const long long number = entry.second.asInt();
        if (number < -1000000 || number > 1000000) {
            throw std::runtime_error(context + "." + entry.first + " 超出评分允许范围");
        }
        scores[*state] = static_cast<int>(number);
    }
    for (PetState state : kBehaviorPriority) {
        if (scores.find(state) == scores.end()) {
            throw std::runtime_error(context + " 缺少状态 " + petStateName(state));
        }
    }
    return scores;
}

BehaviorRecord recordFromJson(const JsonValue& value, int expectedTurn) {
    const std::string context = "行为记录[" + std::to_string(expectedTurn) + "]";
    if (!value.isObject()) {
        throw std::runtime_error(context + " 必须是对象");
    }
    const int turn = requireIntField(value, "turn", 1, 1000000000, context);
    if (turn != expectedTurn) {
        throw std::runtime_error("第 " + std::to_string(expectedTurn) + " 条行为记录的 turn 应为 " +
                                 std::to_string(expectedTurn) + "，实际为 " + std::to_string(turn));
    }

    const std::string commandText = requireStringField(value, "command", context);
    const std::optional<Command> command = commandFromName(commandText);
    if (!command.has_value()) {
        throw std::runtime_error(context + " 中存在未知操作：" + commandText);
    }

    const std::string stateText = requireStringField(value, "state", context);
    const std::optional<PetState> state = petStateFromName(stateText);
    if (!state.has_value()) {
        throw std::runtime_error(context + " 中存在未知状态：" + stateText);
    }

    const std::string reason = requireStringField(value, "reason", context);
    if (reason.empty()) {
        throw std::runtime_error(context + ".reason 必须是非空字符串");
    }

    const std::string effectNote = requireStringField(value, "effect_note", context);
    const int preferenceAfter =
        requireIntField(value, "preference_after", 0, kMaxPlayPreference, context);
    const std::optional<std::map<PetState, int>> scores =
        scoresFromJson(*requireField(value, "scores", context), context + ".scores");

    BehaviorRecord record;
    record.turn = turn;
    record.command = *command;
    record.state = *state;
    record.reason = reason;
    record.before = attributesFromJson(*requireField(value, "before", context), context + ".before");
    record.after = attributesFromJson(*requireField(value, "after", context), context + ".after");
    record.effectNote = effectNote;
    record.preferenceAfter = preferenceAfter;
    record.scores = scores;
    return record;
}

}  // namespace

Pet petFromJson(const JsonValue& root) {
    if (!root.isObject()) {
        throw std::runtime_error("存档顶层必须是 JSON 对象");
    }

    const int version = requireIntField(root, "version", std::numeric_limits<int>::min(),
                                        std::numeric_limits<int>::max(), "存档");
    if (version != kSaveVersion) {
        throw std::runtime_error("不支持的存档版本：" + std::to_string(version) + "（当前支持 " +
                                 std::to_string(kSaveVersion) + "）");
    }

    const JsonValue& petValue = *requireField(root, "pet", "存档");
    if (!petValue.isObject()) {
        throw std::runtime_error("pet 必须是对象");
    }

    const std::string name = requireStringField(petValue, "name", "pet");
    const int turnsCompleted = requireIntField(petValue, "turns_completed", 0, 1000000000, "pet");
    const int hunger = requireIntField(petValue, "hunger", kAttrMin, kAttrMax, "pet");
    const int energy = requireIntField(petValue, "energy", kAttrMin, kAttrMax, "pet");
    const int mood = requireIntField(petValue, "mood", kAttrMin, kAttrMax, "pet");

    const std::string stateText = requireStringField(petValue, "state", "pet");
    const std::optional<PetState> state = petStateFromName(stateText);
    if (!state.has_value()) {
        throw std::runtime_error("未知的宠物状态：" + stateText);
    }

    const std::string lastReason = requireStringField(petValue, "last_reason", "pet");
    if (lastReason.empty()) {
        throw std::runtime_error("last_reason 必须是非空字符串");
    }

    const int playPreference =
        requireIntField(petValue, "play_preference", 0, kMaxPlayPreference, "pet");

    const JsonValue& historyValue = *requireField(petValue, "history", "pet");
    if (!historyValue.isArray()) {
        throw std::runtime_error("history 必须是数组");
    }
    const JsonValue::Array& historyArray = historyValue.asArray();
    if (historyArray.size() != static_cast<std::size_t>(turnsCompleted)) {
        throw std::runtime_error("history 长度（" + std::to_string(historyArray.size()) +
                                 "）与 turns_completed（" + std::to_string(turnsCompleted) +
                                 "）不一致");
    }

    std::vector<BehaviorRecord> records;
    records.reserve(historyArray.size());
    for (std::size_t i = 0; i < historyArray.size(); ++i) {
        records.push_back(recordFromJson(historyArray[i], static_cast<int>(i + 1)));
    }

    const Attributes current{hunger, energy, mood};
    if (!records.empty()) {
        const BehaviorRecord& last = records.back();
        if (last.state != *state) {
            throw std::runtime_error("state 与最后一条行为记录的状态不一致");
        }
        if (last.after != current) {
            throw std::runtime_error("当前属性与最后一条行为记录的 after 不一致");
        }
        if (last.preferenceAfter != playPreference) {
            throw std::runtime_error("play_preference 与最后一条行为记录不一致");
        }
        if (last.reason != lastReason) {
            throw std::runtime_error("last_reason 与最后一条行为记录不一致");
        }
    } else {
        if (*state != PetState::Idle) {
            throw std::runtime_error("没有行为记录时，初始 state 必须是 IDLE");
        }
        if (playPreference != 0) {
            throw std::runtime_error("没有行为记录时，play_preference 必须为 0");
        }
    }

    return Pet(name, hunger, energy, mood, *state, lastReason, playPreference, turnsCompleted,
               std::move(records));
}

// ---------------------------------------------------------------------------
// 存档读写
// ---------------------------------------------------------------------------

SaveRepository::SaveRepository(std::filesystem::path path) : path_(std::move(path)) {}

bool SaveRepository::exists() const {
    std::error_code ec;
    const bool result = std::filesystem::exists(path_, ec);
    return !ec && result && std::filesystem::is_regular_file(path_, ec) && !ec;
}

// 原子保存：同目录临时文件 -> flush/close -> 替换目标文件
void SaveRepository::save(const Pet& pet) const {
    const std::string text = serializeSaveDocument(pet);
    std::error_code ec;
    const std::filesystem::path parent = path_.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            throw SaveError("无法创建存档目录 " + parent.string() + "：" + ec.message());
        }
    }

    std::filesystem::path tempPath = path_;
    tempPath += ".tmp";
    std::filesystem::remove(tempPath, ec);
    ec.clear();

    {
        std::ofstream out(tempPath, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!out) {
            throw SaveError("无法写入存档 " + path_.string() + "：无法打开临时文件 " +
                            tempPath.string());
        }
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.flush();
        if (!out.good()) {
            out.close();
            std::filesystem::remove(tempPath, ec);
            throw SaveError("无法写入存档 " + path_.string() + "：写入或刷新失败");
        }
        out.close();
        if (out.fail()) {
            std::filesystem::remove(tempPath, ec);
            throw SaveError("无法写入存档 " + path_.string() + "：关闭文件失败");
        }
    }

#ifdef _WIN32
    if (!MoveFileExW(tempPath.c_str(), path_.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        const DWORD errorCode = GetLastError();
        std::error_code ignored;
        std::filesystem::remove(tempPath, ignored);
        throw SaveError("无法替换存档 " + path_.string() + "（Windows 错误码 " +
                        std::to_string(static_cast<unsigned long>(errorCode)) + "）");
    }
#else
    std::filesystem::rename(tempPath, path_, ec);
    if (ec) {
        const std::string reason = ec.message();
        std::error_code ignored;
        std::filesystem::remove(tempPath, ignored);
        throw SaveError("无法替换存档 " + path_.string() + "：" + reason);
    }
#endif
}

// 存档不存在返回 nullopt；损坏或校验失败抛出 SaveError
std::optional<Pet> SaveRepository::load() const {
    std::error_code ec;
    const bool fileExists = std::filesystem::exists(path_, ec);
    if (ec) {
        if (ec == std::errc::no_such_file_or_directory) {
            return std::nullopt;
        }
        throw SaveError("无法访问存档 " + path_.string() + "：" + ec.message());
    }
    if (!fileExists) {
        return std::nullopt;
    }
    const bool isFile = std::filesystem::is_regular_file(path_, ec);
    if (ec) {
        throw SaveError("无法访问存档 " + path_.string() + "：" + ec.message());
    }
    if (!isFile) {
        throw SaveError("存档路径不是文件：" + path_.string());
    }

    std::ifstream in(path_, std::ios::in | std::ios::binary);
    if (!in) {
        throw SaveError("无法读取存档 " + path_.string() + "：无法打开文件");
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    if (in.bad()) {
        throw SaveError("无法读取存档 " + path_.string() + "：读取失败");
    }
    std::string raw = buffer.str();
    if (raw.size() >= 3 && static_cast<unsigned char>(raw[0]) == 0xEF &&
        static_cast<unsigned char>(raw[1]) == 0xBB &&
        static_cast<unsigned char>(raw[2]) == 0xBF) {
        raw.erase(0, 3);  // 容忍 UTF-8 BOM
    }

    JsonValue root;
    try {
        root = JsonParser(raw).parse();
    } catch (const JsonError& exc) {
        throw SaveError("存档不是有效的 JSON：" + std::string(exc.what()));
    }
    try {
        return petFromJson(root);
    } catch (const SaveError&) {
        throw;
    } catch (const std::exception& exc) {
        throw SaveError("存档内容校验失败：" + std::string(exc.what()));
    }
}

// 把损坏的存档复制一份备份（不删除原文件），返回备份路径
std::optional<std::filesystem::path> SaveRepository::backupCorrupt() const {
    std::error_code ec;
    const bool fileExists = std::filesystem::exists(path_, ec);
    if (ec) {
        throw SaveError("无法访问存档 " + path_.string() + "：" + ec.message());
    }
    if (!fileExists) {
        return std::nullopt;
    }

    const std::time_t now = std::time(nullptr);
#ifdef _MSC_VER
    std::tm localBuffer{};
    const std::tm* local = (localtime_s(&localBuffer, &now) == 0) ? &localBuffer : nullptr;
#else
    const std::tm* local = std::localtime(&now);
#endif
    char stamp[32] = "unknown-time";
    if (local != nullptr) {
        std::strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", local);
    }

    std::filesystem::path backup = path_;
    backup += std::filesystem::path(std::string(".corrupt-") + stamp + ".bak");
    int counter = 1;
    while (std::filesystem::exists(backup)) {
        backup = path_;
        backup += std::filesystem::path(std::string(".corrupt-") + stamp + "-" +
                                        std::to_string(counter) + ".bak");
        ++counter;
    }

    std::filesystem::copy_file(path_, backup, std::filesystem::copy_options::none, ec);
    if (ec) {
        throw SaveError("无法备份损坏的存档到 " + backup.string() + "：" + ec.message());
    }
    return backup;
}

// ---------------------------------------------------------------------------
// 临时目录
// ---------------------------------------------------------------------------

TempDirectory::TempDirectory(const std::string& prefix) {
    std::error_code ec;
    const std::filesystem::path base = std::filesystem::temp_directory_path(ec);
    if (ec) {
        throw std::runtime_error("无法获取临时目录：" + ec.message());
    }
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    for (int attempt = 0; attempt < 1000; ++attempt) {
        path_ = base / (prefix + std::to_string(stamp) + "_" + std::to_string(attempt));
        std::error_code createError;
        if (std::filesystem::create_directory(path_, createError)) {
            return;
        }
        if (createError && createError != std::errc::file_exists) {
            throw std::runtime_error("无法创建临时目录：" + createError.message());
        }
    }
    throw std::runtime_error("无法创建唯一的临时目录");
}

TempDirectory::~TempDirectory() {
    std::error_code ec;
    std::filesystem::remove_all(path_, ec);
}
