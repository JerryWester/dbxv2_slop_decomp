#pragma once
#include <stdexcept>  // string classes without <string>, see docs/matching_idioms.md

// GUESS: all names.
namespace XG {
namespace Afx {

std::wstring AnsiToWide(const std::string& text);
std::string WideToAnsi(const std::wstring& text);
std::string WideToUtf8(const std::wstring& text);

// The path of the settings file: directory and file name, or without a file
// name the name of the program with ".ini". Empty without a directory.
void MakeProfilePath(std::string& out, const char* directory, const char* filename);

}  // namespace Afx
}  // namespace XG
