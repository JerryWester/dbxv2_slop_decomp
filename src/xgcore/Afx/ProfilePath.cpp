#include "Afx/ProfilePath.h"
#include <stdlib.h>
#include <string.h>
#include <windows.h>

namespace XG {
namespace Afx {

std::wstring AnsiToWide(const std::string& text) {
    int length = MultiByteToWideChar(CP_ACP, 0, text.c_str(), -1, nullptr, 0) - 1;
    std::wstring wide(length, L'\0');
    MultiByteToWideChar(CP_ACP, 0, text.c_str(), -1, &wide[0], length);
    return wide;
}

std::string WideToAnsi(const std::wstring& text) {
    int length = WideCharToMultiByte(CP_ACP, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr) - 1;
    std::string narrow(length, '\0');
    WideCharToMultiByte(CP_ACP, 0, text.c_str(), -1, &narrow[0], length, nullptr, nullptr);
    return narrow;
}

std::string WideToUtf8(const std::wstring& text) {
    int length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr) - 1;
    std::string narrow(length, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, &narrow[0], length, nullptr, nullptr);
    return narrow;
}

void MakeProfilePath(std::string& out, const char* directory, const char* filename) {
    out.clear();
    if (directory && strlen(directory)) {
        out += directory;
        if (filename && strlen(filename)) {
            out += filename;
        } else {
            wchar_t path[MAX_PATH];
            wchar_t name[_MAX_FNAME];
            GetModuleFileNameW(nullptr, path, MAX_PATH);
            _wsplitpath(path, nullptr, nullptr, name, nullptr);
            std::string program = WideToUtf8(name);
            out += program;
            out += ".ini";
        }
    }
}

}  // namespace Afx
}  // namespace XG
