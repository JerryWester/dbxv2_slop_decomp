#include "Game/Lobby/ILobbyObject.h"

#include "Game/Lobby/LobbyPhysProxy.h"

namespace XG {
namespace Game {
namespace Lobby {

CPhysics::CPhysics() {
    m_world10 = nullptr;
    m_unk08 = nullptr;
    m_proxy18 = nullptr;
    m_unk20 = nullptr;
    m_unk28 = nullptr;
    m_unk38 = nullptr;
    m_unk34 = 0;
    sub_1404af950();
}

CPhysics::~CPhysics() {
    sub_1404af950();
}

void CPhysics::sub_1404af950() {
    if (m_world10 != nullptr) {
        m_world10->m_monitor.Lock();
        if (m_proxy18 != nullptr) {
            MapBodyId body = m_proxy18->m_body;
            if (body.IsValid()) {
                sub_1403086f0(m_world10, body, 1);
            }
            sub_140ab7e60(m_unk20);
            sub_140ab7e60(m_proxy18);
        }
        if (m_unk28 != nullptr) {
            delete m_unk28;
            m_unk28 = nullptr;
        }
        m_world10->m_monitor.Unlock();
    }
    m_world10 = nullptr;
    m_unk08 = nullptr;
    m_proxy18 = nullptr;
    m_unk28 = nullptr;
    m_unk38 = nullptr;
    m_unk30 = 0;
    m_unk34 = 0;
}

Eva::EmVector CPhysics::sub_1404afa00() {
    const float* position = m_proxy18->m_world->m_bodies[m_proxy18->m_body.value & 0xffffff].m_position;
    return Eva::EmVector(position[0], position[1], position[2], 1.0f);
}

int CPhysics::sub_1404afa50() {
    if (m_world10 != nullptr && m_proxy18->m_world != nullptr && m_proxy18->m_world == m_world10) {
        return 1;
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
