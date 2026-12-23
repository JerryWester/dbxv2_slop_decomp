#include "XG/Heap.h"
#include "Game/Menu/MenuCheFriendshipGaugeUI.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmRandom.h"
#include "XG/TimeBase.h"

namespace XG { namespace Game {
namespace Lobby {
// CSingleton<CLobbySound> by RTTI, the same view as in MenuCheLevelUpUI.
class CLobbySound {
public:
    CLobbySound();  // 0x140441140
    int GetBankF0() const;  // 0x1404419c0
    int GetBankF8() const;  // 0x1402d9570, folded with other getters of +0xf8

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
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void* sub_140362760(int bank, int flags);
void sub_140363bf0(void* handle);
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);

// Movie slots. The meaning of 5 and 6 is open.
enum {
    kSlotTitle = 0,
    kSlotLevel = 1,
    kSlotValue = 2,
    kSlotNewLevel = 3,
    kSlotNewValue = 4,
    kSlot5 = 5,
    kSlot6 = 6,
};

// Sound events sent by the movie.
enum {
    kEventSound100 = 100,
    kEventSound101 = 101,
};

extern const char* g_che_friendship_files[2];  // dat_1414bad40: FRIENDSHIP_GAUGE.iggy, .iggytex

// One of the voices is picked at random.
static const int s_voice_cues100[6] = {0, 1, 2, 38, 39, 40};
static const int s_voice_cues101[6] = {3, 4, 5, 41, 42, 43};

inline void PlayCue(void* sound, int cue) {
    if (sound != nullptr) {
        sub_1403613f0(sound, cue, 0, 0, 0, 0);
    }
}

MenuCheFriendshipGaugeUI::MenuCheFriendshipGaugeUI(const CheFriendshipGaugeParam& param)
    : OggyBaseSe(2, 7), m_param(param), m_level1f8(0), m_value1fc(0), m_level200(0), m_value204(0),
      m_is_busy208(1), m_sound210(nullptr), m_sound218(nullptr) {
    OggyBase::vf03();
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_che_friendship_files[i], 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/cb_friendship_text", 1);
    OggyBase::vf05();
    sub_14066d830(this, 4, 0);
    sub_14066d830(this, 2, 0);
    m_level1f8 = m_param.level;
    m_value1fc = m_param.value;
    m_level200 = m_level1f8;
    m_value204 = m_value1fc;
    const int sound_bank = Lobby::CLobbySound::GetInstance()->GetBankF8();
    if (sound_bank >= 0) {
        m_sound210 = sub_140362760(sound_bank, 0);
    }
    const int voice_bank = Lobby::CLobbySound::GetInstance()->GetBankF0();
    if (voice_bank >= 0) {
        m_sound218 = sub_140362760(voice_bank, 0);
    }
}

inline MenuCheFriendshipGaugeUI::~MenuCheFriendshipGaugeUI() {
    OggyBase::vf04();
    sub_140363bf0(m_sound210);
    sub_140363bf0(m_sound218);
}

void MenuCheFriendshipGaugeUI::vf16(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const int kind = static_cast<int>(event->first_number);
    if (kind >= kEventSound100 && kind <= kEventSound101) {
        switch (kind) {
        case kEventSound100:
            PlayCue(m_sound210, 4);
            if (m_sound218 != nullptr) {
                Eva::EmRandom random(static_cast<unsigned int>(GetTimeBaseCount()));
                sub_1403613f0(m_sound218, s_voice_cues100[random.GetInt() % 6], 0, 0, 0, 0);
            }
            break;
        case kEventSound101:
            PlayCue(m_sound210, 5);
            if (m_sound218 != nullptr) {
                Eva::EmRandom random(static_cast<unsigned int>(GetTimeBaseCount()));
                sub_1403613f0(m_sound218, s_voice_cues101[random.GetInt() % 6], 0, 0, 0, 0);
            }
            break;
        }
    } else {
        OggyBaseSe::vf16(event);
    }
}

void MenuCheFriendshipGaugeUI::vf17(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && static_cast<int>(event->first_number) == 0) {
        m_is_busy208 = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    }
}

void MenuCheFriendshipGaugeUI::vf11(Eva::EmDrawContext* context) {
    if (m_ui40 != nullptr) {
        Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
        device->PushPriority();
        device->SetPriorityUser(0);
        device->ApplyPriority();
        OggyBase::vf11(context);
        device->PopPriority();
    }
}

void MenuCheFriendshipGaugeUI::ClearSlot6() {
    sub_1402c82a0(this, kSlot6, 0);
    m_is_busy208 = 1;
}

void MenuCheFriendshipGaugeUI::SetResult(int level, int value) {
    sub_1402c82a0(this, kSlotNewLevel, level);
    sub_1402c82a0(this, kSlotNewValue, value);
    m_is_busy208 = 1;
}

void MenuCheFriendshipGaugeUI::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        sub_1402c8340(this, kSlotTitle, sub_14066d170(this, L"CBF_TXT_MENU_04", 0, 0));
        sub_1402c82a0(this, kSlotLevel, m_param.level);
        sub_1402c82a0(this, kSlotValue, m_param.value);
    }
    if (m_is_busy208) {
        sub_1402c82a0(this, kSlot5, 0);
    }
    OggyBase::vf09(elapsed);
}
}  // namespace Menu
}}  // namespace XG::Game
