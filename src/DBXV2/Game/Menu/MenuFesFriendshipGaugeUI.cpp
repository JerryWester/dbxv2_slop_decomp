#include "XG/Heap.h"
#include "Game/Menu/MenuFesFriendshipGaugeUI.h"

// Both are shared out of line in retail.
namespace std {
extern template basic_string<wchar_t>::basic_string(const basic_string<wchar_t>&);
extern template basic_string<wchar_t>::~basic_string();
}  // namespace std

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066d890(OggyBase* self, int first, int second, int third);
void sub_14066dbd0(OggyBase* self);
void* sub_140362760(int bank, int flags);
void sub_140363bf0(void* handle);
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);

// Texture state helpers: readiness, set-up, and the texture name of a character.
int sub_1401db030(const FesReceptionState* state);
void sub_14068e650(FesReceptionState* state, int first, int second);
void sub_14068d560(FesReceptionState* state, std::wstring* name, int kind, int character,
                   const void* unused20, int costume, const void* unused30);

extern void* g_1415681d0;  // dat_1415681d0: menu service
void* sub_140668cb0(void* service);  // item-text table
const wchar_t* sub_1406786f0(void* table, const wchar_t* key);

// Movie slots.
enum {
    kSlotName = 0,
    kSlotTexture = 1,
    kSlotTitle = 2,
    kSlotCaption = 3,
    kSlotLevel = 4,
    kSlotValue = 5,
    kSlotNewLevel = 6,
    kSlotNewValue = 7,
};

// Sound events sent by the movie.
enum {
    kFirstSoundEvent = 100,
    kLastSoundEvent = 102,
};

extern const char* g_fes_friendship_files[2];  // dat_1414bb740: FES_FRIENDSHIP_GAUGE.iggy, .iggytex

static const int s_event_cues[3] = {33, 34, 35};
static const int s_event_channels[3] = {0, 0, 1};

inline void PlayCue(void* sound, int cue) {
    if (sound != nullptr) {
        sub_1403613f0(sound, cue, 0, 0, 0, 0);
    }
}

MenuFesFriendshipGaugeUI::MenuFesFriendshipGaugeUI(const FesFriendshipGaugeParam& param)
    : OggyBaseSe(2, 9), m_param(param), m_sound2f0(nullptr), m_sound2f8(nullptr) {
    OggyBase::vf03();
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_fes_friendship_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/budosai_text", 1);
    OggyBase::vf05();
    sub_14066d830(this, 4, 0);
    sub_14066d830(this, 2, 0);
    m_level2e0 = m_param.level;
    m_value2e4 = m_param.value;
    m_level2e8 = m_level2e0;
    m_value2ec = m_value2e4;
    m_sound2f0 = sub_140362760(0x20, 0);
    m_sound2f8 = sub_140362760(0x20, 0);
    m_textures.RequestTextures(1, 0, 0);
}

inline MenuFesFriendshipGaugeUI::~MenuFesFriendshipGaugeUI() {
    sub_14066dbd0(this);
    OggyBase::vf04();
    sub_140363bf0(m_sound2f0);
    sub_140363bf0(m_sound2f8);
}

void MenuFesFriendshipGaugeUI::vf16(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const int kind = static_cast<int>(event->first_number);
    if (kind >= kFirstSoundEvent && kind <= kLastSoundEvent) {
        const int index = kind - kFirstSoundEvent;
        const int cue = s_event_cues[index];
        const int channel = s_event_channels[index];
        switch (channel) {
        case 0:
        default:
            PlayCue(m_sound2f0, cue);
            break;
        case 1:
            PlayCue(m_sound2f8, cue);
            break;
        }
    } else {
        OggyBaseSe::vf16(event);
    }
}

void MenuFesFriendshipGaugeUI::SetResult(int level, int value) {
    sub_1402c82a0(this, kSlotNewLevel, level);
    sub_1402c82a0(this, kSlotNewValue, value);
}

void MenuFesFriendshipGaugeUI::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        if (!sub_1401db030(&m_textures)) {
            return;
        }
        sub_14068e650(&m_textures, 1, 0);
        OggyBase::vf08(1, -1, 1);
        sub_14066d890(this, 3, 0, 0);
        sub_14068d560(&m_textures, &m_texture_name, 0, m_param.character, nullptr, m_param.costume, nullptr);
        const wchar_t* key = m_param.text_key.c_str();
        sub_1402c8340(this, kSlotName, sub_1406786f0(sub_140668cb0(g_1415681d0), key));
        sub_1402c8340(this, kSlotTexture, m_texture_name.c_str());
        sub_1402c8340(this, kSlotTitle, sub_14066d170(this, L"SYS_UI_YUKODOEVENT_000", 0, 0));
        sub_1402c8340(this, kSlotCaption, L"BDS_GNL_UI_06_000");
        sub_1402c82a0(this, kSlotLevel, m_param.level);
        sub_1402c82a0(this, kSlotValue, m_param.value);
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
