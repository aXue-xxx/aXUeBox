#pragma once

// PetSave.h —— 存档序列化、严格反序列化、原子读写与临时目录

#include "Json.h"
#include "Pet.h"

#include <filesystem>
#include <optional>
#include <string>

// 生成 JSON 存档文档（version = 1）
std::string serializeSaveDocument(const Pet& pet);

// 从 JSON 构造 Pet（严格校验）
Pet petFromJson(const JsonValue& root);

class SaveRepository {
public:
    explicit SaveRepository(std::filesystem::path path);

    const std::filesystem::path& path() const noexcept { return path_; }

    bool exists() const;

    // 原子保存：同目录临时文件 -> flush/close -> 替换目标文件
    void save(const Pet& pet) const;

    // 存档不存在返回 nullopt；损坏或校验失败抛出 SaveError
    std::optional<Pet> load() const;

    // 把损坏的存档复制一份备份（不删除原文件），返回备份路径
    std::optional<std::filesystem::path> backupCorrupt() const;

private:
    std::filesystem::path path_;
};

// 临时目录：用于 --demo 与测试，析构时自动清理
class TempDirectory {
public:
    explicit TempDirectory(const std::string& prefix = "virtual_pet_demo_");
    ~TempDirectory();

    TempDirectory(const TempDirectory&) = delete;
    TempDirectory& operator=(const TempDirectory&) = delete;

    const std::filesystem::path& path() const noexcept { return path_; }

private:
    std::filesystem::path path_;
};
