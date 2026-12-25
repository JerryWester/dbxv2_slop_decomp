#include "Game/Menu/Quest.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/CharaNames.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Menu/MenuPad.h"
#include "Job/Functor.h"

namespace std {
extern template void vector<int>::_Tidy();
extern template void vector<XG::Game::Menu::QuestSortEntry*>::_Tidy();
// Its other user, the constructor of Quest, is not part of the unit.
template vector<vector<XG::Game::Menu::QuestSortEntry*>>::~vector();
}

namespace XG { namespace Job {
inline Helper::~Helper() { Clear(); }
}}

namespace XG { namespace Game { namespace Menu {

IconTexts::~IconTexts() {}

Quest::~Quest() {
    if (m_popup1aa0 != nullptr) {
        delete m_popup1aa0;
        m_popup1aa0 = nullptr;
    }
    if (m_popup1ab0 != nullptr) {
        delete m_popup1ab0;
        m_popup1ab0 = nullptr;
    }
    if (m_popup1ac0 != nullptr) {
        delete m_popup1ac0;
        m_popup1ac0 = nullptr;
    }
    Unload();
}

int Quest::GetFigureName(int, int chara, int costume, int variant) {
    struct Entry {
        int chara;
        int costume;
        int variant;
        int name;
    };
    const int wanted = variant >= 0 ? variant : -1;
    const Entry entries[] = {
        {CharCodeToId("TRX"), 4, -1, 1},
        {CharCodeToId("GOK"), 18, -1, 1},
        {CharCodeToId("GOK"), 14, -1, 2},
        {CharCodeToId("GHL"), 3, -1, 2},
        {CharCodeToId("GHL"), 5, -1, 3},
        {CharCodeToId("YMC"), 2, 401, 1},
        {CharCodeToId("SBM"), 0, -1, 1},
        {CharCodeToId("SBM"), 1, -1, 2},
        {CharCodeToId("SBM"), 2, -1, 3},
        {CharCodeToId("SBM"), 4, -1, 4},
        {CharCodeToId("SBM"), 5, -1, 5},
        {CharCodeToId("VGT"), 14, 100, 1},
        {CharCodeToId("VGT"), 0, -1, 2},
        {CharCodeToId("VGT"), 16, -1, 3},
        {CharCodeToId("APL"), 0, -1, 1},
        {CharCodeToId("APL"), 1, -1, 2},
        {CharCodeToId("APL"), 3, -1, 3},
        {CharCodeToId("APL"), 4, -1, 4},
        {CharCodeToId("GNY"), 2, -1, 1},
        {CharCodeToId("RSB"), 1, -1, 1},
        {CharCodeToId("RSB"), 2, -1, 2},
        {CharCodeToId("RSB"), 3, -1, 3},
        {CharCodeToId("CL4"), 3, 401, 1},
        {CharCodeToId("BUS"), 2, 401, 1},
        {CharCodeToId("VDL"), 4, -1, 1},
        {CharCodeToId("BDK"), 3, -1, 1},
        {CharCodeToId("BDK"), 5, -1, 2},
        {CharCodeToId("BRL"), 2, 401, 1},
        {CharCodeToId("SD1"), 1, 401, 1},
        {CharCodeToId("MIR"), 1, 401, 1},
        {CharCodeToId("GFR"), 1, 401, 1},
        {CharCodeToId("COL"), 1, -1, 1},
        {CharCodeToId("COL"), 2, 401, 2},
        {CharCodeToId("DBR"), 1, -1, 1},
    };
    for (int i = 0; i < static_cast<int>(sizeof(entries) / sizeof(entries[0])); ++i) {
        const Entry& entry = entries[i];
        if (entry.chara == chara && entry.costume == costume && entry.variant == wanted) return entry.name;
    }
    return 0;
}

void Quest::GetTitle(int* value, int* title) {
    switch (m_kind_a0) {
    case 0:
        *value = 1;
        *title = 0x19;
        return;
    case 2:
        *value = 0x29;
        *title = 0x1a;
        return;
    case 4:
        *value = 0x33;
        *title = m_sub_kind_a8 < 0 ? 0x70 : 0x6f;
        return;
    case 10:
        switch (m_sub_kind_a8) {
        case 1:
            *value = 0x38;
            *title = 0x6e;
            return;
        case 2:
            *value = 0x39;
            *title = 0x6c;
            return;
        case 0:
            *value = -1;
            *title = -1;
            return;
        case 3:
            *value = -1;
            *title = -1;
            return;
        case 4:
            *value = 0x36;
            *title = 0x6d;
            return;
        }
        break;
    case 12:
        *value = 0x37;
        *title = 0x6b;
        return;
    case 24:
        *value = 0x67;
        *title = 0x8b;
        return;
    case 25:
        *value = 0x68;
        *title = 0x90;
        return;
    case 28:
        *value = 0x69;
        *title = 0x93;
        return;
    case 32:
        *value = 0x6a;
        *title = 0x9e;
        return;
    case 33:
        *value = 0x6b;
        switch (m_sub_kind_a8) {
        case 0:
            *title = 0xa0;
            break;
        case 1:
            *title = 0xa1;
            break;
        case 2:
            *title = 0xa2;
            break;
        }
        return;
    }
    *value = -1;
    *title = -1;
}

int Quest::GetValue1ad0() { return m_unk1ad0; }

int Quest::GetKindFlag() {
    const int flags[KIND_NUM] = {
        1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1,
        1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 0, 0, 1, 1, 0,
    };
    return m_kind_a0 < KIND_NUM ? flags[m_kind_a0] : 0;
}

int Quest::GetOtherKindFlag() {
    if (m_kind_a0 == 33 && m_sub_kind_a8 == 2) return 0;
    const int flags[KIND_NUM] = {
        0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1,
        1, 0, 1, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0,
    };
    return m_kind_a0 < KIND_NUM ? flags[m_kind_a0] : 0;
}

int Quest::IsKind20To23(int kind) { return kind >= 20 && kind <= 23; }

void Quest::Draw(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(0x2b);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
    device->SetPriorityUser(1);
    device->ApplyPriority();
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    m_ui150.vf11(context);
    if (m_movie1a58 != nullptr) m_movie1a58->vf11(context);
    if (m_movie1a60 != nullptr && m_is_shown1a68 != 0) m_movie1a60->vf11(context);
    device->PushPriority();
    device->SetPriorityUser(4);
    device->ApplyPriority();
    if (m_popup1aa0 != nullptr) m_popup1aa0->vf11(context);
    if (m_popup1ab0 != nullptr) m_popup1ab0->vf11(context);
    if (m_popup1ac0 != nullptr) m_popup1ac0->vf11(context);
    device->PopPriority();
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    device->PopPriority();
}

void Quest::StateSelect() {
    if (m_is_active1acc == 0) {
        m_ui150.vf09(Common::GetFrameDelta());
        return;
    }
    const unsigned int num = static_cast<unsigned int>(m_lines100.size());
    int cursor = m_cursor130;
    int is_decided = 0;
    int is_cancelled = 0;
    m_repeat_time1a70 += Common::GetFrameDelta();
    int can_move = 0;
    if (m_repeat_time1a70 > m_repeat_wait1a74) can_move = 1;
    if (IsDecidePressed()) {
        is_decided = 1;
    } else if (IsCancelPressed()) {
        is_cancelled = 1;
    } else if (IsDownRepeated() && can_move) {
        cursor = (cursor + 1) % num;
        m_repeat_time1a70 = 0.0f;
    } else if (IsUpRepeated() && can_move) {
        cursor = (cursor - 1 + num) % num;
        m_repeat_time1a70 = 0.0f;
    }
    if (cursor != m_cursor130) {
        m_ui150.ListSetState(m_cursor130, 0);
        m_ui150.ListSetState(cursor, 1);
        m_cursor130 = cursor;
        m_ui150.PlaySound3();
    }
    if (is_decided) {
        m_is_decided_b0 = 1;
        m_ui150.PlaySound0();
        SetState(&Quest::StateListEnd);
    } else if (is_cancelled) {
        m_is_decided_b0 = 0;
        m_ui150.ListSetState(m_cursor130, 0);
        m_ui150.PlaySound1();
        SetState(&Quest::StateListEnd);
    }
    m_ui150.vf09(Common::GetFrameDelta());
}

}}}  // namespace XG::Game::Menu

namespace XG { namespace Job {
// Its callers are not part of the unit.
template HandlePrefix* Helper::RegisterJob<Game::Menu::Quest>(QueuePrefix*, Game::Menu::Quest*,
                                                              void (Game::Menu::Quest::*)(HandlePrefix*), void*);
}}
