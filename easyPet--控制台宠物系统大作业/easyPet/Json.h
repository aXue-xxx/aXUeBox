#pragma once

// Json.h —— 极简 JSON 解析器与字符串转义（只支持存档需要的类型，但语法完整）

#include "PetCommon.h"

#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <vector>

class JsonValue {
public:
    enum class Type { Null, Bool, Int, String, Array, Object };
    using Array = std::vector<JsonValue>;
    using Object = std::map<std::string, JsonValue>;

    JsonValue() : type_(Type::Null) {}
    explicit JsonValue(std::nullptr_t) : type_(Type::Null) {}
    explicit JsonValue(bool value) : type_(Type::Bool), boolValue_(value) {}
    explicit JsonValue(long long value) : type_(Type::Int), intValue_(value) {}
    explicit JsonValue(std::string value) : type_(Type::String), stringValue_(std::move(value)) {}

    static JsonValue array(Array value = {}) {
        JsonValue result;
        result.type_ = Type::Array;
        result.arrayValue_ = std::move(value);
        return result;
    }

    static JsonValue object(Object value = {}) {
        JsonValue result;
        result.type_ = Type::Object;
        result.objectValue_ = std::move(value);
        return result;
    }

    Type type() const noexcept { return type_; }
    bool isNull() const noexcept { return type_ == Type::Null; }
    bool isBool() const noexcept { return type_ == Type::Bool; }
    bool isInt() const noexcept { return type_ == Type::Int; }
    bool isString() const noexcept { return type_ == Type::String; }
    bool isArray() const noexcept { return type_ == Type::Array; }
    bool isObject() const noexcept { return type_ == Type::Object; }

    bool asBool() const {
        if (type_ != Type::Bool) throw JsonError("JSON 值不是布尔值");
        return boolValue_;
    }

    long long asInt() const {
        if (type_ != Type::Int) throw JsonError("JSON 值不是整数");
        return intValue_;
    }

    const std::string& asString() const {
        if (type_ != Type::String) throw JsonError("JSON 值不是字符串");
        return stringValue_;
    }

    const Array& asArray() const {
        if (type_ != Type::Array) throw JsonError("JSON 值不是数组");
        return arrayValue_;
    }

    const Object& asObject() const {
        if (type_ != Type::Object) throw JsonError("JSON 值不是对象");
        return objectValue_;
    }

    const JsonValue* find(const std::string& key) const {
        if (type_ != Type::Object) return nullptr;
        const auto it = objectValue_.find(key);
        return it == objectValue_.end() ? nullptr : &it->second;
    }

private:
    Type type_;
    bool boolValue_ = false;
    long long intValue_ = 0;
    std::string stringValue_;
    Array arrayValue_;
    Object objectValue_;
};

// 将 Unicode 码点按 UTF-8 编码追加到 out
void appendUtf8(std::string& out, unsigned int codePoint);

// 把普通字符串转义为带双引号的 JSON 字符串字面量
std::string jsonEscape(std::string_view text);

class JsonParser {
public:
    explicit JsonParser(std::string_view text);
    JsonValue parse();

private:
    static constexpr int kMaxDepth = 64;
    std::string_view text_;
    std::size_t pos_ = 0;
    int depth_ = 0;

    bool atEnd() const;
    char peek() const;
    [[noreturn]] void fail(const std::string& message) const;
    void skipWhitespace();
    void expect(char expected, const std::string& what);
    JsonValue parseValue();
    void parseLiteral(std::string_view literal);
    JsonValue parseObject();
    JsonValue parseArray();
    unsigned int parseHex4();
    std::string parseString();
    JsonValue parseNumber();
};
