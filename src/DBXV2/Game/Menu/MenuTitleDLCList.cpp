#include "Game/Menu/MenuTitleDLCList.h"

// The slot array destructor calls the shared out-of-line string destructor.
namespace std {
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG {
namespace Game {
namespace Menu {

// Same leaf EditCharacter uses: clears the File's message data pointer.
extern void sub_1402c9b80(Common::Message::File* msg);

MenuTitleDLCList::MenuTitleDLCList(void* arg50, void* arg58, void* arg60,
                                   const std::shared_ptr<DLCListShared>& shared)
    : m_unk48(0),
      m_arg50(arg50),
      m_arg58(arg58),
      m_arg60(arg60),
      m_chara_files(1),
      m_unkc8(-1),
      m_slots(),
      m_monitor(0),
      m_values(5),
      m_unk1a0(0),
      m_unk1e0(0),
      m_unk1e4(0),
      m_unk1e8(nullptr),
      m_shared(shared) {}

MenuTitleDLCList::~MenuTitleDLCList() {
    m_unk1e4 = 0;
    for (void*& p : m_ptrs1a8) p = nullptr;
    Battle::ReleaseCharacterFiles(&m_chara_files);
    sub_1402c9b80(&m_msg[0]);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
