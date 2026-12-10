#include "Game/Event/TtlRoomControl.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Game {
namespace Event {

extern void* g_1415681f0;
extern RoomOwnedObj* g_1415886d0;
extern void sub_140656490(RoomOwnedObj* obj, int a, int b, int c);
extern void sub_140363bf0(void* handle);
extern void sub_140364350(void* mgr, int id);

TtlRoomControl::~TtlRoomControl() {
    m_listeners.Clear();
    memset(&m_unk5d8, 0, 0x10);
    if (m_unk588 != 0) {
        m_unk58c = 0;
        m_unk590 = 0;
        m_unk594 = 0;
        if (m_unk470 != nullptr) {
            sub_140656490(m_unk470, 0, 0, 0);
        }
        m_unk588 = 0;
    }
    Finalize();
    if (m_unk520 != nullptr) {
        delete m_unk520;
        m_unk520 = nullptr;
    }
    if (m_unk598 != nullptr) {
        delete m_unk598;
        m_unk598 = nullptr;
    }
    m_unk5a0 = 0;
    m_unk5a8 = 0;
    m_unk5b0 = 1;
    m_unk5b4 = 1;
    if (m_unk5c8 != nullptr) {
        sub_140363bf0(m_unk5c8);
        m_unk5c8 = nullptr;
    }
    if (m_unk5c4 != 0) {
        sub_140364350(g_1415681f0, 0x20);
        m_unk5c4 = 0;
    }
    if (g_1415886d0 != nullptr) {
        delete g_1415886d0;
        g_1415886d0 = nullptr;
    }
    if (m_unk468 != nullptr) {
        delete m_unk468;
        m_unk468 = nullptr;
    }
    if (m_unk470 != nullptr) {
        delete m_unk470;
        m_unk470 = nullptr;
    }
    if (m_unk5b8 != nullptr) {
        delete m_unk5b8;
        m_unk5b8 = nullptr;
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
