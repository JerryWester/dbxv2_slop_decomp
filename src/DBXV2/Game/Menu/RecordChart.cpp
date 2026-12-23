#include "XG/Heap.h"
#include "Game/Menu/RecordChart.h"
#include "Eva/EmDrawContext.h"
#include "GE/Device.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Common/OggyLibraryBase.h"
#include "Game/Menu/OggyBaseSe.h"
#include <cstring>

// Some SDK header defines this as struct.
#undef interface

extern "C" {
__declspec(dllimport) void* IggyPlayerCreateFastNameUTF8(void* player, const char* name, int length);
__declspec(dllimport) int IggyPlayerCallFunctionRS(void* player, void* result, void* function, int count,
                                                   const void* arguments);
__declspec(dllimport) void IggyPlayerDraw(void* player);
}

// Out of line in retail.
namespace std {
extern template vector<int>::~vector();
extern template vector<short>::~vector();
}

namespace XG { namespace Game { namespace Menu {
extern const char* g_record_chart_file_1414bcdd8;  // "data/ui/iggy/PLAYERDATA_CHART.iggy"

RecordChart::RecordChart(int mode) : OggyBase(1, kSlotCount), m_mode1e0(mode), m_is_ready1e4(0), m_library260(nullptr) {
    memset(m_marks218, 0, sizeof(m_marks218));
    SetSourceCharacterFile(0, g_record_chart_file_1414bcdd8, 1, 1);
    SetFileIndices(0, -1);
    OggyBase::vf05();
    m_library260 = XG_NEW Common::OggyLibraryBase();
    m_library260->SetFiles("data/ui/iggy/CMN_CHART.iggy", "data/ui/iggy/CMN_CHART.iggytex", 1, 1);
    m_library260->RequestFiles();
    SetIntegerSlotValue(kSlotVisible, 1);
    SetMenuFlagMask(1, 1);
    SetMenuFlagMask(2, 1);
}

// Expanded in the deleting destructor.
inline RecordChart::~RecordChart() {
    ReleaseUiMovie();
    if (m_library260) {
        delete m_library260;
        m_library260 = nullptr;
    }
}

void RecordChart::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    if (static_cast<int>(event->first_number) == 0) m_is_ready1e4 = 1;
}

void RecordChart::SendAxis(int index) {
    SetIntegerSlotValue(kSlotValues + index, m_values1e8[index]);
    SetIntegerSlotValue(kSlotMarks + index, m_marks218[index] != 0);
}

void RecordChart::SelectAxis(int value) {
    m_changes248.clear();
    m_changes248.reserve(kAxisCount);
    for (int i = 0; i < kAxisCount; ++i) m_changes248.push_back(0);
    for (int i = 0; i < kAxisCount; ++i) {
        if (m_changes248.size() > i) SetIntegerSlotValue(kSlotChanges + i, m_changes248[i]);
    }
    m_changes248.clear();
    SetIntegerSlotValue(kSlotSelection, value);
}

void RecordChart::vf11(Eva::EmDrawContext* context) {
    if (IsSuspended() || !m_ui40) return;
    RecordChart** payload = static_cast<RecordChart**>(
        context->GetGeDevice()->AllocCommandBuffer(sizeof(RecordChart*), sizeof(RecordChart*)));
    *payload = this;
    m_ui40->DrawRegion(context, DrawChart, payload, nullptr, nullptr, 0, 0, nullptr);
}

void RecordChart::DrawChart(void* player, void* payload) {
    if ((*static_cast<RecordChart**>(payload))->m_is_ready1e4) {
        IggyPlayerCallFunctionRS(player, nullptr, IggyPlayerCreateFastNameUTF8(player, "RenderChart", 11), 0, nullptr);
        IggyPlayerDraw(player);
    }
}

void RecordChart::sub_1405b2a10() {
    if (IsSuspended() || GetMenuFlag1()) return;
    if (m_ui40) {
        SetIntegerSlotValue(kSlotClose, 1);
    } else {
        SetMenuFlagMask(1, 1);
    }
    SetMenuFlagMask(2, 1);
}

void RecordChart::sub_1405b2a70() {
    if (IsSuspended() || GetMenuFlag1()) {
        ReleaseUiMovie();
        m_is_ready1e4 = 0;
    }
    SetMenuFlagMask(1, 0);
    SetMenuFlagMask(2, 0);
}

void RecordChart::SendAll() {
    for (int i = 0; i < kAxisCount; ++i) SetIntegerSlotValue(kSlotValues + i, m_values1e8[i]);
    SendMarks();
}

void RecordChart::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (!m_ui40) {
        if (GetMenuFlag1() || !OggyBase::vf07() || !m_library260->IsLoaded()) return;
        m_library260->Register("../../COMMON/swf/CMN_CHART.swf");
        OggyBase::vf08(0, -1, -1);
        m_ui40->interface->refresh_slot31(m_ui40);
        for (int i = 0; i < kAxisCount; ++i) SetIntegerSlotValue(kSlotValues + i, m_values1e8[i]);
        SendMarks();
        SetIntegerSlotValue(kSlotMode, m_mode1e0);
        return;
    }
    if (m_mode1e0 == kModeAnimated && m_is_ready1e4 && !m_slots160[kSlotValues].pending) {
        if (!m_next_values200.empty()) {
            SendValues(m_next_values200);
            m_next_values200.clear();
        }
        SendMarks();
        if (!m_changes248.empty()) {
            SendChanges(m_changes248);
            m_changes248.clear();
        }
    }
    OggyBase::vf09(elapsed);
}

void RecordChart::MakePlayer(const RecordChartAvatar* avatar, Battle::Core::MainSystemPlayer* player) {
    player->Clear();
    player->m_chara00 = avatar->race0f8 + 100;
    player->m_costume04 = 0;
    player->m_level20 = avatar->level15e;
    player->m_healthPoints24 = avatar->health14e;
    player->m_kiPoints26 = avatar->ki150;
    player->m_staminaPoints2e = avatar->stamina152;
    player->m_basicPoints28 = avatar->basic154;
    player->m_strikePoints2a = avatar->strike156;
    player->m_kiBlastPoints2c = avatar->ki_blast158;
    player->m_valuesa0[0] = avatar->parts0ec[0];
    player->m_valuesa0[1] = avatar->parts0ec[1];
    player->m_valuesa0[2] = avatar->parts0ec[2];
    player->m_valuesa0[3] = avatar->parts0ec[3];
    player->m_valueb4 = avatar->super_soul0f6;
    player->m_valuec0 = avatar->value138;
    player->m_bodyPartSet30 = avatar->body0fa;
}

void RecordChart::SendMarks() {
    for (int i = 0; i < kAxisCount; ++i) SetIntegerSlotValue(kSlotMarks + i, m_marks218[i] != 0);
}

void RecordChart::SendValues(const std::vector<short>& values) {
    for (int i = 0; i < kAxisCount; ++i) SetIntegerSlotValue(kSlotValues + i, values[i]);
}

void RecordChart::SendChanges(const std::vector<int>& changes) {
    for (int i = 0; i < kAxisCount; ++i) {
        if (changes.size() > i) SetIntegerSlotValue(kSlotChanges + i, changes[i]);
    }
}
}}}  // namespace XG::Game::Menu
