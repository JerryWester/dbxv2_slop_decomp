#include "XG/Heap.h"
#include "Game/Menu/OsqArchive.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/MenuPad.h"
#include "Game/Menu/OsqSound.h"

namespace XG { namespace Game { namespace Menu {
// The movements of the map between its four positions.
enum OsqArchiveMovement {
    kDown0To1,
    kDown1To2,
    kDown2To3,
    kUp3To2,
    kUp2To1,
    kUp1To0,
    kMovementNone,
};

OsqArchive::OsqArchive() {
    m_is_requested48 = 0;
    m_is_loaded4c = 0;
    m_is_choosing_done50 = 0;
    m_is_chosen54 = 0;
    m_choice58 = kChoiceNone;
    m_is_cancelled5c = 0;
    m_is_hidden60 = 1;
    m_sound1390 = nullptr;
    m_guide1b10 = nullptr;
    m_chapter1b18 = 0;
    m_column1b1c = 0;
    m_movement1b2c = kMovementNone;
    m_position1b20 = 0;
    m_target1b24 = 0;
    m_shows_arrows1b28 = 1;
    m_stage1b30 = 5;
}

inline OsqArchive::~OsqArchive() {
    Unload();
}

// The row of a chapter on the map.
static inline unsigned int GetRow(unsigned int chapter) {
    if (chapter == 0) {
        return 0;
    }
    if (chapter == 1 || chapter == 2) {
        return 1;
    }
    if (chapter == 3 || chapter == 4) {
        return 2;
    }
    if (chapter == 5 || chapter == 6) {
        return 3;
    }
    return chapter == 7 ? 4 : 5;
}

// The position of the map after a movement.
static inline unsigned int GetPosition(int movement) {
    switch (movement) {
    case kDown0To1:
        return 1;
    case kDown1To2:
        return 2;
    case kDown2To3:
        return 3;
    case kUp3To2:
        return 2;
    case kUp2To1:
        return 1;
    case kUp1To0:
        return 0;
    default:
        return 0;
    }
}

void OsqArchive::UpdateScroll() {
    const unsigned int row = GetRow(m_chapter1b18);
    if (row < m_target1b24) {
        m_target1b24 = row;
    } else if (row > m_target1b24 + 2) {
        m_target1b24 = row - 2;
    }
    if (!m_ui2_1640.IsScrolled(m_movement1b2c)) {
        return;
    }
    const unsigned int position = GetPosition(m_movement1b2c);
    if (m_position1b20 != position) {
        if (m_shows_arrows1b28) {
            switch (m_movement1b2c) {
            case kDown0To1:
                m_ui1_13a0.ArrowSetShow(0, 1, 0);
                break;
            case kDown2To3:
                m_ui1_13a0.ArrowSetShow(1, 0, 0);
                break;
            case kUp3To2:
                m_ui1_13a0.ArrowSetShow(1, 1, 0);
                break;
            case kUp1To0:
                m_ui1_13a0.ArrowSetShow(0, 0, 0);
                break;
            }
        }
        m_position1b20 = position;
    } else if (m_is_chosen54 && m_shows_arrows1b28) {
        if (m_movement1b2c != kUp1To0) {
            m_ui1_13a0.ArrowSetShow(0, 0, 0);
        }
        if (m_movement1b2c != kDown2To3) {
            m_ui1_13a0.ArrowSetShow(1, 0, 0);
        }
        m_shows_arrows1b28 = 0;
    } else if (!m_is_chosen54 && !m_shows_arrows1b28 && !m_is_cancelled5c) {
        if (m_movement1b2c != kUp1To0) {
            m_ui1_13a0.ArrowSetShow(0, 1, 0);
        }
        if (m_movement1b2c != kDown2To3) {
            m_ui1_13a0.ArrowSetShow(1, 1, 0);
        }
        m_shows_arrows1b28 = 1;
    }
    if (m_target1b24 != m_position1b20) {
        if (m_target1b24 < m_position1b20) {
            switch (m_position1b20) {
            case 1:
                m_movement1b2c = kUp1To0;
                break;
            case 2:
                m_movement1b2c = kUp2To1;
                break;
            case 3:
                m_movement1b2c = kUp3To2;
                break;
            default:
                m_movement1b2c = kUp1To0;
                break;
            }
            if (m_shows_arrows1b28) {
                m_ui1_13a0.ArrowPush(0);
            }
        } else {
            switch (m_position1b20) {
            case 0:
                m_movement1b2c = kDown0To1;
                break;
            case 1:
                m_movement1b2c = kDown1To2;
                break;
            case 2:
                m_movement1b2c = kDown2To3;
                break;
            default:
                m_movement1b2c = kDown2To3;
                break;
            }
            if (m_shows_arrows1b28) {
                m_ui1_13a0.ArrowPush(1);
            }
        }
        m_ui2_1640.Scroll(m_movement1b2c, 0);
    }
}

void OsqArchive::UpdateStage() {
    const int stage = m_param68.GetStage(m_chapter1b18);
    if (stage != m_stage1b30) {
        if (m_ui2_1640.StageIsChanged()) {
            m_ui2_1640.StageChangeStart(m_stage1b30, stage, 0);
            m_stage1b30 = stage;
        }
    }
}

void OsqArchive::Draw(Eva::EmDrawContext* ctx) {
    if (m_is_hidden60) {
        return;
    }
    OggyBase& ui3 = m_ui3_18f0;
    ui3.vf11(ctx);
    OggyBase& ui2 = m_ui2_1640;
    ui2.vf11(ctx);
    OggyBase& ui1 = m_ui1_13a0;
    ui1.vf11(ctx);
    if (m_guide1b10 != nullptr) {
        m_guide1b10->vf11(ctx);
    }
}

void OsqArchive::Load() {
    Unload();
    m_is_requested48 = 1;
    m_is_loaded4c = 0;
    SetState(&OsqArchive::StateLoad);
}

void OsqArchive::Unload() {
    m_ui3_18f0.Unload();
    m_ui2_1640.Unload();
    m_ui1_13a0.Unload();
    if (m_guide1b10 != nullptr) {
        delete m_guide1b10;
        m_guide1b10 = nullptr;
    }
    m_is_requested48 = 0;
    m_is_loaded4c = 0;
    m_is_choosing_done50 = 0;
    m_is_chosen54 = 0;
    m_choice58 = kChoiceNone;
    m_is_cancelled5c = 0;
    m_is_hidden60 = 1;
    SetState(nullptr);
}

unsigned int OsqArchive::GetChapter() {
    return m_chapter1b18;
}

int OsqArchive::IsChosen() {
    if (m_is_cancelled5c) {
        return 0;
    }
    return m_is_chosen54;
}

void OsqArchive::Resume() {
    if (!m_is_cancelled5c && m_is_chosen54) {
        m_is_choosing_done50 = 0;
        m_is_chosen54 = 0;
        m_choice58 = kChoiceNone;
        sub_140632cf0(m_chapter1b18, m_chapter1b18);
        m_guide1b10->SetGuide(0x9f, 0, 0);
    }
}

void OsqArchive::StateFinish() {
    m_is_hidden60 = 1;
    SetState(nullptr);
}

void OsqArchive::StateLoad() {
    if (GetPrevCount() == 0) {
        m_ui1_13a0.Load();
        m_ui2_1640.Load();
        m_ui3_18f0.Load();
        if (m_guide1b10 != nullptr) {
            delete m_guide1b10;
            m_guide1b10 = nullptr;
        }
        m_guide1b10 = XG_NEW ButtonGuide();
    }
    OggyBase& ui1 = m_ui1_13a0;
    ui1.vf09(Common::GetFrameDelta());
    OggyBase& ui2 = m_ui2_1640;
    ui2.vf09(Common::GetFrameDelta());
    OggyBase& ui3 = m_ui3_18f0;
    ui3.vf09(Common::GetFrameDelta());
    if (m_ui1_13a0.IsLoaded() && m_ui2_1640.IsLoaded() && m_ui3_18f0.IsLoaded() &&
        m_guide1b10->vf07()) {
        m_is_requested48 = 0;
        m_is_loaded4c = 1;
        Finish();
    }
}

void OsqArchive::StateStart() {
    if (GetPrevCount() == 0) {
        m_ui1_13a0.RateStart(0);
        m_ui1_13a0.ArrowSetShow(0, 0, 1);
        m_ui1_13a0.ArrowSetShow(1, 1, 1);
        m_ui1_13a0.ArrowStart(0);
        m_shows_arrows1b28 = 1;
        m_ui1_13a0.MaskStart(0);
        m_ui2_1640.Start(0);
        m_ui3_18f0.Start(0);
    }
    OggyBase& ui1 = m_ui1_13a0;
    ui1.vf09(Common::GetFrameDelta());
    OggyBase& ui2 = m_ui2_1640;
    ui2.vf09(Common::GetFrameDelta());
    OggyBase& ui3 = m_ui3_18f0;
    ui3.vf09(Common::GetFrameDelta());
    if (static_cast<unsigned int>(GetPrevCount()) >= 2 && m_ui1_13a0.RateIsStarted() &&
        m_ui1_13a0.ArrowIsStarted() && m_ui1_13a0.MaskIsStarted() && m_ui2_1640.IsStarted() &&
        m_ui3_18f0.IsStarted()) {
        SetState(&OsqArchive::StateChoose);
    }
}

void OsqArchive::StateEndBack() {
    if (GetPrevCount() == 0) {
        m_ui1_13a0.MaskEnd(0);
        m_ui3_18f0.End(0);
    }
    UpdateScroll();
    UpdateStage();
    OggyBase& ui1 = m_ui1_13a0;
    ui1.vf09(Common::GetFrameDelta());
    OggyBase& ui2 = m_ui2_1640;
    ui2.vf09(Common::GetFrameDelta());
    OggyBase& ui3 = m_ui3_18f0;
    ui3.vf09(Common::GetFrameDelta());
    if (static_cast<unsigned int>(GetPrevCount()) >= 2 && m_ui1_13a0.MaskIsEnded() &&
        m_ui3_18f0.IsEnded()) {
        SetState(&OsqArchive::StateFinish);
    }
}

void OsqArchive::StateEnd() {
    if (GetPrevCount() == 0) {
        m_ui1_13a0.RateEnd(0);
        m_ui1_13a0.ArrowEnd(0);
        m_ui2_1640.End(0);
        if (m_sound1390 != nullptr) {
            m_sound1390->PlaySe(1);
        }
        m_guide1b10->SetGuide(0, 0, 0);
    }
    UpdateScroll();
    UpdateStage();
    OggyBase& ui1 = m_ui1_13a0;
    ui1.vf09(Common::GetFrameDelta());
    OggyBase& ui2 = m_ui2_1640;
    ui2.vf09(Common::GetFrameDelta());
    OggyBase& ui3 = m_ui3_18f0;
    ui3.vf09(Common::GetFrameDelta());
    if (static_cast<unsigned int>(GetPrevCount()) >= 2 && m_ui1_13a0.RateIsEnded() &&
        m_ui1_13a0.ArrowIsEnded() && m_ui2_1640.IsEnded()) {
        SetState(&OsqArchive::StateEndBack);
    }
}

void OsqArchive::StateChoose() {
    if (GetPrevCount() == 0) {
        sub_140632cf0(m_chapter1b18, static_cast<unsigned int>(-1));
        m_guide1b10->SetGuide(0x9f, 0, 0);
    }
    if (!m_is_choosing_done50) {
        unsigned int chapter = m_chapter1b18;
        if (m_choice58 < kChoiceNone) {
            m_is_choosing_done50 = 1;
            m_choice58 = kChoiceLeave;
            m_ui2_1640.QuestTitleSetState(m_chapter1b18, 0);
            m_ui2_1640.QuestBackSetState(m_chapter1b18, 0);
        } else if (IsDecidePressed()) {
            m_is_choosing_done50 = 1;
            m_choice58 = kChoiceDecide;
            m_ui2_1640.QuestTitlePushStart(m_chapter1b18);
            m_ui2_1640.QuestBackPushStart(m_chapter1b18);
            m_ui2_1640.PlaySound0();
        } else if (IsCancelPressed()) {
            m_ui2_1640.PlaySound1();
            m_is_cancelled5c = 1;
        } else if (IsButton40000Pressed()) {
            m_is_choosing_done50 = 1;
            m_choice58 = kChoiceButton40000;
            m_ui2_1640.QuestTitleSetState(m_chapter1b18, 0);
            m_ui2_1640.QuestBackSetState(m_chapter1b18, 0);
            m_ui2_1640.PlaySound0();
        } else if (sub_140631bd0(&chapter, &m_column1b1c)) {
            const unsigned int new_chapter = chapter;
            sub_140632cf0(new_chapter, m_chapter1b18);
            m_chapter1b18 = new_chapter;
            m_ui2_1640.PlaySound3();
        }
    } else if (!m_is_chosen54 && !m_is_cancelled5c) {
        if (m_choice58 != kChoiceDecide || (m_ui2_1640.QuestTitleIsPushed(m_chapter1b18) &&
                                            m_ui2_1640.QuestBackIsPushed(m_chapter1b18))) {
            m_is_chosen54 = 1;
            m_guide1b10->SetGuide(0, 0, 0);
        }
    }
    UpdateScroll();
    UpdateStage();
    OggyBase& ui1 = m_ui1_13a0;
    ui1.vf09(Common::GetFrameDelta());
    OggyBase& ui2 = m_ui2_1640;
    ui2.vf09(Common::GetFrameDelta());
    OggyBase& ui3 = m_ui3_18f0;
    ui3.vf09(Common::GetFrameDelta());
    if (m_is_cancelled5c) {
        SetState(&OsqArchive::StateEnd);
    }
}

void OsqArchive::RequestLeave() {
    if (m_is_cancelled5c || !m_is_chosen54) {
        m_choice58 = kChoiceLeave;
    }
}
}}}  // namespace XG::Game::Menu
