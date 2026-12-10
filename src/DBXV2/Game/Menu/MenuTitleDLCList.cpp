#include "Game/Menu/MenuTitleDLCList.h"

namespace XG {
namespace Game {
namespace Menu {

// Same leaf EditCharacter uses: clears the File's message data pointer.
extern void sub_1402c9b80(Common::Message::File* msg);

MenuTitleDLCList::~MenuTitleDLCList() {
    m_unk1e4 = 0;
    for (void*& p : m_ptrs1a8) p = nullptr;
    Battle::ReleaseCharacterFiles(&m_chara_files);
    sub_1402c9b80(&m_msg[0]);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
