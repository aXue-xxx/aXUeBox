// PetCommon.cpp —— 公共常量、异常类型与基础工具函数实现

#include "PetCommon.h"

#include <algorithm>
#include <string>
#include <system_error>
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

// ---------------------------------------------------------------------------
// 基础工具
// ---------------------------------------------------------------------------

int clampInt(int value, int low, int high) {
    return std::max(low, std::min(high, value));
}

bool isAsciiSpace(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

bool isAsciiDigit(char c) {
    return c >= '0' && c <= '9';
}

std::string toLowerAscii(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return text;
}

std::string trimCopy(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && isAsciiSpace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    while (end > begin && isAsciiSpace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(begin, end - begin);
}

// 去掉首尾空白，并把内部连续空白折叠成一个空格
std::string normalizeName(const std::string& raw) {
    std::string out;
    bool pendingSpace = false;
    for (unsigned char c : raw) {
        if (isAsciiSpace(c)) {
            if (!out.empty()) {
                pendingSpace = true;
            }
            continue;
        }
        if (pendingSpace) {
            out.push_back(' ');
            pendingSpace = false;
        }
        out.push_back(static_cast<char>(c));
    }
    return out;
}

bool isValidUtf8(std::string_view text) {
    std::size_t i = 0;
    const std::size_t n = text.size();
    while (i < n) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (c <= 0x7F) {
            ++i;
            continue;
        }
        std::size_t extra = 0;
        unsigned int cp = 0;
        if ((c & 0xE0) == 0xC0) {
            extra = 1;
            cp = c & 0x1F;
        } else if ((c & 0xF0) == 0xE0) {
            extra = 2;
            cp = c & 0x0F;
        } else if ((c & 0xF8) == 0xF0) {
            extra = 3;
            cp = c & 0x07;
        } else {
            return false;
        }
        if (i + extra >= n) {
            return false;
        }
        for (std::size_t k = 1; k <= extra; ++k) {
            const unsigned char next = static_cast<unsigned char>(text[i + k]);
            if ((next & 0xC0) != 0x80) {
                return false;
            }
            cp = (cp << 6) | (next & 0x3F);
        }
        if (extra == 1 && cp < 0x80) return false;        // 过长编码
        if (extra == 2 && cp < 0x800) return false;
        if (extra == 3 && cp < 0x10000) return false;
        if (cp > 0x10FFFF) return false;
        if (cp >= 0xD800 && cp <= 0xDFFF) return false;   // 代理项不合法
        i += extra + 1;
    }
    return true;
}

std::size_t utf8CodePointCount(std::string_view text) {
    std::size_t count = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

std::string validateName(const std::string& raw) {
    if (!isValidUtf8(raw)) {
        throw PetError("名字不是合法的 UTF-8 文本");
    }
    std::string cleaned = normalizeName(raw);
    if (cleaned.empty()) {
        throw PetError("名字不能为空");
    }
    const std::size_t length = utf8CodePointCount(cleaned);
    if (length > static_cast<std::size_t>(kMaxNameLength)) {
        throw PetError("名字最多 " + std::to_string(kMaxNameLength) + " 个字符，当前为 " +
                       std::to_string(length) + " 个");
    }
    return cleaned;
}

std::string joinStrings(const std::vector<std::string>& parts, const std::string& separator) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i != 0) {
            out += separator;
        }
        out += parts[i];
    }
    return out;
}

std::string displayPath(const std::filesystem::path& path) {
    std::error_code ec;
    const std::filesystem::path absolute = std::filesystem::absolute(path, ec);
    if (ec) {
        return path.string();
    }
    return absolute.lexically_normal().string();
}

#ifdef _WIN32
void setupConsoleUtf8() {
    // 让 Windows 控制台以 UTF-8 读取输入、输出中文，避免 GBK/UTF-8 混用乱码
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

// Windows 的 main(argc, argv) 中 argv 使用系统 ANSI 代码页（如简体中文为 GBK），
// 这里统一转成 UTF-8，保证 --name 等中文参数可用。
std::string argumentToUtf8(const char* argument) {
    if (argument == nullptr) {
        return {};
    }
    const std::string raw(argument);
    if (raw.empty()) {
        return raw;
    }
    const int wideLength =
        MultiByteToWideChar(CP_ACP, 0, raw.data(), static_cast<int>(raw.size()), nullptr, 0);
    if (wideLength <= 0) {
        return raw;
    }
    std::wstring wide(static_cast<std::size_t>(wideLength), L'\0');
    MultiByteToWideChar(CP_ACP, 0, raw.data(), static_cast<int>(raw.size()), &wide[0], wideLength);
    const int utf8Length = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLength, nullptr, 0,
                                               nullptr, nullptr);
    if (utf8Length <= 0) {
        return raw;
    }
    std::string utf8(static_cast<std::size_t>(utf8Length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLength, &utf8[0], utf8Length, nullptr, nullptr);
    return utf8;
}

std::filesystem::path pathFromUtf8(const std::string& text) {
#if defined(__cpp_char8_t)
    const std::u8string utf8(reinterpret_cast<const char8_t*>(text.data()), text.size());
    return std::filesystem::path(utf8);
#else
    return std::filesystem::u8path(text);
#endif
}
#else
std::string argumentToUtf8(const char* argument) {
    return argument == nullptr ? std::string() : std::string(argument);
}

std::filesystem::path pathFromUtf8(const std::string& text) {
    return std::filesystem::path(text);
}
#endif
