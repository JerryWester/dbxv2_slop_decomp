#include "Game/Menu/RecordEmotion.h"

extern template void std::vector<XG::Game::Menu::RecordEmotion518Elem>::_Tidy();

namespace XG {
namespace Game {
namespace Menu {

RecordEmotion::~RecordEmotion() {
    g_record_sys_8310->Func828C70();
    RecordSaveData* save = g_record_sys_8310->GetSaveData();

    for (int i = 0; i < m_vec1f8.size(); ++i) {
        if (m_vec1f8[i].m_unk04 == 0) {
            save->Func8375D0(i, m_vec1f8[i].m_unk0c == 0);
        }
    }

    for (int i = 0; i < m_vec210.size(); ++i) {
        if (m_vec210[i].m_unk08 != 0 && m_vec210[i].m_unk04 == 0) {
            save->Func837530(i, m_vec210[i].m_unk0c == 0);
        }
    }

    m_vec1f8.clear();
    m_vec210.clear();
    m_vec518.clear();

    Func66DBD0();

    if (m_sub4d8 != nullptr) {
        delete m_sub4d8;
        m_sub4d8 = nullptr;
    }

    Battle::ReleaseCharacterFiles(&m_char_files);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
