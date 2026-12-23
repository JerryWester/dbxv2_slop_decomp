#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudCharaTexture.h"

#include <cstring>
#include <string>
#include "Eva/EmShader.h"
#include "Game/Event/TtlBattleCommon.h"
#include "Game/TtlTdbData.h"

namespace XG {
namespace Game {
namespace Common {
int FileExists(const char* path);
}
namespace Battle {

int sub_1402900c0(int chara);  // nonzero for created characters
int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);

struct CharaCodeRecord {
    int m_chara00;
    char m_code04[4];
};
struct CharaCodeFiles {
    const void* GetData(int index);  // 0x140113d60
};
extern CharaCodeFiles* g_141568238;
const CharaCodeRecord* sub_1402c5560(const void* table, int chara);

const Event::TtlFigureMaster* sub_1408a6c30(const void* table, int id);

namespace {
enum { FIRST_OF_TEAM_0 = 0, FIRST_OF_TEAM_1 = 6 };

const int TEAM_FILES[TtlBtlHudCharaTexture::TEAM_COUNT] = {15, 16};

inline const void* GetEntryData(const Eva::EMB_ENTRY* entries, int count, int index) {
    if (index < count) {
        const Eva::EMB_ENTRY* entry = &entries[index];
        if (entry->offset) return reinterpret_cast<const char*>(entry) + entry->offset;
    }
    return nullptr;
}

inline unsigned int GetEntrySize(const Eva::EMB_ENTRY* entries, int count, int index) {
    if (index < count) return entries[index].size;
    return 0;
}
}  // namespace

TtlBtlHudCharaTexture::TtlBtlHudCharaTexture() : m_files08(FILE_COUNT), m_small28(), m_large98() {
    for (Eva::EmTexture*& texture : m_small28) texture = nullptr;
    for (Eva::EmTextureContainer*& container : m_large98) container = nullptr;
    for (Eva::EmTextureContainer*& container : m_teams108) container = nullptr;
    Release();
}

// GUESS: inline. Retail expands it in the deleting destructor, and HudCockpit
// calls it. With inline_level = 2 instead, cl expands Release in the constructor.
inline TtlBtlHudCharaTexture::~TtlBtlHudCharaTexture() {
    Release();
}

void TtlBtlHudCharaTexture::Release() {
    for (Eva::EmTexture*& texture : m_small28) {
        if (texture != nullptr) {
            texture->Uninstantiate();
            texture = nullptr;
        }
    }
    for (Eva::EmTextureContainer*& container : m_large98) {
        if (container != nullptr) {
            container->Uninstantiate();
            container = nullptr;
        }
    }
    for (Eva::EmTextureContainer*& container : m_teams108) {
        if (container != nullptr) {
            container->Uninstantiate();
            container = nullptr;
        }
    }
    ReleaseCharacterFiles(&m_files08);
}

Eva::EmTextureContainer* TtlBtlHudCharaTexture::GetTeamTextures(int team) {
    return m_teams108[team];
}

void* TtlBtlHudCharaTexture::GetLargeTexture(int figure) {
    if (figure != -1) {
        Eva::EmTextureContainer* container = m_large98[figure];
        if (container != nullptr) {
            Eva::EmTexture* texture = container->GetTexture(0);
            if (texture != nullptr) return texture->GetRawTexture();
        }
    }
    return nullptr;
}

void* TtlBtlHudCharaTexture::GetSmallTexture(int figure) {
    if (figure != -1) {
        Eva::EmTexture* texture = m_small28[figure];
        if (texture != nullptr) return texture->GetRawTexture();
    }
    return nullptr;
}

void TtlBtlHudCharaTexture::Load() {
    Release();
    Event::TtlBattleLogic* logic = Event::g_141581440;
    for (int i = 0; i < FIGURE_COUNT; ++i) {
        if (!logic->GetFigure(i)->Func90A360()) continue;
        const Event::TtlFigureMaster* master = logic->Func918250(i);
        if (master == nullptr) continue;
        char path[0x40];
        sub_1402ab540(path, sizeof(path), "data/ui/texture/ttl/figure_%04d_m.emb", master->m_picture);
        if (Common::FileExists(path)) SetCharacterFile(&m_files08, i, path, 1, 0x80);
    }
    {
        std::string path = "data/ui/texture/ttl/figure_s.emb";
        if (Common::FileExists(path.c_str())) SetCharacterFile(&m_files08, FILE_SMALL, path.c_str(), 1, 0x80);
    }
    const int firsts[TEAM_COUNT] = {FIRST_OF_TEAM_0, FIRST_OF_TEAM_1};
    const void* charas = g_141568238->GetData(0);
    if (charas != nullptr) {
        for (int i = 0; i < TEAM_COUNT; ++i) {
            Event::TtlFigure* figure = Event::g_141581440->GetFigure(firsts[i]);
            if (!figure->Func90A360()) continue;
            const int character = figure->GetRecord()->m_character;
            if (sub_1402900c0(character)) continue;
            const CharaCodeRecord* record = sub_1402c5560(charas, character);
            if (record == nullptr) continue;
            char path[0x40];
            sub_1402ab540(path, sizeof(path), "data/ui/texture/%s.emb", record->m_code04);
            if (Common::FileExists(path)) SetCharacterFile(&m_files08, TEAM_FILES[i], path, 1, 0x80);
        }
    }
    RequestCharacterFiles(&m_files08);
}

void TtlBtlHudCharaTexture::Unload() {
    Release();
}

inline void TtlBtlHudCharaTexture::CreateContainer(Eva::EmTextureContainer*& container, int file) {
    if (container != nullptr) return;
    const void* data = GetLoadedCharacterFile(&m_files08, file);
    if (data == nullptr) return;
    container = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
    container->Create(data, 3, 0);
}

// The small pictures are all in one archive and are found by their names.
void TtlBtlHudCharaTexture::CreateTextures() {
    if (!AreCharacterFilesReady(&m_files08)) return;
    Event::TtlBattleLogic* logic = Event::g_141581440;
    const void* masters = logic->Func918AB0()->GetTable1();
    for (int i = 0; i < FIGURE_COUNT; ++i) {
        Event::TtlFigure* figure = logic->GetFigure(i);
        if (!figure->Func90A360()) continue;
        if (m_small28[i] == nullptr) {
            char name[0x20] = {};
            if (figure->Func90A3D0()) {
                if (sub_1402900c0(figure->GetCharacter())) {
                    sub_1402ab540(name, sizeof(name), "%s_s.dds", figure->GetRecord()->m_code);
                } else if (i == 0) {
                    sub_1402ab540(name, sizeof(name), "HUM_s.dds");
                } else {
                    sub_1402ab540(name, sizeof(name), "SYM_s.dds");
                }
            } else {
                const Event::TtlFigureMaster* master = sub_1408a6c30(masters, figure->GetRecord()->m_id);
                if (master != nullptr) sub_1402ab540(name, sizeof(name), "%04d_s.dds", master->m_picture);
            }
            if (name[0] != '\0') {
                const Eva::EMB_HEADER* archive = static_cast<const Eva::EMB_HEADER*>(GetLoadedCharacterFile(&m_files08, FILE_SMALL));
                if (archive != nullptr) {
                    const int count = archive->count;
                    for (int n = 0; n < count; ++n) {
                        const char* entry = archive->GetName(n);
                        if (entry != nullptr && std::strcmp(name, entry) == 0) {
                            const Eva::EMB_ENTRY* entries = archive->GetEntries();
                            Eva::EmTextureDesc desc;
                            desc.data = GetEntryData(entries, count, n);
                            desc.size = GetEntrySize(entries, count, n);
                            desc.flags = 3;
                            m_small28[i] = Eva::EmTexture::Instantiate(desc);
                            break;
                        }
                    }
                }
            }
        }
        CreateContainer(m_large98[i], i);
    }
    for (int i = 0; i < TEAM_COUNT; ++i) {
        CreateContainer(m_teams108[i], TEAM_FILES[i]);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
