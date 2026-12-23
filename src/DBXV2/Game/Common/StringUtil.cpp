// Text helpers: UTF-8 conversion, entities, copies and prints with a limit.
#include "Game/Common/StringUtil.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include "XG/Heap.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace std {
extern template void basic_string<char>::push_back(char);                                   // 0x1402749d0
extern template void basic_string<wchar_t>::push_back(wchar_t);                             // 0x1402ab920
}

namespace XG {
namespace Game {
namespace Common {

namespace {
// A null `dst` only measures. Both lengths include the closing zero.
inline int ConvertUtf8(wchar_t* dst, unsigned int count, const char* src) {
    if (!dst) count = 0;
    return MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, count);
}

inline int ConvertWide(char* dst, unsigned int count, const wchar_t* src) {
    if (!dst) count = 0;
    return WideCharToMultiByte(CP_UTF8, 0, src, -1, dst, count, nullptr, nullptr);
}
}  // namespace

std::wstring Utf8ToWide(const std::string& text) {
    const unsigned int count = ConvertUtf8(nullptr, 0, text.c_str());
    wchar_t* buffer = new (nullptr, -1, nullptr) wchar_t[count];
    ConvertUtf8(buffer, count, text.c_str());
    std::wstring result(buffer);
    delete[] buffer;
    return result;
}

int Utf8ToWide(wchar_t* dst, unsigned int count, const char* src, unsigned int size) {
    char* copy = nullptr;
    if (size) {
        copy = static_cast<char*>(HeapAlloc(nullptr, -1, nullptr, size + 1, 16));
        memcpy(copy, src, size);
        copy[size] = 0;
        src = copy;
    }
    const int length = MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, dst ? count : 0);
    if (copy) HeapFree(copy);
    return length - 1;
}

std::string EscapeMarkup(const char* text) {
    std::string result;
    for (; *text; ++text) {
        if (*text == '<') result += "&lt;";
        else if (*text == '>') result += "&gt;";
        else if (*text == '&') result += "&amp;";
        else if (*text == '"') result += "&quot;";
        else if (*text == '\'') result += "&apos;";
        else result.push_back(*text);
    }
    return result;
}

std::wstring EscapeMarkup(const wchar_t* text) {
    std::wstring result;
    for (; *text; ++text) {
        if (*text == L'<') result += L"&lt;";
        else if (*text == L'>') result += L"&gt;";
        else if (*text == L'&') result += L"&amp;";
        else if (*text == L'"') result += L"&quot;";
        else if (*text == L'\'') result += L"&apos;";
        else result.push_back(*text);
    }
    return result;
}

void CopyString(char* dst, unsigned int count, const char* src) {
    if (!dst || !count) return;
    if (!src || !*src || count == 1) {
        *dst = 0;
        return;
    }
    size_t length = strlen(src);
    if (length >= count) length = count - 1;
    memcpy(dst, src, length);
    dst[length] = 0;
}

void CopyString(wchar_t* dst, unsigned int count, const wchar_t* src) {
    if (!dst || !count) return;
    if (!src || !*src || count == 1) {
        *dst = 0;
        return;
    }
    size_t length = wcslen(src);
    if (length >= count) length = count - 1;
    memcpy(dst, src, length * sizeof(wchar_t));
    dst[length] = 0;
}

unsigned int FormatStringArguments(wchar_t* dst, unsigned int count, const wchar_t* format, ...) {
    if (!dst || !count) return 0;
    va_list args;
    va_start(args, format);
    size_t n = 0;
    for (size_t i = 0; i < wcslen(format); ++i) {
        if (format[i] == L'%') {
            const wchar_t next = format[i + 1];
            if (next == L'l' && format[i + 2] == L's') {
                const wchar_t* text = va_arg(args, const wchar_t*);
                const size_t length = wcslen(text);
                for (size_t k = 0; k < length; ++k) {
                    dst[n++] = text[k];
                    if (n >= count) break;
                }
                i += 2;
            } else {
                dst[n++] = L'%';
                if (next == L'%') {
                    ++i;
                    dst[n++] = format[i];  // may pass the end of the buffer by one
                }
            }
        } else {
            dst[n++] = format[i];
        }
        if (n >= count) {
            n = count - 1;
            break;
        }
    }
    va_end(args);
    dst[n] = 0;
    return static_cast<unsigned int>(n);
}

unsigned int FormatString(char* dst, unsigned int count, const char* format, ...) {
    if (!dst || !count) return 0;
    va_list args;
    va_start(args, format);
    const int length = vsnprintf(dst, count, format, args);
    va_end(args);
    if (length < 0) {
        *dst = 0;
        return 0;
    }
    if (static_cast<unsigned int>(length) >= count) return count - 1;
    return length;
}

unsigned int FormatString(wchar_t* dst, unsigned int count, const wchar_t* format, ...) {
    if (!dst || !count) return 0;
    va_list args;
    va_start(args, format);
    const int length = _vsnwprintf(dst, count - 1, format, args);
    va_end(args);
    if (length < 0) {
        dst[count - 1] = 0;
        return count - 1;
    }
    if (static_cast<unsigned int>(length) == count - 1) dst[count - 1] = 0;
    return length;
}

std::string WideToUtf8(const std::wstring& text) {
    const unsigned int count = ConvertWide(nullptr, 0, text.c_str());
    char* buffer = new (nullptr, -1, nullptr) char[count];
    ConvertWide(buffer, count, text.c_str());
    std::string result(buffer);
    delete[] buffer;
    return result;
}

int WideToUtf8(char* dst, unsigned int count, const wchar_t* src, unsigned int size) {
    wchar_t* copy = nullptr;
    if (size) {
        copy = static_cast<wchar_t*>(HeapAlloc(nullptr, -1, nullptr, (size + 1) * sizeof(wchar_t), 16));
        memcpy(copy, src, size * sizeof(wchar_t));
        copy[size] = 0;
        src = copy;
    }
    const int length = WideCharToMultiByte(CP_UTF8, 0, src, -1, dst, dst ? count : 0, nullptr, nullptr);
    if (copy) HeapFree(copy);
    return length - 1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
