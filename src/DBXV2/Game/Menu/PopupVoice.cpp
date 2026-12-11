#include "XG/Heap.h"
#include "Game/Menu/PopupVoice.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(PopupVoice, m_current1f0) == 0x1f0, "current choice");
static_assert(offsetof(PopupVoice, m_selected1f4) == 0x1f4, "selected choice");

// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int mask, int enabled);
int sub_14066d5a0(OggyBase* self);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
extern void* g_141568310;  // dat_141568310
void* sub_140828ca0(void* saves, int index);
void* sub_140020b50(void* slot);
// GUESS: save-data view holding the voice setting byte at +0x8.
struct VoiceSetting {
    void Set(int voice);  // sub_14082a4a0, stores the low byte when below 3
    int Get();  // sub_1402510e0, zero-extends the stored byte
};
VoiceSetting* sub_14084e5a0(void* save);  // lea +0x3388

extern const char* g_popup_voice_files[2];        // dat_1414bc970: POPUP_VOICE.iggy, .iggytex
extern const wchar_t* g_popup_voice_choices[3];   // dat_1414bc980: CBF_TXT_MENU_10..12

static inline VoiceSetting* VoiceData() {
    return sub_14084e5a0(sub_140020b50(sub_140828ca0(g_141568310, -1)));
}

PopupVoice::PopupVoice() : OggyBaseSe(2, 5), m_current1f0(-1), m_selected1f4(-1) {
    Common::OggyBase::vf03();
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_popup_voice_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/cb_friendship_text", 1);
    OggyBase::vf05();
    sub_14066d830(this, 4, 0);
    sub_14066d830(this, 2, 0);
}

void PopupVoice::vf13(const OggyEventPrefix*) {
    sub_14066d830(this, 2, 1);
    sub_14066d830(this, 1, 1);
    if (m_selected1f4 < 0) {
        return;
    }
    int voice;
    switch (m_selected1f4) {
    case 0:
        voice = 1;
        break;
    case 1:
        voice = 2;
        break;
    default:
        voice = 0;
        break;
    }
    VoiceData()->Set(voice);
}

void PopupVoice::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    if (static_cast<int>(numbers->first.first_number) == 0) {
        const int choice = static_cast<int>(numbers->second_number);
        m_selected1f4 = choice == m_current1f0 ? -1 : choice;
    }
}

int PopupVoice::HasSelection() {
    return m_selected1f4 >= 0;
}

int PopupVoice::IsBusy() {
    return sub_14066d5a0(this) != 0;
}

void PopupVoice::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        sub_1402c8340(this, 0, sub_14066d170(this, L"CBF_TXT_MENU_09", 0, 0));
        for (int i = 0; i < 3; ++i) {
            sub_1402c8340(this, i + 1, sub_14066d170(this, g_popup_voice_choices[i], 0, 0));
        }
        int current;
        switch (VoiceData()->Get()) {
        case 1:
            current = 0;
            break;
        case 2:
            current = 1;
            break;
        default:
            current = 2;
            break;
        }
        m_current1f0 = current;
        sub_1402c82a0(this, 4, current);
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
