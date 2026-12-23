#include "Game/Menu/TextUtil.h"
#include "XG/Heap.h"
#include "Game/Battle/MobCharacterFiles.h"
#include "Game/Common/CharaParamFiles.h"
#include "Game/Common/Message/File.h"
#include <algorithm>
#include <string>

namespace XG { namespace Game { namespace Menu {
extern Battle::MobCharacterFiles* g_141568238;  // GUESS: the parameter files of the characters

inline int TextTables::MakeId(int first, int second, int third) { return (first * 1000 + second) * 1000 + third; }

inline const wchar_t* TextTables::Find(int kind, const int& id) const {
    const Table& table = m_tables20[kind];
    if (table.empty()) return nullptr;
    const auto it = std::lower_bound(table.begin(), table.end(), id,
                                     [](const Entry& entry, int value) { return entry.id < value; });
    if (it == table.end()) return nullptr;
    if (it->id != id) return nullptr;
    return it->text;
}

// GUESS: retail works the id out after the test for an empty table here and in FindNearest37,
// as if the search took the three numbers. cl does not expand such a function at every call.
const wchar_t* TextTables::Find37(int id) const { return Find(kKind37, MakeId(100, 0, id)); }

size_t TextTables::GetCount42() const { return m_tables20[kKind42].size(); }

const wchar_t* TextTables::Find61(int id, int detail) const {
    const int key = id * 100 + detail;
    for (Entry entry : m_tables20[kKind61]) {
        if (key == entry.id) return entry.text;
    }
    return nullptr;
}

const wchar_t* TextTables::Find62(int id) const {
    for (Entry entry : m_tables20[kKind62]) {
        if (id == entry.id) return entry.text;
    }
    return nullptr;
}

const wchar_t* TextTables::Find60(int id) const {
    for (Entry entry : m_tables20[kKind60]) {
        if (id == entry.id) return entry.text;
    }
    return nullptr;
}

const wchar_t* TextTables::FindNearest37(int first, int second, int third) const {
    if (const wchar_t* text = Find(kKind37, MakeId(first, second, third))) return text;
    if (const wchar_t* text = Find(kKind37, MakeId(first, second, 999))) return text;
    if (const wchar_t* text = Find(kKind37, MakeId(first, 999, 999))) return text;
    return Find(kKind37, MakeId(999, 999, 999));
}

const wchar_t* TextTables::FindDefault37() const {
    if (const wchar_t* text = Find(kKind37, MakeId(998, 0, 0))) return text;
    return Find(kKind37, MakeId(999, 999, 999));
}

const wchar_t* TextTables::GetCharaName(int chara, int costume) const {
    const wchar_t* name = Find(kCharaNames, chara * 1000 + costume);
    if (costume && !name) name = Find(kCharaNames, chara * 1000);
    std::string code("");
    if (const Common::CharaModelSpecFile* file =
            reinterpret_cast<const Common::CharaModelSpecFile*>(g_141568238->GetFile(0))) {
        if (const Common::CharaModelSpec* spec = Common::FindCharaModelSpec(file, chara)) code = spec->m_code;
    }
    // Members of the time patrol, one for each race and sex.
    if (code == "TG1") {
        name = L"\u30bf\u30a4\u30e0\u30d1\u30c8\u30ed\u30fc\u30eb\u968a\u54e1SYM";
    } else if (code == "TG2") {
        name = L"\u30bf\u30a4\u30e0\u30d1\u30c8\u30ed\u30fc\u30eb\u968a\u54e1SYF";
    } else if (code == "TG3") {
        name = L"\u30bf\u30a4\u30e0\u30d1\u30c8\u30ed\u30fc\u30eb\u968a\u54e1NAM";
    } else if (code == "TG4") {
        name = L"\u30bf\u30a4\u30e0\u30d1\u30c8\u30ed\u30fc\u30eb\u968a\u54e1MAM";
    } else if (code == "TG5") {
        name = L"\u30bf\u30a4\u30e0\u30d1\u30c8\u30ed\u30fc\u30eb\u968a\u54e1MAF";
    }
    return name ? name : L"Unknown Character";
}

const wchar_t* TextTables::GetCharaNameByKey(const wchar_t* key) const {
    const Common::Message::MsgData* data = static_cast<const Common::Message::MsgData*>(
        Battle::GetLoadedCharacterFile(&m_files00, kFileCharaNames));
    if (!data) return L"";
    const unsigned int index = Common::Message::MsgData::FindEntryW(data, key);
    if (index == -1) return L"Unknown Character";
    return static_cast<const wchar_t*>(Common::Message::MsgData::GetText(data, index, 0));
}

const wchar_t* TextTables::GetChatLogNameByKey(const wchar_t* key) const {
    const Common::Message::MsgData* data = static_cast<const Common::Message::MsgData*>(
        Battle::GetLoadedCharacterFile(&m_files00, kFileChatLogNames));
    if (!data) return L"";
    const unsigned int index = Common::Message::MsgData::FindEntryW(data, key);
    if (index == -1) return L"Unknown Chat LogName";
    return static_cast<const wchar_t*>(Common::Message::MsgData::GetText(data, index, 0));
}
}}}  // namespace XG::Game::Menu
