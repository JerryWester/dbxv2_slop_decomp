#include "XG/Heap.h"
#include "Game/Menu/PartnerCustomizeSkill.h"
#include "Game/Menu/KeyboardLayout.h"
#include "Game/Menu/PartnerCustomizeList.h"

namespace std {
extern template basic_string<wchar_t>::~basic_string();  // 0x140049330
}

extern "C" void sub_140584d90(int category, int index, float value);

namespace XG { namespace Game { namespace Menu {
void sub_14066d850(OggyBase* self, int enabled);
void sub_14066d890(OggyBase* self, int first, int second, int third);
void sub_14066dbd0(OggyBase* self);
KeyboardLayout* sub_140698980();  // the only object

// Only what the page of the skills needs.
class PartnerCustomizeListSkill : public PartnerCustomizeList {
public:
    PartnerCustomizeListSkill(int value, void* borrowed, LoginBonusTextState* text);  // 0x14063f1b0
    ~PartnerCustomizeListSkill() override;
    void vf09(float elapsed) override;

    int GetSelected();                          // 0x14063f580
    void SetEnabled(int enabled);               // 0x140640ad0
    void SetSlot(int slot, const int* skills);  // 0x140640ae0
    int GetValue();                             // folded: 0x1405600b0

private:
    unsigned char m_unknown260[0xa0];
};
static_assert(sizeof(PartnerCustomizeListSkill) == 0x300, "observed list allocation");

PartnerCustomizeSkill::PartnerCustomizeSkill(int value, void* borrowed, int* skills)
    : OggyBaseSe(2, 0x60),
      m_list238(nullptr),
      m_value240(value),
      m_borrowed248(borrowed),
      m_slot250(-1),
      m_skills258(skills),
      m_text360(nullptr),
      m_keyboard_kind368(-1) {
    SetSourceCharacterFile(0, "data/ui/iggy/AVATAR.iggy", 1, 0);
    SetSourceCharacterFile(1, "data/ui/iggy/AVATAR.iggytex", 1, 0);
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/avatar_text", 1);
    OggyBase::vf05();
    m_text360 = XG_NEW LoginBonusTextState(0x20, 4, 1.0f, 0);
    SetState(&PartnerCustomizeSkill::StateIdle);
}

inline PartnerCustomizeSkill::~PartnerCustomizeSkill() {
    if (m_text360) {
        delete m_text360;
        m_text360 = nullptr;
    }
    if (m_list238) {
        delete m_list238;
        m_list238 = nullptr;
    }
    sub_14066dbd0(this);
    Common::OggyBase::vf04();
}

// Movie events: 0 when the page is shown, 0xd5 to 0xdc for a chosen slot.
void PartnerCustomizeSkill::vf17(const OggyEventPrefix* event) {
    enum { kEventShown = 0, kEventFirstSlot = 0xd5, kEventLastSlot = 0xdc };
    if (event->value_count < 1) return;
    int number = static_cast<int>(event->first_number);
    if (number != kEventShown) {
        if (number >= kEventFirstSlot && number <= kEventLastSlot && m_skills258) {
            int slot = number - kEventFirstSlot;
            if (!m_list238) {
                m_list238 = XG_NEW PartnerCustomizeListSkill(m_value240, m_borrowed248, m_text360);
                m_slot250 = slot;
                m_list238->SetSlot(slot, m_skills258);
            }
            SetState(&PartnerCustomizeSkill::StateOpenList);
        }
    } else {
        SetStateMask(0x40, 1);
    }
}

int PartnerCustomizeSkill::GetKindIndex(int kind) {
    switch (kind) {
    case 1: return 0;
    case 2: return 1;
    case 3: return 2;
    case 4: return 3;
    case 5: return 4;
    case 6: return 5;
    case 7: return 6;
    case 8: return 8;
    }
    return -1;
}

int PartnerCustomizeSkill::GetSlotKind(int slot) {
    const int kinds[kSlotCount] = {1, 1, 0, 0, 0, 0, 2, 5};
    return kinds[slot];
}

int PartnerCustomizeSkill::GetListValue() {
    if (m_list238) return m_list238->GetValue();
    return 0;
}

void PartnerCustomizeSkill::StateIdle() {}

void PartnerCustomizeSkill::StateSelect() {
    if (!m_list238) {
        SetState(&PartnerCustomizeSkill::StateIdle);
        return;
    }
    if (!m_skills258) {
        SetState(&PartnerCustomizeSkill::StateIdle);
        return;
    }
    if (m_list238->IsSuspended()) {
        if (m_list238->GetMenuFlag2()) m_skills258[m_slot250] = m_list238->GetSelected();
        if (m_list238) {
            delete m_list238;
            m_list238 = nullptr;
        }
        m_slot250 = -1;
        UpdateTexts();
        SetState(&PartnerCustomizeSkill::StateIdle);
    }
}

void PartnerCustomizeSkill::SetEnabled(int enabled) {
    sub_14066d850(this, enabled);
    if (m_list238) m_list238->SetEnabled(enabled);
}

void PartnerCustomizeSkill::vf09(float elapsed) {
    Common::Procedure::SingleBase::Update();
    if (!m_ui40) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(1, -1, -1);
            sub_14066d890(this, 3, 0, 0);
            SetIntegerSlotValue(0, 4);
            UpdateTexts();
        }
    } else {
        if (HasStateMask(0x40)) {
            SetIntegerSlotValue(2, 2);
            SetStateMask(0x40, 0);
        }
        sub_140584d90(24, 0, 1.0f);
        if (!m_list238) {
            SetIntegerSlotValue(0, 4);
            UpdateTexts();
        }
        if (Common::OggyUiPrefix* ui = m_ui40) sub_140698980()->UpdateIcons(ui, &m_keyboard_kind368);
        if (m_list238) m_list238->vf09(elapsed);
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
