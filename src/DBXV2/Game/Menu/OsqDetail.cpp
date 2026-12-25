#include "XG/Heap.h"
#include "Game/Menu/OsqDetail.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CQuestSort.h"
#include "Game/Menu/MenuPad.h"

namespace XG { namespace Game { namespace Menu {
int sub_14066d5d0(OggyBase* self);  // whether the movie accepts input

// GUESS: name. The part of an entry of the quest tables that is read here.
struct QuestSortEntryNumber {
    unsigned char unknown00[0x0c];
    int number;
};

OsqDetail::OsqDetail() {
    m_is_requested48 = 0;
    m_unknown4c = 0;
    m_unknown50 = 0;
    m_is_hidden54 = 1;
    m_quest1380 = 0;
    m_y1670 = 0.0f;
    m_uses_guide1674 = 0;
    m_guide1678 = nullptr;
    m_tab1680 = 0;
    m_unknown1684 = 0;
    m_scroll1688 = 0;
    m_menu16a8 = nullptr;
    m_unknown16b0 = 0;
    m_menu16b8 = nullptr;
    m_unknown16c0 = -1;
    m_menu16c8 = nullptr;
}

inline OsqDetail::~OsqDetail() {
    if (m_menu16a8 != nullptr) {
        delete m_menu16a8;
        m_menu16a8 = nullptr;
    }
    if (m_menu16b8 != nullptr) {
        delete m_menu16b8;
        m_menu16b8 = nullptr;
    }
    if (m_menu16c8 != nullptr) {
        delete m_menu16c8;
        m_menu16c8 = nullptr;
    }
    Unload();
}

void OsqDetail::UpdateLines() {
    for (unsigned int i = 0; i < m_ui1390.Detail2GetSubLineCount(); ++i) {
        const unsigned int line = m_scroll1688 + i;
        if (line >= static_cast<unsigned int>(m_lines1690.size())) {
            m_ui1390.Detail2SetSubContent(i, 0, L"", 0);
        } else {
            m_ui1390.Detail2SetSubContent(i, 1, m_lines1690[line].text, m_lines1690[line].flag);
        }
    }
    if (m_lines1690.size() > m_ui1390.Detail2GetSubLineCount()) {
        m_ui1390.Detail2SetSubScroll(m_scroll1688,
                                     m_lines1690.size() - m_ui1390.Detail2GetSubLineCount());
    } else {
        m_ui1390.Detail2SetSubScroll(0, 0);
    }
}

void OsqDetail::UpdateTab() {
    if (!sub_14066d5d0(&m_ui1390)) {
        return;
    }
    const unsigned int old_tab = m_tab1680;
    if (IsPreviousPressed()) {
        m_tab1680 = (m_tab1680 + kTabCount - 1) % kTabCount;
        m_ui1390.TabSetButtonStateL(1);
        m_ui1390.PlaySound4();
    }
    if (IsNextPressed()) {
        m_tab1680 = (m_tab1680 + 1) % kTabCount;
        m_ui1390.TabSetButtonStateR(1);
        m_ui1390.PlaySound4();
    }
    if (m_tab1680 != old_tab) {
        for (unsigned int i = 0; i < kTabCount; ++i) {
            m_ui1390.TabSetState(i, i == m_tab1680);
        }
        m_ui1390.PlaySound4();
    }
}

void OsqDetail::Draw(Eva::EmDrawContext* ctx) {
    if (m_is_hidden54) {
        return;
    }
    m_ui1390.SetPosition(0.0f, m_y1670);
    OggyBase& ui = m_ui1390;
    ui.vf11(ctx);
    if (m_guide1678 != nullptr) {
        m_guide1678->vf11(ctx);
    }
    if (m_menu16a8 != nullptr) {
        m_menu16a8->vf11(ctx);
    }
    if (m_menu16b8 != nullptr) {
        m_menu16b8->vf11(ctx);
    }
    if (m_menu16c8 != nullptr) {
        m_menu16c8->vf11(ctx);
    }
}

void OsqDetail::Load() {
    Unload();
    m_is_requested48 = 1;
    m_unknown4c = 0;
    SetState(&OsqDetail::sub_1406373e0);
}

void OsqDetail::Unload() {
    m_ui1390.Unload();
    m_uses_guide1674 = 0;
    if (m_guide1678 != nullptr) {
        delete m_guide1678;
        m_guide1678 = nullptr;
    }
    m_tab1680 = 0;
    m_unknown1684 = 0;
    m_scroll1688 = 0;
    std::vector<Line>().swap(m_lines1690);
    m_is_requested48 = 0;
    m_unknown4c = 0;
    m_unknown50 = 0;
    m_is_hidden54 = 1;
    SetState(nullptr);
}

void OsqDetail::StateFinish() {
    m_is_hidden54 = 1;
    SetState(nullptr);
}

void OsqDetail::StateEnd() {
    if (GetPrevCount() == 0) {
        m_ui1390.End(0);
        if (m_uses_guide1674) {
            m_guide1678->SetGuide(0, 0, 0);
        }
    }
    OggyBase& ui = m_ui1390;
    ui.vf09(Common::GetFrameDelta());
    if (m_ui1390.IsEnded()) {
        SetState(&OsqDetail::StateFinish);
    }
}

void OsqDetail::StateDetailEnd() {
    if (GetPrevCount() == 0) {
        m_ui1390.DetailEnd(0);
    }
    UpdateTab();
    OggyBase& ui = m_ui1390;
    ui.vf09(Common::GetFrameDelta());
    if (m_ui1390.DetailIsEnded()) {
        SetState(&OsqDetail::sub_140637f20);
    }
}

void OsqDetail::Open(const OsqViewParam& param, int quest, float y, int uses_guide) {
    m_param58.Copy(param);
    m_quest1380 = quest;
    m_y1670 = y;
    m_uses_guide1674 = uses_guide;
    m_unknown50 = 0;
    m_is_hidden54 = 0;
    SetState(&OsqDetail::sub_140637710);
}

int OsqDetail::GetQuestNumber() {
    int number = m_quest1380;
    const QuestSortEntry* entry = CQuestSort::Get()->GetOsq(m_quest1380);
    if (entry != nullptr) {
        number = reinterpret_cast<const QuestSortEntryNumber*>(entry)->number;
    }
    return number;
}
}}}  // namespace XG::Game::Menu
