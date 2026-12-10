#include "Game/MatchingLobby/CMap.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

extern void* g_141568168;
extern void sub_1402c8d60(void* mgr, int idx, int val);
extern void sub_140326340();

CMap::~CMap() {
    if (m_unk2c0 != nullptr) {
        m_unk2c0->OnDetach();
        m_unk2c0 = nullptr;
    }
    if (m_unk2c8 != nullptr) {
        m_unk2c8->OnDetach();
        m_unk2c8 = nullptr;
    }
    if (m_unk2d0 != nullptr) {
        m_unk2d0->OnDetach();
        m_unk2d0 = nullptr;
    }
    if (m_unk2d8 != nullptr) {
        m_unk2d8->OnDetach();
        m_unk2d8 = nullptr;
    }
    for (int i = 0; i < 0x19; ++i) {
        sub_1402c8d60(g_141568168, i, 0);
    }
    if (m_unk2f8 != nullptr) {
        delete m_unk2f8;
        m_unk2f8 = nullptr;
    }
    if (m_unk300 != nullptr) {
        delete m_unk300;
        m_unk300 = nullptr;
    }
    if (m_unk308 != nullptr) {
        delete m_unk308;
        m_unk308 = nullptr;
    }
    if (m_unk310 != nullptr) {
        delete m_unk310;
        m_unk310 = nullptr;
    }
    if (m_unk318 != nullptr) {
        delete m_unk318;
        m_unk318 = nullptr;
    }
    Finalize();
    sub_140326340();
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
