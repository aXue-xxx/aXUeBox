// Json.cpp —— 极简 JSON 解析器与字符串转义实现

#include "Json.h"

#include <algorithm>
#include <cstdio>
#include <limits>
#include <utility>

void appendUtf8(std::string& out, unsigned int codePoint) {
    if (codePoint <= 0x7F) {
        out.push_back(static_cast<char>(codePoint));
    } else if (codePoint <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    } else if (codePoint <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (codePoint >> 12)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (codePoint >> 18)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    }
}

JsonParser::JsonParser(std::string_view text) : text_(text) {}

JsonValue JsonParser::parse() {
    skipWhitespace();
    JsonValue value = parseValue();
    skipWhitespace();
    if (pos_ != text_.size()) {
        fail("JSON 末尾存在多余内容");
    }
    return value;
}

bool JsonParser::atEnd() const { return pos_ >= text_.size(); }


char JsonParser::peek() const { return atEnd() ? '\0' : text_[pos_]; }

[[noreturn]] void JsonParser::fail(const std::string& message) const {
    std::size_t line = 1;
    std::size_t column = 1;
    const std::size_t upto = std::min(pos_, text_.size());
    for (std::size_t i = 0; i < upto; ++i) {
        if (text_[i] == '\n') {
            ++line;
            column = 1;
        } else {
            ++column;
        }
    }
    throw JsonError("第 " + std::to_string(line) + " 行第 " + std::to_string(column) +
                    " 列：" + message);
}

void JsonParser::skipWhitespace() {
    while (!atEnd()) {
        const char c = text_[pos_];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            ++pos_;
        } else {
            break;
        }
    }
}

void JsonParser::expect(char expected, const std::string& what) {
    if (atEnd() || text_[pos_] != expected) {
        fail("期望" + what);
    }
    ++pos_;
}

JsonValue JsonParser::parseValue() {
    if (atEnd()) {
        fail("意外的输入结束，期望一个 JSON 值");
    }
    const char c = text_[pos_];
    switch (c) {
        case '{': return parseObject();
        case '[': return parseArray();
        case '"': return JsonValue(parseString());
        case 't': parseLiteral("true"); return JsonValue(true);
        case 'f': parseLiteral("false"); return JsonValue(false);
        case 'n': parseLiteral("null"); return JsonValue(nullptr);
        default:
            if (c == '-' || isAsciiDigit(c)) {
                return parseNumber();
            }
            fail("无法识别的 JSON 值起始字符");
    }
}

void JsonParser::parseLiteral(std::string_view literal) {
    if (text_.substr(pos_, literal.size()) != literal) {
        fail("无效的字面量");
    }
    pos_ += literal.size();
}

JsonValue JsonParser::parseObject() {
    expect('{', "左花括号 '{'");
    if (++depth_ > kMaxDepth) {
        fail("JSON 嵌套层数超过上限");
    }
    JsonValue::Object object;
    skipWhitespace();
    if (peek() == '}') {
        ++pos_;
        --depth_;
        return JsonValue::object(std::move(object));
    }
    while (true) {
        skipWhitespace();
        if (peek() != '"') {
            fail("对象的键必须是字符串");
        }
        std::string key = parseString();
        skipWhitespace();
        expect(':', "冒号 ':'");
        skipWhitespace();
        JsonValue value = parseValue();
        if (!object.emplace(std::move(key), std::move(value)).second) {
            fail("对象中存在重复的键");
        }
        skipWhitespace();
        const char c = peek();
        if (c == ',') {
            ++pos_;
            continue;
        }
        if (c == '}') {
            ++pos_;
            break;
        }
        fail("对象中缺少 ',' 或 '}'");
    }
    --depth_;
    return JsonValue::object(std::move(object));
}

JsonValue JsonParser::parseArray() {
    expect('[', "左方括号 '['");
    if (++depth_ > kMaxDepth) {
        fail("JSON 嵌套层数超过上限");
    }
    JsonValue::Array array;
    skipWhitespace();
    if (peek() == ']') {
        ++pos_;
        --depth_;
        return JsonValue::array(std::move(array));
    }
    while (true) {
        skipWhitespace();
        array.push_back(parseValue());
        skipWhitespace();
        const char c = peek();
        if (c == ',') {
            ++pos_;
            continue;
        }
        if (c == ']') {
            ++pos_;
            break;
        }
        fail("数组中缺少 ',' 或 ']'");
    }
    --depth_;
    return JsonValue::array(std::move(array));
}

unsigned int JsonParser::parseHex4() {
    if (pos_ + 4 > text_.size()) {
        fail("\\u 转义不完整");
    }
    unsigned int value = 0;
    for (int i = 0; i < 4; ++i) {
        const char c = text_[pos_++];
        value <<= 4;
        if (c >= '0' && c <= '9') {
            value += static_cast<unsigned int>(c - '0');
        } else if (c >= 'a' && c <= 'f') {
            value += 10U + static_cast<unsigned int>(c - 'a');
        } else if (c >= 'A' && c <= 'F') {
            value += 10U + static_cast<unsigned int>(c - 'A');
        } else {
            fail("\\u 后面必须是 4 位十六进制数");
        }
    }
    return value;
}

std::string JsonParser::parseString() {
    expect('"', "双引号 '\"'");
    std::string out;
    while (!atEnd()) {
        const unsigned char c = static_cast<unsigned char>(text_[pos_++]);
        if (c == '"') {
            if (!isValidUtf8(out)) {
                fail("字符串包含非法的 UTF-8 字节");
            }
            return out;
        }
        if (c == '\\') {
            if (atEnd()) {
                fail("字符串转义不完整");
            }
            const char esc = text_[pos_++];
            switch (esc) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    unsigned int codePoint = parseHex4();
                    if (codePoint >= 0xD800 && codePoint <= 0xDBFF) {
                        if (pos_ + 2 > text_.size() || text_[pos_] != '\\' ||
                            text_[pos_ + 1] != 'u') {
                            fail("高代理项后缺少 \\u 低代理项");
                        }
                        pos_ += 2;
                        const unsigned int low = parseHex4();
                        if (low < 0xDC00 || low > 0xDFFF) {
                            fail("无效的 UTF-16 低代理项");
                        }
                        codePoint = 0x10000U + ((codePoint - 0xD800U) << 10) +
                                    (low - 0xDC00U);
                    } else if (codePoint >= 0xDC00 && codePoint <= 0xDFFF) {
                        fail("孤立的 UTF-16 低代理项");
                    }
                    appendUtf8(out, codePoint);
                    break;
                }
                default:
                    fail("未知的转义字符");
            }
        } else if (c < 0x20) {
            fail("字符串中包含未转义的控制字符");
        } else {
            out.push_back(static_cast<char>(c));
        }
    }
    fail("字符串缺少结束引号");
}

JsonValue JsonParser::parseNumber() {
    bool negative = false;
    if (peek() == '-') {
        negative = true;
        ++pos_;
    }
    if (atEnd() || !isAsciiDigit(text_[pos_])) {
        fail("无效的数字");
    }
    const unsigned long long maxPositive =
        static_cast<unsigned long long>(std::numeric_limits<long long>::max());
    const unsigned long long limit =
        negative ? maxPositive + 1ULL : maxPositive;
    unsigned long long value = 0;
    if (text_[pos_] == '0') {
        ++pos_;
        if (!atEnd() && isAsciiDigit(text_[pos_])) {
            fail("数字不能有前导零");
        }
    } else {
        while (!atEnd() && isAsciiDigit(text_[pos_])) {
            const unsigned int digit = static_cast<unsigned int>(text_[pos_] - '0');
            if (value > (limit - digit) / 10ULL) {
                fail("整数超出支持范围");
            }
            value = value * 10ULL + digit;
            ++pos_;
        }
    }
    if (!atEnd() && (text_[pos_] == '.' || text_[pos_] == 'e' || text_[pos_] == 'E')) {
        fail("只支持整数，不支持小数或指数");
    }
    long long result = 0;
    if (negative) {
        result = (value == limit) ? std::numeric_limits<long long>::min()
                                  : -static_cast<long long>(value);
    } else {
        result = static_cast<long long>(value);
    }
    return JsonValue(result);
}

std::string jsonEscape(std::string_view text) {
    std::string out = "\"";
    for (unsigned char c : text) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buffer[8];
                    std::snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned int>(c));
                    out += buffer;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    out += "\"";
    return out;
}
