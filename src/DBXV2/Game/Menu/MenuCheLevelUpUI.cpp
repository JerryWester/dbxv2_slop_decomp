#include "XG/Heap.h"
#include "Game/Menu/MenuCheLevelUpUI.h"

namespace XG { namespace Game {
namespace Lobby {
// CSingleton<CLobbySound> by RTTI. Only the two bank numbers read here are
// known; the size is the observed allocation.
class CLobbySound {
public:
    CLobbySound();  // 0x140441140
    int GetBankF0() const;  // 0x1404419c0
    int GetBankF8() const;  // 0x1402d9570, folded with other getters of +0xf8

    static CLobbySound* HasInstance() { return s_instance; }
    static CLobbySound* GetInstance() {
        if (s_instance == nullptr) {
            s_instance = XG_NEW CLobbySound();
        }
        return s_instance;
    }

private:
    static CLobbySound* s_instance;  // dat_141588268
    unsigned char m_opaque[0x130];
};
}  // namespace Lobby

namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066d890(OggyBase* self, int first, int second, int third);
void sub_14066dbd0(OggyBase* self);
void* sub_140362760(int bank, int flags);
void sub_140363bf0(void* handle);
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);

// Movie slots.
enum {
    kSlotTitle = 0,
    kSlotLevel = 1,
    kSlotClose = 2,
};

// Sound events sent by the movie.
enum {
    kEventVoice = 100,
    kEventSound208 = 101,
    kEventSound210 = 102,
};

extern const char* g_che_level_up_files[2];  // dat_1414bad60: FRIENDSHIP_LVUP.iggy, .iggytex

// Voice cue per level; entry 0 is not reached because the level starts at 1.
static const int s_voice_cues[6] = {0, -1, 7, 8, 9, 10};
static const int s_special_voice_cues[6] = {0, -1, 45, 46, 47, 48};

inline void PlayCue(void* sound, int cue) {
    if (sound != nullptr && cue >= 0) {
        sub_1403613f0(sound, cue, 0, 0, 0, 0);
    }
}

MenuCheLevelUpUI::MenuCheLevelUpUI(const CheLevelUpParam& param)
    : OggyBaseSe(2, 3), m_param(param), m_closing(0), m_voice_sound(nullptr), m_sound208(nullptr),
      m_sound210(nullptr) {
    OggyBase::vf03();
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_che_level_up_files[i], 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/cb_friendship_text", 1);
    OggyBase::vf05();
    sub_14066d830(this, 4, 0);
    sub_14066d830(this, 2, 0);
    if (Lobby::CLobbySound::HasInstance()) {
        const int voice_bank = Lobby::CLobbySound::GetInstance()->GetBankF0();
        const int sound_bank = Lobby::CLobbySound::GetInstance()->GetBankF8();
        if (voice_bank >= 0) {
            m_voice_sound = sub_140362760(voice_bank, 0);
        }
        if (sound_bank >= 0) {
            m_sound208 = sub_140362760(sound_bank, 0);
            m_sound210 = sub_140362760(sound_bank, 0);
        }
    }
    if (m_param.level < 1) {
        m_param.level = 1;
    } else if (m_param.level > 5) {
        m_param.level = 5;
    }
}

inline MenuCheLevelUpUI::~MenuCheLevelUpUI() {
    sub_14066dbd0(this);
    OggyBase::vf04();
    sub_140363bf0(m_voice_sound);
    sub_140363bf0(m_sound208);
    sub_140363bf0(m_sound210);
}

void MenuCheLevelUpUI::vf16(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const int kind = static_cast<int>(event->first_number);
    if (kind >= kEventVoice && kind <= kEventSound210) {
        switch (kind) {
        case kEventVoice: {
            const int level = m_param.level;
            int cue;
            if (m_param.is_special == 0) {
                cue = s_voice_cues[level];
            } else {
                cue = s_special_voice_cues[level];
            }
            PlayCue(m_voice_sound, cue);
            break;
        }
        case kEventSound208:
            PlayCue(m_sound208, 0);
            break;
        case kEventSound210:
            PlayCue(m_sound210, 1);
            break;
        }
    } else {
        OggyBaseSe::vf16(event);
    }
}

void MenuCheLevelUpUI::Close() {
    if (m_closing == 0) {
        sub_1402c82a0(this, kSlotClose, 1);
        m_closing = 1;
    }
}

void MenuCheLevelUpUI::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        sub_14066d890(this, 3, 0, 0);
        sub_1402c8340(this, kSlotTitle, L"CBF_TXT_MENU_08");
        sub_1402c82a0(this, kSlotLevel, m_param.level);
    }
    OggyBase::vf09(elapsed);
}
}  // namespace Menu
}}  // namespace XG::Game
