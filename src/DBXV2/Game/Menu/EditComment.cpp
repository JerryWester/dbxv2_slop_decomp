#include "XG/Heap.h"
#include "Game/Menu/EditComment.h"

namespace XG { namespace Game { namespace Menu {
// Shared external message-data reset, also used by MenuTitleDLCList.
extern void sub_1402c9b80(Common::Message::File* message);

EditComment::~EditComment() {
    if (m_list288 != nullptr) {
        delete m_list288;
        m_list288 = nullptr;
    }
    if (m_guide290 != nullptr) {
        delete m_guide290;
        m_guide290 = nullptr;
    }
    sub_1402c9b80(&m_message440);
    if (m_files438 != nullptr) {
        Battle::ReleaseCharacterFiles(m_files438);
        if (m_files438 != nullptr) {
            delete m_files438;
            m_files438 = nullptr;
        }
    }
    std::vector<EditCommentTextValue> empty;
    m_groups3d8[1].values.clear();
    m_groups3d8[1].values.swap(empty);
    m_groups3d8[0].values.clear();
    m_groups3d8[0].values.swap(empty);
}
}}}  // namespace XG::Game::Menu
