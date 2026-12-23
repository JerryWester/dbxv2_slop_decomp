#include "XG/Heap.h"
#include "Game/Menu/FesReceptionState.h"
#include <cstring>
#include <stdlib.h>
#include "Eva/EmShader.h"
#include "Eva/EmTextureContainer.h"
#include "Game/Battle/MobCharacterFiles.h"
#include "Game/Common/CharaParamFiles.h"
#include "Game/Common/StringUtil.h"
#include "XG/COggyTextureSubstitution.h"
#include "XG/OggyManager.h"

// Original out-of-line public vector destructor visits 0x28-byte records
// through their shared leading-string cleanup provider.
namespace std {
extern template vector<XG::Game::Menu::FesTextureRecord>::~vector();
extern template basic_string<char>& basic_string<char>::assign(const char*);  // 0x1400bcc50
extern template void _Default_allocator_traits<allocator<XG::Game::Menu::FesTextureRecord>>::construct(
    allocator<XG::Game::Menu::FesTextureRecord>&, XG::Game::Menu::FesTextureRecord* const,
    const XG::Game::Menu::FesTextureRecord&);  // 0x14068c650
}

namespace XG { namespace Game {
namespace Common {
// Stage table, 73 entries; only the first member, the name, is read here.
struct StageName {
    const char* name;
    unsigned char unknown08[0x20];
};
extern const StageName g_140fa74b8[];
}
namespace Menu {
extern const int g_fes_texture_file_indices[][2];
extern const char* const g_fes_texture_paths[];
extern const wchar_t* const g_fes_texture_names[];  // 0x1414c02b0, the start of each name
extern int g_fes_texture_number;                    // 0x14158d004, new for each picture of a figure
std::wstring sub_140518200(int value);              // the number as text
// External formatting helper for the observed 256-byte local buffer.
void sub_140032a20(char* output, const char* format, ...);
const char* sub_1402b9940();
const char* sub_1406768b0(int value);
int sub_1402b9920();

namespace {
// The three letters of a character, null when it has no entry.
inline const char* FindCode(const Common::CharaModelSpecFile* file, int chara) {
    if (file != nullptr) {
        const int num = file->m_num;
        const Common::CharaModelSpec* specs = file->GetSpecs();
        if (specs != nullptr) {
            for (int i = 0; num > i; ++i) {
                const Common::CharaModelSpec* spec = &specs[i];
                if (spec->m_chara == chara) return spec->m_code;
            }
        }
    }
    return nullptr;
}
}

FesReceptionState::FesReceptionState()
    : m_files00(2), m_registered20(0), m_texture_set24(35), m_kind28(35),
      m_count58(0) {
    std::memset(m_textures30, 0, sizeof(m_textures30));
}

void FesReceptionState::Release() {
    if (m_registered20 != 0) {
        sub_140790710()->GetTextureSet(m_texture_set24)->SetCount(0);
    }
    for (auto& entry : m_resources60) {
        auto* cursor = entry.second.data();
        for (std::size_t remaining = 2; remaining != 0; --remaining, ++cursor) {
            auto& resource = *cursor;
            if (resource != nullptr) {
                resource->Release();
                resource = nullptr;
            }
        }
    }
    m_resources60.clear();
    auto* cursor = m_textures30;
    for (std::size_t remaining = 2; remaining != 0; --remaining, ++cursor) {
        auto& handle = *cursor;
        if (handle != nullptr) {
            handle->Uninstantiate();
            handle = nullptr;
        }
    }
    Battle::ReleaseCharacterFiles(&m_files00);
}

FesReceptionState::~FesReceptionState() {
    Release();
}

void FesReceptionState::RequestTextures(int kind, int first, int second) {
    if ((kind & ~4) == 0 || m_registered20 != 0) return;

    const int* indices = g_fes_texture_file_indices[kind];
    for (int index = 0; index < 2; ++index) {
        int file_index = indices[index];
        if (file_index == -1) continue;
        const char* path = g_fes_texture_paths[file_index];
        if (path == nullptr) continue;

        char formatted[256];
        switch (kind) {
        case 6:
            sub_140032a20(formatted, path, first, sub_1402b9940());
            Battle::SetCharacterFile(&m_files00, index, formatted, 1, 0x80);
            break;
        case 10:
        case 11:
            sub_140032a20(formatted, path, first);
            Battle::SetCharacterFile(&m_files00, index, formatted, 1, 0x80);
            break;
        case 12:
        case 13:
            sub_140032a20(formatted, path, index != 0 ? second : first);
            Battle::SetCharacterFile(&m_files00, index, formatted, 1, 0x80);
            break;
        case 24:
            sub_140032a20(formatted, path, sub_1402b9940());
            Battle::SetCharacterFile(&m_files00, index, formatted, 1, 0x80);
            break;
        case 25:
        case 26:
        case 27:
        case 28:
        case 33:
            sub_140032a20(formatted, path, sub_1406768b0(first));
            Battle::SetCharacterFile(&m_files00, index, formatted, 1, 0x80);
            break;
        case 34:
            if (index != 0) continue;
            sub_140032a20(formatted, path, sub_1402b9920() != 0 ? "en" : "ja");
            Battle::SetCharacterFile(&m_files00, 0, formatted, 1, 0x80);
            break;
        default:
            Battle::SetCharacterFile(&m_files00, index, path, 1, 0x80);
            break;
        }
    }
    Battle::RequestCharacterFiles(&m_files00);
    m_kind28 = kind;
}

void FesReceptionState::RequestTextures(int kind, int id) {
    char formatted[256];
    if (kind == 12) {
        sub_140032a20(formatted, g_fes_texture_paths[9], id);
        Battle::SetCharacterFile(&m_files00, 0, formatted, 1, 0x80);
    } else if (kind == 13) {
        sub_140032a20(formatted, g_fes_texture_paths[10], id);
        Battle::SetCharacterFile(&m_files00, 0, formatted, 1, 0x80);
    } else if (kind == 34 && m_textures30[1] == nullptr) {
        const char* path = g_fes_texture_paths[28];
        if (path == nullptr) return;
        sub_140032a20(formatted, path, sub_1402b9920() != 0 ? "en" : "ja");
        Battle::SetCharacterFile(&m_files00, 1, formatted, 1, 0x80);
    }
    Battle::RequestCharacterFiles(&m_files00);
}

void FesReceptionState::Register(int kind, const wchar_t* format) {
    if (m_registered20) return;
    int count = 0;
    for (int i = 0; i < 2; ++i) {
        if (g_fes_texture_file_indices[kind][i] == -1) continue;
        if (m_textures30[i] == nullptr) {
            const void* data = Battle::GetLoadedCharacterFile(&m_files00, i);
            if (data == nullptr) {
                if (kind == 34) break;
                return;
            }
            Eva::EmTextureContainer* textures =
                Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
            textures->Create(data, 3, 0);
            m_textures30[i] = textures;
        }
        count += m_textures30[i]->GetSize();
    }
    if (kind == 12 || kind == 13) ++count;
    OggyTextureSubstitution* set = sub_140790710()->GetTextureSet(kind);
    set->SetCount(count);
    int index = 0;
    for (int i = 0; i < 2; ++i) {
        Eva::EmTextureContainer* textures = m_textures30[i];
        if (textures == nullptr) continue;
        const Eva::EMB_HEADER* header =
            static_cast<const Eva::EMB_HEADER*>(Battle::GetLoadedCharacterFile(&m_files00, i));
        if (header == nullptr) continue;
        const int file = g_fes_texture_file_indices[kind][i];
        if (file == -1) continue;
        for (int j = 0; textures->GetSize() > j; ++j) {
            std::wstring name(g_fes_texture_names[file]);
            wchar_t text[32] = {};
            std::string entry(header->GetName(j));
            m_count58 = header->count;
            if (file == 0) {
                // Pictures of characters: the three letters of the character.
                Common::Utf8ToWide(text, 32, entry.c_str(), 3);
                name += text;
                int number = 0;
                for (unsigned int k = 0; m_records40.size() > k; ++k) {
                    FesTextureRecord& record = m_records40[k];
                    if (record.text == text) {
                        number = record.count++;
                        break;
                    }
                }
                if (number <= 0) {
                    FesTextureRecord record;
                    record.text = text;
                    record.count = 1;
                    m_records40.push_back(record);
                }
                wchar_t digits[8];
                Common::FormatString(digits, 8, L"%d", number);
                name += digits;
            } else if (file == 9 || file == 10) {
                wchar_t digits[8];
                Common::FormatString(digits, 8, L"%d", ++g_fes_texture_number);
                name += digits;
            } else if (file == 24 || file == 25) {
                wchar_t digits[8];
                Common::FormatString(digits, 8, format, j);
                name += digits;
            } else {
                Common::Utf8ToWide(text, 32, entry.c_str(), static_cast<unsigned int>(entry.size()));
                name += text;
                const size_t dot = name.rfind(L".", name.size());
                if (dot != std::wstring::npos) name = name.substr(0, dot);
            }
            Eva::EmTexture* texture = textures->GetTexture(j);
            unsigned int width = 0;
            unsigned int height = 0;
            texture->GetPixelSize(&width, &height);
            set->SetTexture(index, name.c_str(), texture->GetRawTexture(), width, height);
            ++index;
        }
    }
    Battle::ReleaseCharacterFiles(&m_files00);
    m_registered20 = 1;
    m_texture_set24 = kind;
}

void FesReceptionState::AddTextures(int kind) {
    int count = 0;
    int added[2] = {};
    for (int i = 0; i < 2; ++i) {
        if (g_fes_texture_file_indices[kind][i] == -1 || m_textures30[i] != nullptr) continue;
        const void* data = Battle::GetLoadedCharacterFile(&m_files00, i);
        if (data == nullptr) return;
        Eva::EmTextureContainer* textures =
            Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
        textures->Create(data, 3, 0);
        m_textures30[i] = textures;
        count += textures->GetSize();
        added[i] = 1;
    }
    OggyTextureSubstitution* set = sub_140790710()->GetTextureSet(kind);
    set->AddCount(count);
    int index = 0;
    for (int i = 0; i < 2; ++i) {
        Eva::EmTextureContainer* textures = m_textures30[i];
        if (textures == nullptr) continue;
        if (!added[i]) {
            index += textures->GetSize();
            continue;
        }
        const Eva::EMB_HEADER* header =
            static_cast<const Eva::EMB_HEADER*>(Battle::GetLoadedCharacterFile(&m_files00, i));
        if (header == nullptr) continue;
        const int file = g_fes_texture_file_indices[kind][i];
        if (file == -1) continue;
        for (int j = 0; textures->GetSize() > j; ++j) {
            std::wstring name(g_fes_texture_names[file]);
            wchar_t text[32] = {};
            std::string entry(header->GetName(j));
            m_count58 = header->count;
            Common::Utf8ToWide(text, 32, entry.c_str(), static_cast<unsigned int>(entry.size()));
            name += text;
            const size_t dot = name.rfind(L".", name.size());
            if (dot != std::wstring::npos) name = name.substr(0, dot);
            Eva::EmTexture* texture = textures->GetTexture(j);
            unsigned int width = 0;
            unsigned int height = 0;
            texture->GetPixelSize(&width, &height);
            set->SetTexture(index, name.c_str(), texture->GetRawTexture(), width, height);
            ++index;
        }
    }
    Battle::ReleaseCharacterFiles(&m_files00);
    m_registered20 = 1;
    m_texture_set24 = kind;
}

// The large picture of a figure takes the second place of the set.
void FesReceptionState::ReplaceFigure(int kind) {
    const void* data = Battle::GetLoadedCharacterFile(&m_files00, 0);
    if (data == nullptr) return;
    if (m_textures30[1] != nullptr) {
        m_textures30[1]->Uninstantiate();
        m_textures30[1] = nullptr;
    }
    Eva::EmTextureContainer* textures =
        Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
    textures->Create(data, 3, 0);
    m_textures30[1] = textures;
    OggyTextureSubstitution* set = sub_140790710()->GetTextureSet(kind);
    const Eva::EMB_HEADER* header =
        static_cast<const Eva::EMB_HEADER*>(Battle::GetLoadedCharacterFile(&m_files00, 0));
    if (header == nullptr) return;
    std::wstring name(kind == 12 ? g_fes_texture_names[9] : g_fes_texture_names[10]);
    {  // `entry` ends before `name`, in its own scope
        std::string entry(header->GetName(0));
        wchar_t digits[8];
        Common::FormatString(digits, 8, L"%d", ++g_fes_texture_number);
        name += digits;
        Eva::EmTexture* texture = textures->GetTexture(0);
        unsigned int width = 0;
        unsigned int height = 0;
        texture->GetPixelSize(&width, &height);
        set->SetTexture(1, name.c_str(), texture->GetRawTexture(), width, height);
        Battle::ReleaseCharacterFiles(&m_files00);
    }
}

Eva::EmTextureContainer* FesReceptionState::GetTextures(int kind, unsigned int index) {
    if (kind != m_kind28 || index >= 2) return nullptr;
    for (int i = 0; i < 2; ++i) {
        if (g_fes_texture_file_indices[kind][i] == -1 || m_textures30[i] != nullptr) continue;
        const void* data = Battle::GetLoadedCharacterFile(&m_files00, i);
        if (data == nullptr) return nullptr;
        Eva::EmTextureContainer* textures =
            Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
        textures->Create(data, 3, 0);
        m_textures30[i] = textures;
    }
    return m_textures30[index];
}

void FesReceptionState::GetTextureName(std::wstring* name, int name_kind, int id, const wchar_t* text, int number,
                                       const wchar_t* format) {
    switch (name_kind) {
    case 0: {
        std::string code("GOK", 3);
        const Common::CharaModelSpecFile* file =
            reinterpret_cast<const Common::CharaModelSpecFile*>(g_mob_files->GetFile(0));
        const char* found = FindCode(file, id);
        if (found != nullptr) code = found;
        wchar_t wide[8] = {};
        mbstowcs(wide, code.c_str(), code.size());
        *name = g_fes_texture_names[0];
        *name += wide;
        int count = 0;
        for (unsigned int i = 0; m_records40.size() > i; ++i) {
            const FesTextureRecord& record = m_records40[i];
            if (record.text == wide) {
                count = record.count;
                break;
            }
        }
        wchar_t digits[8];
        Common::FormatString(digits, 8, L"%d", count > number ? number : 0);
        *name += digits;
        break;
    }
    case 1:
    case 2:
    case 3:
        *name = g_fes_texture_names[name_kind];
        if (static_cast<unsigned int>(id) <= 72) {
            std::string code("BFpln", 5);
            const char* found = Common::g_140fa74b8[id].name;
            if (found != nullptr) code = found;
            wchar_t wide[8] = {};
            mbstowcs(wide, code.c_str(), code.size());
            *name += wide;
        } else if (text != nullptr) {
            *name += text;
        }
        break;
    case 4:
    case 11:
        *name = g_fes_texture_names[name_kind];
        if (text != nullptr) {
            *name += text;
        } else {
            *name += L"LOCK";
        }
        break;
    case 5:
        if (text != nullptr) {
            sub_140790710()->GetTextureSet(6);
            std::wstring full(g_fes_texture_names[5]);
            full += text;
            *name = std::move(full);
        }
        break;
    case 8: {
        std::string suffix("_s", 2);
        wchar_t wide[8] = {};
        mbstowcs(wide, suffix.c_str(), suffix.size());
        *name = g_fes_texture_names[8];
        wchar_t digits[8];
        Common::FormatString(digits, 8, L"%04d", id);
        *name += digits;
        *name += wide;
        break;
    }
    case 9:
    case 10: {
        *name = g_fes_texture_names[name_kind];
        wchar_t digits[8];
        Common::FormatString(digits, 8, L"%d", g_fes_texture_number + id);
        *name += digits;
        break;
    }
    case 17:
        *name = g_fes_texture_names[17];
        *name += sub_140518200(id);
        break;
    case 18: {
        std::wstring full(g_fes_texture_names[18]);
        full += text;
        *name = std::move(full);
        break;
    }
    case 19:
    case 20:
    case 21:
    case 22:
    case 26:
    case 27:
    case 28: {
        std::wstring full(g_fes_texture_names[name_kind]);
        full += text;
        wchar_t digits[4];
        Common::FormatString(digits, 4, L"%02d", id);
        full += L"_";
        full += digits;
        *name = std::move(full);
        break;
    }
    case 23: {
        std::wstring full(g_fes_texture_names[23]);
        full += text;
        wchar_t digits[5];
        Common::FormatString(digits, 5, L"%03d", id);
        full += L"_";
        full += digits;
        *name = std::move(full);
        break;
    }
    case 24:
    case 25: {
        std::wstring full(g_fes_texture_names[name_kind]);
        wchar_t digits[5];
        Common::FormatString(digits, 5, format, id);
        full += digits;
        *name = std::move(full);
        break;
    }
    }
}
}}  // namespace Game::Menu
}  // namespace XG
