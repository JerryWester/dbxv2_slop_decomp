#include "XG/Heap.h"
#include "Game/Menu/PopupEventScore.h"
#include "Game/Common/Message/File.h"

namespace XG { namespace Game { namespace Menu {
extern const char* g_popup_event_score_files_1414bfb30[2];  // the movie and its textures

PopupEventScore::PopupEventScore() : OggyBaseSe(2, 7), m_is_set1f0(0) {
    for (int i = 0; i < 2; ++i) SetSourceCharacterFile(i, g_popup_event_score_files_1414bfb30[i], 1, 0);
    SetFileIndices(0, 1);
    OggyBase::vf05();
}

void PopupEventScore::SetScore(int value0, int value1, int value2, const Common::Message::MsgData* messages) {
    typedef Common::Message::MsgData MsgData;
    const wchar_t* label0 = MsgData::ResolveTextW(messages, L"RES_STR_26_000", 0);
    const wchar_t* label1 = MsgData::ResolveTextW(messages, L"RES_STR_27_000", 0);
    const wchar_t* label2 = MsgData::ResolveTextW(messages, L"RES_STR_28_000", 0);
    SetIntegerSlotValue(0, value0);
    SetIntegerSlotValue(1, value1);
    SetIntegerSlotValue(2, value2);
    SetWideStringSlotValue(3, label0);
    SetWideStringSlotValue(4, label1);
    SetWideStringSlotValue(5, label2);
    m_is_set1f0 = 1;
}

void PopupEventScore::vf09(float elapsed) {
    if (!m_ui40) {
        if (OggyBase::vf07()) OggyBase::vf08(1, 0xffffffff, 0xffffffff);
    } else if (m_is_set1f0) {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
