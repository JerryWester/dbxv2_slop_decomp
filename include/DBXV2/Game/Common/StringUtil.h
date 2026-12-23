#pragma once

#include <stdexcept>  // std::string without <string>, see docs/matching_idioms.md

namespace XG {
namespace Game {
namespace Common {

// Text helpers of the game code. GUESS: names, namespace and file. Narrow text is UTF-8.

// The result has room for the whole text.
std::wstring Utf8ToWide(const std::string& text);  // 0x1402aad60
std::string WideToUtf8(const std::wstring& text);  // 0x1402ab680

// `size` units of `src`, or all up to its end for 0. Return the length without the closing zero; a
// null `dst` only measures.
int Utf8ToWide(wchar_t* dst, unsigned int count, const char* src, unsigned int size);  // 0x1402aaf50
int WideToUtf8(char* dst, unsigned int count, const wchar_t* src, unsigned int size);  // 0x1402ab850

// Replaces < > & " ' by their entities, so that a text with markup shows them.
std::string EscapeMarkup(const char* text);      // 0x1402ab010
std::wstring EscapeMarkup(const wchar_t* text);  // 0x1402ab100

// Copies cut the text to fit; the closing zero is always there.
void CopyString(char* dst, unsigned int count, const char* src);        // 0x1402ab2e0
void CopyString(wchar_t* dst, unsigned int count, const wchar_t* src);  // 0x1402ab350

// Print into a buffer, cut to fit. Return the length of the text.
unsigned int FormatString(char* dst, unsigned int count, const char* format, ...);        // 0x1402ab540
unsigned int FormatString(wchar_t* dst, unsigned int count, const wchar_t* format, ...);  // 0x1402ab5d0

// Knows only %ls and %%; every other text is copied as it is.
unsigned int FormatStringArguments(wchar_t* dst, unsigned int count, const wchar_t* format, ...);  // 0x1402ab3c0

}  // namespace Common
}  // namespace Game
}  // namespace XG
