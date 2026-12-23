#include "XG/Heap.h"
#include "Game/Menu/DArtOptionPlaySetting.h"
#include "Game/Menu/DArtOptionUI.h"

namespace XG { namespace Game { namespace Menu {
int sub_14007d030(OggyBase* self, int mask);  // tests the flags at +0x1b4
int sub_1406195a0();  // cancel
int sub_1406195d0();  // decide
int sub_1406196d0();  // GUESS: down, from its use
int sub_140619880();  // GUESS: left, from its use
int sub_1406199d0();  // GUESS: right, from its use
int sub_140619a90();  // GUESS: up, from its use

DArtOptionPlaySetting::DArtOptionPlaySetting(DArtOptionUI* option)
    : OggyBaseSe(0, 10), m_option240(option), m_index248(0), m_decide_guide268(0), m_setting_guide26c(0) {
    ClearStateFlags();
    m_option240->Build(1);
}

DArtOptionPlaySetting::~DArtOptionPlaySetting() {
    ClearStateFlags();
    m_option240->PlaySettingClear();
    m_option240->Release();
    m_values250.clear();
}

int DArtOptionPlaySetting::IsStarted() {
    return m_option240->IsStarted();
}

void DArtOptionPlaySetting::AddSetting(const wchar_t* title, int* value, unsigned int count,
                                       const std::vector<const wchar_t*>& items) {
    if (items.size() == count) {
        const int content = m_option240->PlaySettingAddSettingContent(title);
        if (content >= 0) {
            for (unsigned int i = 0; i < count; ++i) {
                m_option240->PlaySettingAddSettingItem(content, items[i], *value == i);
            }
            int* target = value;  // the pushed pointer has a slot of its own
            m_values250.push_back(target);
        }
    }
}

void DArtOptionPlaySetting::Resume() {
    if (IsStarted() && !HasStateMask(kStateActive)) {
        SetStateMask(kStateActive, 1);
        SetMenuFlagMask(kMenuSuspended, 0);
        if (m_option240->PlaySettingPushDecide()) {
            m_option240->SetGuide(m_decide_guide268, 0, 0);
        } else {
            m_option240->SetGuide(m_setting_guide26c, 0, 0);
        }
    }
}

void DArtOptionPlaySetting::Suspend() {
    if (IsStarted() && HasStateMask(kStateActive)) {
        SetStateMask(kStateActive, 0);
        SetMenuFlagMask(kMenuSuspended, 1);
        m_option240->SetGuide(0, 0, 0);
    }
}

void DArtOptionPlaySetting::SetDecideGuide(int guide) {
    if (guide != 0) {
        m_decide_guide268 = guide;
    }
}

void DArtOptionPlaySetting::SetSettingGuide(int guide) {
    if (guide != 0) {
        m_setting_guide26c = guide;
    }
}

void DArtOptionPlaySetting::SetHeader(const wchar_t* text) {
    m_option240->PlaySettingSetHeader(text);
}

void DArtOptionPlaySetting::SetOKButton(const wchar_t* text) {
    m_option240->PlaySettingSetOKButton(text);
}

void DArtOptionPlaySetting::Start() {
    SetStateMask(kStateActive, 1);
    m_index248 = 0;
    SetState(&DArtOptionPlaySetting::StateStart);
}

void DArtOptionPlaySetting::StateStart() {
    if (GetPrevCount() == 0) {
        m_option240->FadeStart();
        m_option240->Start();
        PlayIndexedMenuSound(5);
        m_option240->SetGuide(m_setting_guide26c, 0, 0);
    }
    if (m_option240->IsStarted()) {
        SetState(&DArtOptionPlaySetting::StateSelect);
    }
}

void DArtOptionPlaySetting::StateSelect() {
    OggyBase& base = *this;
    if (sub_14007d030(&base, kMenuSuspended)) {
        return;
    }
    int is_decided = 0;
    int is_closed = 0;
    if (sub_1406195d0()) {
        if (m_option240->PlaySettingPushDecide()) {
            is_decided = 1;
            is_closed = 1;
            PlayIndexedMenuSound(0);
        }
    } else if (sub_1406195a0()) {
        PlayIndexedMenuSound(1);
        is_closed = 1;
    } else {
        if (sub_1406196d0()) {
            m_index248 = m_option240->PlaySettingPushDown();
            PlayIndexedMenuSound(3);
            if (m_option240->PlaySettingPushDecide()) {
                m_option240->SetGuide(m_decide_guide268, 0, 0);
            } else {
                m_option240->SetGuide(m_setting_guide26c, 0, 0);
            }
        } else if (sub_140619a90()) {
            m_index248 = m_option240->PlaySettingPushUp();
            PlayIndexedMenuSound(3);
            if (m_option240->PlaySettingPushDecide()) {
                m_option240->SetGuide(m_decide_guide268, 0, 0);
            } else {
                m_option240->SetGuide(m_setting_guide26c, 0, 0);
            }
        } else {
            if (sub_1406199d0()) {
                const int item = m_option240->PlaySettingPushRight();
                if (item >= 0) {
                    *m_values250[m_index248] = item;
                    PlayIndexedMenuSound(4);
                }
            } else if (sub_140619880()) {
                const int item = m_option240->PlaySettingPushLeft();
                if (item >= 0) {
                    *m_values250[m_index248] = item;
                    PlayIndexedMenuSound(4);
                }
            }
        }
    }
    if (is_closed) {
        SetMenuFlagMask(4, is_decided);
        SetState(&DArtOptionPlaySetting::StateEnd);
    }
}

void DArtOptionPlaySetting::StateEnd() {
    if (GetPrevCount() == 0) {
        m_option240->End();
        m_option240->FadeEnd();
        m_option240->SetGuide(0, 0, 0);
    }
    if (m_option240->IsEnded()) {
        SetMenuFlagMask(1, 1);
        SetState(nullptr);
    }
}
}}}  // namespace XG::Game::Menu
