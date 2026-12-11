#include "Game/Menu/RecordEmblem.h"

namespace XG {
namespace Game {
namespace Menu {

RecordEmblem::~RecordEmblem() {
    EmblemSaveSync* sync = g_emblem_sys_8310->Func828C70();
    EmblemTable1* tbl1 = sync->GetTable1();
    EmblemTable2* tbl2 = sync->GetTable2();

    int idx = 0;
    for (int i = 0; i < m_vecs1f8[0].size(); ++i) {
        int flag;
        if (m_vecs1f8[0][i].m_unk10 != 0 && m_vecs1f8[1][i].m_unk10 != 0) {
            flag = 1;
        } else {
            flag = 0;
        }
        if (m_vecs1f8[0][i].m_unk08 == 0) {
            tbl1->Func84DC20(idx, flag);
            ++idx;
        }
    }

    for (int i = 0; i < m_vec240.size(); ++i) {
        tbl2->Func84DC60(i, m_vec240[i].m_unk10);
    }

    m_vecs1f8[0].clear();
    m_vecs1f8[1].clear();
    m_vec240.clear();

    Func66DBD0();

    if (m_sub3e0 != nullptr) {
        delete m_sub3e0;
        m_sub3e0 = nullptr;
    }

    Battle::ReleaseCharacterFiles(&m_char_files);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
