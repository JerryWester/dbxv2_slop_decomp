#include "XG/Heap.h"
#include "Game/TtlMessageData.h"

#include "Game/Common/Message/File.h"

namespace XG {
namespace Game {

using Common::Message::MsgData;

TtlMessageData::TtlMessageData() : m_files(kFileCount), m_unk028() {}

const char* TtlMessageData::GetTextA(int file, const char* name) {
    const MsgData* data = static_cast<const MsgData*>(Battle::GetLoadedCharacterFile(&m_files, file));
    if (data == nullptr) return nullptr;
    unsigned int index = MsgData::FindEntryA(data, name);
    if (index == static_cast<unsigned int>(-1)) return nullptr;
    if (MsgData::GetCount(data) == 0) return nullptr;
    return static_cast<const char*>(MsgData::GetText(data, index, 0));
}

const wchar_t* TtlMessageData::GetTextW(int file, const wchar_t* name) {
    const wchar_t* found = nullptr;
    if (const MsgData* data = static_cast<const MsgData*>(Battle::GetLoadedCharacterFile(&m_files, file))) {
        unsigned int index = MsgData::FindEntryW(data, name);
        if (index != static_cast<unsigned int>(-1) && MsgData::GetCount(data) != 0) {
            found = static_cast<const wchar_t*>(MsgData::GetText(data, index, 0));
        }
    }
    return found;
}

void TtlMessageData::GetLines(int file, const wchar_t* name, std::vector<std::wstring>& lines) {
    std::wstring separator(L"\n");
    std::wstring text(GetTextW(file, name));
    lines.clear();
    size_t start = 0;
    while (start < std::wstring::npos) {
        size_t end = text.find(separator, start);
        if (end == std::wstring::npos) {
            std::wstring line = text.substr(start);
            lines.push_back(line);
            break;
        }
        size_t length = end - start;
        std::wstring line = text.substr(start, length);
        lines.push_back(line);
        start = end + separator.size();
    }
}

}  // namespace Game
}  // namespace XG
