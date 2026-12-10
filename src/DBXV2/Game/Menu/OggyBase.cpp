#include "XG/Heap.h"
#include "Game/Menu/OggyBase.h"

namespace XG {
namespace Game {
namespace Menu {

extern void* g_menu_singleton_141568158;
void sub_1402f40e0(void* mgr);
void sub_1402f36d0(void* mgr);
void sub_14066dbd0(OggyBase* self);

OggyBase::OggyBase(int file_count, int slot_count)
    : Common::OggyBase(file_count, slot_count),
      m_unk1b0(true), m_unk1b4(0), m_char_files(1) {
    sub_1402f40e0(g_menu_singleton_141568158);
}

OggyBase::~OggyBase() {
    if (!m_unk1b0) {
        sub_1402f36d0(g_menu_singleton_141568158);
    }
    sub_14066dbd0(this);
    Battle::ReleaseCharacterFiles(&m_char_files);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
