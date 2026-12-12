#include "XG/Heap.h"
#include "Game/Menu/LoadNormal.h"
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"
#include "XG/OggyManager.h"
#include <algorithm>
#include <cstring>
#include <cwchar>
#include <vector>

// The SDK headers define this as struct.
#undef interface

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Online service returned by sub_14076ac50, as in RoomControl.
class LoadOnlineService {
public:
    virtual int vf00() = 0;  // +0x00
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38() = 0;
    virtual int vf39() = 0;  // +0x138
};

// GUESS: names. Members of the global mode and system states read here.
struct LoadIllustList;
struct LoadModeState {
    unsigned char unknown000[0x920];
    LoadIllustList* illusts;
};
struct LoadSystemState {
    unsigned char unknown0000[0x6f24];
    int illust;  // illustration announced by the host
};
struct LoadIllustHistory;

int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);

int sub_14076b3f0();  // online service exists
LoadOnlineService* sub_14076ac50();
int xv2p_ProtectIsGbbMode();
int sub_1403b0490();                                        // random illustration
int sub_1403b0880();                                        // number of illustrations
void sub_1403b09a0(LoadIllustHistory* history, int* ids);   // reads the next five
void sub_1403b0ab0(LoadIllustHistory* history, const int* ids);
int sub_1408021c0(LoadIllustList* list);                    // entry count
const int* sub_1408020e0(LoadIllustList* list, int index);
void* sub_14004b9b0(void* system);
void sub_140835040(void* state, int illust, int seen);

extern Common::OggyUiPrefix* g_14158c220;  // movie of the active loading screen
extern void* g_1415880a0;                  // matching lobby manager
extern LoadModeState* g_1415681b8;
extern LoadSystemState* g_1415681c0;
extern LoadIllustHistory* g_141585218;
extern void* g_141568310;  // save data system

namespace {
enum { kIllustChoices = 5, kTextureSetId = 0x15 };

const char* s_files[3] = {"data/ui/iggy/LOAD.iggy", "data/ui/iggy/LOAD.iggytex", nullptr};
const wchar_t* s_texture_name = L"LOAD_ILLUST_%d";

// GUESS: name. 32-byte argument of a movie function.
struct LoadUiValue {
    int type;
    int unknown04;
    void* unknown08;
    union {
        int integer;
        double number;
        const wchar_t* text;
    };
    int length;
};
static_assert(sizeof(LoadUiValue) == 0x20, "UI value size");

inline COggyMutex* GetOggyMutex() {
    return dynamic_cast<COggyManager*>(sub_140790710())->GetMutex();
}

inline void SetActiveMovie(Common::OggyUiPrefix* ui) {
    COggyMutexLocker lock(GetOggyMutex());
    g_14158c220 = ui;
}
}  // namespace

LoadNormal::LoadNormal(int kind) : Load(3, 0), m_kind(kind), m_textures(nullptr), m_name(), m_illust(-1) {
    SetFlags(1, 0);
    sub_14066d830(this, 1, 0);
    SelectIllust();
    for (int i = 0; i < 3; ++i) {
        if (i == 2) {
            if (m_illust >= 0) {
                char path[0x100];
                sub_1402ab540(path, sizeof(path), "data/ui/texture/illust_%03d.emb", m_illust + 1);
                sub_1402c8040(this, i, path, 0, 0);
            }
        } else {
            sub_1402c8040(this, i, s_files[i], 1, 0);
        }
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

// Also emitted out of line for the derived classes.
inline LoadNormal::~LoadNormal() {
    if (m_textures != nullptr) {
        OggyManager* manager = sub_140790710();
        COggyMutexLocker lock(dynamic_cast<COggyManager*>(manager)->GetMutex());
        manager->GetTextureSet(kTextureSetId)->SetCount(0);
        if (m_textures != nullptr) {
            m_textures->Uninstantiate();
        }
        m_textures = nullptr;
        vf04();
    }
}

void LoadNormal::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (TestFlags(1)) {
            sub_14066d830(this, 1, 1);
            return;
        }
        if (!OggyBase::vf07()) {
            return;
        }
        COggyMutexLocker lock(dynamic_cast<COggyManager*>(sub_140790710())->GetMutex());
        if (g_14158c220 != nullptr) {
            return;
        }
        OggyBase::vf08(0, -1, kTextureSetId);
        SetActiveMovie(m_ui40);
        m_ui40->interface->set_delete_callback(m_ui40, &LoadNormal::OnMovieDeleted);
        const void* data = Battle::GetLoadedCharacterFile(&m_files20, 2);
        if (data != nullptr) {
            m_textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
            m_textures->Create(data, 3, 0);
            OggyTextureSet* textures = sub_140790710()->GetTextureSet(kTextureSetId);
            textures->SetCount(m_textures->GetSize());
            const int count = m_textures->GetSize();
            for (int i = 0; i < count; ++i) {
                wchar_t name[0x20];
                sub_1402ab5d0(name, 0x20, s_texture_name, i);
                Eva::EmTexture* texture = m_textures->GetTexture(i);
                unsigned int width = 0;
                unsigned int height = 0;
                texture->GetPixelSize(&width, &height);
                textures->SetTexture(i, name, texture->GetRawTexture(), width, height);
            }
        }
        LoadUiValue result;
        LoadUiValue values[4];
        values[0].type = 4;
        values[0].number = m_kind;
        values[1].type = 3;
        values[1].integer = 1;
        values[2].type = 6;
        values[2].text = m_name;
        values[2].length = static_cast<int>(std::wcslen(m_name));
        values[3].type = 4;
        values[3].number = m_illust >= 0 ? m_illust : 0;
        m_ui40->interface->invoke(m_ui40, "Start", &result, 4,
                                  reinterpret_cast<const Common::OggyUiValuePrefix*>(values));
    }
    OggyBase::vf09(elapsed);
}

void LoadNormal::vf18() {
    if (m_ui40 != nullptr) {
        LoadUiValue value;
        value.type = 3;
        value.integer = 1;
        m_ui40->interface->invoke(m_ui40, "StartEnd", nullptr, 1,
                                  reinterpret_cast<const Common::OggyUiValuePrefix*>(&value));
    } else {
        sub_14066d830(this, 1, 1);
    }
}

void LoadNormal::OnMovieDeleted(Common::OggyUiPrefix* ui) {
    COggyMutexLocker lock(GetOggyMutex());
    if (g_14158c220 == ui) {
        g_14158c220 = nullptr;
    }
}

namespace {
inline int IsOnlineGuest() {
    return sub_14076b3f0() && sub_14076ac50()->vf39() && !sub_14076ac50()->vf00();
}
inline int IsMatchingLobby() {
    int exists = 0;
    if (g_1415880a0 != nullptr) {
        exists = 1;
    }
    return exists;
}
inline int UsesSharedIllust() {
    const int guest = IsOnlineGuest();
    return IsMatchingLobby() ? 0 : guest;
}
}  // namespace

// Partial: only the two flag registers of UsesSharedIllust differ.
void LoadNormal::SelectIllust() {
    int illust;
    if (!UsesSharedIllust()) {
        illust = sub_1403b0490();
    } else {
        int ids[kIllustChoices];
        sub_1403b09a0(g_141585218, ids);
        std::vector<int> listed;
        if (xv2p_ProtectIsGbbMode()) {
            LoadIllustList* list = g_1415681b8->illusts;
            if (list != nullptr) {
                for (int i = 0; i < sub_1408021c0(list); ++i) {
                    const int id = *sub_1408020e0(list, i);
                    if (std::count(listed.begin(), listed.end(), id) == 0) {
                        listed.push_back(id);
                    }
                }
            }
        }
        const int shift = (std::max)(1, static_cast<int>(listed.size())) % kIllustChoices;
        if (TestFlags(0x10)) {
            const int current = g_1415681c0->illust;
            auto index = std::find(listed.begin(), listed.end(), current) - listed.begin();
            index += kIllustChoices + 1 - shift;
            illust = ids[index % kIllustChoices];
        } else {
            illust = ids[0];
            std::rotate(ids, ids + shift, ids + kIllustChoices);
            sub_1403b0ab0(g_141585218, ids);
        }
        if (illust != -1) {
            void* state = sub_14004b9b0(g_141568310);
            if (state != nullptr) {
                sub_140835040(state, illust, 1);
            }
        }
    }
    if (illust >= 0 && illust < sub_1403b0880()) {
        m_illust = illust;
        sub_1402ab5d0(m_name, kNameSize, s_texture_name, 0);
    } else {
        m_illust = -1;
        // Retail clears only half of the buffer.
        std::memset(m_name, 0, kNameSize);
    }
}
}}}  // namespace XG::Game::Menu
