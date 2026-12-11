#include "Game/Lobby/CMap.h"

#include <string.h>

namespace std {
extern template basic_string<char>::~basic_string();
extern template void vector<XG::Game::Lobby::CMapEntry140*>::_Tidy();  // sub_14003e8b0
extern template void vector<XG::Game::Lobby::CMapEntry158*>::_Tidy();  // sub_140070770
extern template void list<pair<const string, XG::Game::Lobby::CUniValue>>::clear() noexcept;  // sub_1403fa270
}

namespace XG {
namespace Game {
namespace Lobby {

extern void* g_141568168;
extern void sub_1402c8d60(void* mgr, int idx, int val);
extern void sub_140326340();

CMap::CMap() : m_unk448(0), m_unk44c(1.0f) {
    m_unk20 = nullptr;
    m_vec158.clear();
    m_vec170.clear();
    m_unk3b8 = nullptr;
    m_unk3c0 = nullptr;
    m_unk3c8 = nullptr;
    m_unk3d0 = nullptr;
    m_unk3f0 = nullptr;
    m_unk3f8 = nullptr;
    m_unk400 = nullptr;
    m_unk408 = nullptr;
    m_unk410 = nullptr;
    m_unk440 = nullptr;
    m_unk3b0 = nullptr;
    memset(m_unk28, 0, sizeof(m_unk28));
    memset(m_unk200, 0, sizeof(m_unk200));
    m_vec3d8.clear();
    Finalize();
    Setup();
}

CMap::~CMap() {
    if (m_unk3b8 != nullptr) {
        m_unk3b8->OnDetach();
        m_unk3b8 = nullptr;
    }
    if (m_unk3c0 != nullptr) {
        m_unk3c0->OnDetach();
        m_unk3c0 = nullptr;
    }
    if (m_unk3c8 != nullptr) {
        m_unk3c8->OnDetach();
        m_unk3c8 = nullptr;
    }
    if (m_unk3d0 != nullptr) {
        m_unk3d0->OnDetach();
        m_unk3d0 = nullptr;
    }
    for (int i = 0; i < 0x19; ++i) {
        sub_1402c8d60(g_141568168, i, 0);
    }
    if (m_unk3f0 != nullptr) {
        delete m_unk3f0;
        m_unk3f0 = nullptr;
    }
    if (m_unk3f8 != nullptr) {
        delete m_unk3f8;
        m_unk3f8 = nullptr;
    }
    if (m_unk400 != nullptr) {
        delete m_unk400;
        m_unk400 = nullptr;
    }
    if (m_unk408 != nullptr) {
        delete m_unk408;
        m_unk408 = nullptr;
    }
    if (m_unk410 != nullptr) {
        delete m_unk410;
        m_unk410 = nullptr;
    }
    Finalize();
    sub_140326340();
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
