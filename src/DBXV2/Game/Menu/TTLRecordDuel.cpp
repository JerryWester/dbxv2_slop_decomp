#include "XG/Heap.h"
#include "Game/Menu/TTLRecordDuel.h"
#include "Game/Menu/LobbyMenu.h"
#include "Game/Menu/PopupPause.h"

// The wide C-string constructor is shared out of line (sub_1401ca950).
namespace std {
extern template basic_string<wchar_t>::basic_string(const wchar_t*);
}

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_14066d620(OggyBase* self, const char* path, int flags);
const void* sub_14066d140(OggyBase* self);  // loaded message data
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14007d030(OggyBase* self, int mask);  // tests the flags at +0x1b4
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_1402c7810(Common::OggyBase* self);
void sub_14065f550(CmnGuideWindow* guide);
void sub_14065f670(CmnGuideWindow* guide);
void sub_14065f710(CmnGuideWindow* guide, const std::wstring& text);

extern const wchar_t* g_record_duel_help_keys[2];  // dat_1414c4400: TTL_MNU_TOP_07_000, _001

// Integer stored with its obfuscated check word; sub_140829840 aborts when
// the pair disagrees.
struct RecordDuelCheckedInt {
    int Get();  // sub_140829840
};
struct RecordDuelAccessory {
    RecordDuelAccessory* Get();  // ret_this_140020B50
    unsigned char m_unknown00[0xa8];
    RecordDuelCheckedInt m_value0a8;
};
struct RecordDuelSaveSystem {
    RecordDuelAccessory* GetAccessory(int index);  // nt_multi_accessory_phase0_140828B40
};
extern RecordDuelSaveSystem* g_record_duel_sys_8310;  // dat_141568310

enum PopupItem {
    kPopupItemFirst = 0x1a,
    kPopupItemSecond = 0x1b,
};

TTLRecordDuel::TTLRecordDuel()
    : OggyBaseSe(0, 0), m_result(kResultNone), m_popup(nullptr), m_guide(nullptr),
      m_selected_item(-1), m_amount(-1), m_second_allowed(0) {
    sub_14066d620(this, "data/msg/record_text", 1);
    OggyBase::vf05();
    m_popup = XG_NEW PopupPause();
    sub_14066d830(this, 1, 1);
}

inline TTLRecordDuel::~TTLRecordDuel() {
    if (m_popup != nullptr) {
        delete m_popup;
        m_popup = nullptr;
    }
    if (m_guide != nullptr) {
        delete m_guide;
        m_guide = nullptr;
    }
}

int TTLRecordDuel::IsReady() {
    if (!OggyBase::vf07()) {
        return 0;
    }
    if (m_guide == nullptr) {
        m_guide = XG_NEW CmnGuideWindow(0, L"");
        return 0;
    }
    return m_guide->vf07() != 0;
}

void TTLRecordDuel::RaisePopupSlot13() {
    if (m_popup != nullptr) {
        m_popup->RaiseSlot13();
    }
}

void TTLRecordDuel::vf11(Eva::EmDrawContext* ctx) {
    if (m_popup != nullptr) {
        m_popup->vf11(ctx);
    }
    if (m_guide != nullptr) {
        m_guide->vf11(ctx);
    }
}

void TTLRecordDuel::RestartPopup() {
    if (m_popup != nullptr) {
        sub_1402c7810(m_popup);
        m_popup->vf05();
    }
}

inline const void* TTLRecordDuel::GetMessages() {
    return sub_14066d140(this);
}

void TTLRecordDuel::Open(int amount, int second_allowed) {
    if (m_popup == nullptr) {
        return;
    }
    m_amount = amount;
    m_second_allowed = second_allowed;
    m_popup->Func6760B0(0x24, GetMessages(), nullptr, nullptr, 0);
    if (m_guide != nullptr) {
        sub_14065f670(m_guide);
    }
    sub_14066d830(this, 1, 0);
}

void TTLRecordDuel::vf09(float elapsed) {
    if (!sub_14007d030(this, 1) && m_popup != nullptr) {
        int item = m_popup->GetSelectedItem();
        if (item != m_selected_item) {
            if (item == kPopupItemFirst) {
                ShowHelp(0);
            } else if (item == kPopupItemSecond) {
                ShowHelp(1);
            }
            m_selected_item = item;
        }
        if (sub_14066d5a0(m_popup)) {
            if (m_guide != nullptr) {
                sub_14065f550(m_guide);
            }
            if (m_popup->IsDecided()) {
                if (m_popup->GetSelectedItem() != -1) {
                    if (m_selected_item == kPopupItemFirst) {
                        if (m_amount >= g_record_duel_sys_8310->GetAccessory(-1)->Get()->m_value0a8.Get()) {
                            m_result = kResultFirst;
                        } else {
                            RestartPopup();
                            m_result = kResultFirstRefused;
                        }
                    } else if (m_selected_item == kPopupItemSecond) {
                        if (m_second_allowed) {
                            m_result = kResultSecond;
                        } else {
                            RestartPopup();
                            m_result = kResultSecondRefused;
                        }
                    }
                } else {
                    RestartPopup();
                    m_result = kResultCancelled;
                }
                sub_14066d830(this, 1, 1);
            }
        }
    }
    if (m_popup != nullptr) {
        m_popup->vf09(elapsed);
    }
    if (m_guide != nullptr) {
        m_guide->vf09(elapsed);
    }
}

void TTLRecordDuel::ShowHelp(int choice) {
    if (static_cast<unsigned int>(choice) > 1) {
        return;
    }
    if (m_guide != nullptr) {
        const wchar_t* key = g_record_duel_help_keys[choice];
        std::wstring text(key != nullptr ? sub_14066d170(this, key, 1, 0) : L"!NoMessageId!");
        sub_14065f710(m_guide, text);
    }
}
}}}  // namespace XG::Game::Menu
