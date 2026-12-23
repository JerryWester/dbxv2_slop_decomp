#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudImage.h"

#include <cstring>
#include <string>
#include "Eva/EmShader.h"

namespace XG {
namespace Game {
namespace Common {
int FileExists(const char* path);
}
namespace Battle {

int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);

namespace {
// Two for each effect, up and down, but only one for the last.
const char* s_icon_names[TtlBtlHudImage::ICON_COUNT] = {
    "ttl_sk_atk_u",  "ttl_sk_atk_d",  "ttl_sk_uatk_u", "ttl_sk_uatk_d", "ttl_sk_app_u",  "ttl_sk_app_d",
    "ttl_sk_def_u",  "ttl_sk_def_d",  "ttl_sk_hp_u",   "ttl_sk_hp_d",   "ttl_sk_suff_d", "ttl_sk_suff_u",
    "ttl_sk_uatg_u", "ttl_sk_uatg_d", "ttl_sk_spd_u",  "ttl_sk_spd_d",  "ttl_sk_sp",
};

template <size_t N>
inline void* GetRawTexture(Eva::EmTexture* const (&textures)[N], size_t index) {
    if (index >= N) return nullptr;
    Eva::EmTexture* texture = textures[index];
    return texture != nullptr ? texture->GetRawTexture() : nullptr;
}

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

TtlBtlHudImage::TtlBtlHudImage() : m_files08(FILE_COUNT), m_icons_p28(), m_icons_cb0(), m_icons_e138() {
    for (Eva::EmTexture*& texture : m_icons_p28) texture = nullptr;
    for (Eva::EmTexture*& texture : m_icons_cb0) texture = nullptr;
    for (Eva::EmTexture*& texture : m_icons_e138) texture = nullptr;
    Release();
}

// GUESS: inline, as in TtlBtlHudCharaTexture.
inline TtlBtlHudImage::~TtlBtlHudImage() {
    Release();
}

void TtlBtlHudImage::Release() {
    for (Eva::EmTexture*& texture : m_icons_p28) {
        if (texture != nullptr) texture->Uninstantiate();
        texture = nullptr;
    }
    for (Eva::EmTexture*& texture : m_icons_cb0) {
        if (texture != nullptr) texture->Uninstantiate();
        texture = nullptr;
    }
    for (Eva::EmTexture*& texture : m_icons_e138) {
        if (texture != nullptr) texture->Uninstantiate();
        texture = nullptr;
    }
    ReleaseCharacterFiles(&m_files08);
}

void* TtlBtlHudImage::GetEffectIcon(int effect, int is_up) {
    unsigned int icon = 0;
    switch (effect) {
        case EFFECT_ATK: icon = 0; break;
        case EFFECT_UATK: icon = 2; break;
        case EFFECT_APP: icon = 4; break;
        case EFFECT_DEF: icon = 6; break;
        case EFFECT_HP: icon = 8; break;
        case EFFECT_SUFF: icon = 10; break;
        case EFFECT_UATG: icon = 12; break;
        case EFFECT_SPD: icon = 14; break;
        case EFFECT_SP: icon = 16; break;
    }
    if (effect != EFFECT_SP && !is_up) ++icon;
    return GetRawTexture(m_icons_e138, icon);
}

void* TtlBtlHudImage::GetIcon(int set, int icon) {
    void* raw = nullptr;
    Eva::EmTexture* texture;
    if (set == 0) {
        texture = m_icons_p28[icon];
    } else {
        texture = m_icons_cb0[icon];
    }
    if (texture != nullptr) raw = texture->GetRawTexture();
    return raw;
}

void TtlBtlHudImage::Load() {
    const int files[] = {FILE_P, FILE_C, FILE_E};
    const char* names[] = {"skill_icon_p", "skill_icon_c", "skill_icon_e"};
    for (int i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
        char path[0x40];
        sub_1402ab540(path, sizeof(path), "data/ui/texture/ttl/%s.emb", names[i]);
        if (Common::FileExists(path)) SetCharacterFile(&m_files08, files[i], path, 1, 0x80);
    }
    RequestCharacterFiles(&m_files08);
}

void TtlBtlHudImage::Unload() {
    Release();
}

void TtlBtlHudImage::CreateTextures() {
    if (!AreCharacterFilesReady(&m_files08)) return;
    CreateSet(FILE_P, "_p", m_icons_p28);
    CreateSet(FILE_C, "_c", m_icons_cb0);
    CreateSet(FILE_E, "_e", m_icons_e138);
}

// The icons of a set are found by their names in its archive.
void TtlBtlHudImage::CreateSet(int file, const char* suffix, Eva::EmTexture** textures) {
    if (suffix == nullptr || textures == nullptr) return;
    const Eva::EMB_HEADER* archive = static_cast<const Eva::EMB_HEADER*>(GetLoadedCharacterFile(&m_files08, file));
    if (archive == nullptr) return;
    for (int i = 0; i < ICON_COUNT; ++i) {
        textures[i] = nullptr;
        std::string name = s_icon_names[i];
        name += suffix;
        name += ".dds";
        const int count = archive->count;
        for (int n = 0; n < count; ++n) {
            const char* entry = archive->GetName(n);
            if (entry != nullptr && std::strcmp(name.c_str(), entry) == 0) {
                const Eva::EMB_ENTRY* entries = archive->GetEntries();
                Eva::EmTextureDesc desc;
                desc.data = GetEntryData(entries, count, n);
                desc.size = GetEntrySize(entries, count, n);
                desc.flags = 3;
                textures[i] = Eva::EmTexture::Instantiate(desc);
                break;
            }
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
