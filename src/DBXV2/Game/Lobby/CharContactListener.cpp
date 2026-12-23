#include "Game/Lobby/CharContactListener.h"

#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {

const unsigned short CHARA_KEY = 200;  // the key of the character among the values of a body

// The value of a body under a key.
template <class T>
inline T* FindBodyValue(const MapPhysicsWorld* world, MapBodyId body, unsigned short key) {
    const unsigned __int64 index = body.value & 0xffffff;
    if (!world->IsBody(static_cast<unsigned int>(index), body.value)) return nullptr;
    return world->GetProperties().Find<T>(static_cast<unsigned int>(index), key);
}

// One of the characters that others lead, with its AI there.
inline bool IsLed(const ILobbyChara* chara) {
    switch (chara->m_unk39c) {
        case 1:
        case 3:
            return chara->m_follow608 != nullptr;
    }
    return false;
}

inline bool IsPlayerOrLed(const ILobbyChara* chara) {
    return chara->m_unk39c == 0 || IsLed(chara);
}

}  // namespace

int CharContactListener::vf03(const LobbyContactProxy& proxy, const LobbyContactPoint& point) {
    MapBodyId own = proxy.m_body;
    MapBodyId other = point.m_body;
    CMapAdaptor* map = CMapAdaptor::s_instance;
    if (map == nullptr) return 1;
    const LobbyMapView* view = map->sub_1403b2c30();
    ILobbyChara* chara = sub_1404b55d0(reinterpret_cast<const MapPhysicsWorld*>(view->m_world70), own);
    ILobbyChara* touched = sub_1404b55d0(reinterpret_cast<const MapPhysicsWorld*>(view->m_world70), other);
    if (chara != nullptr && touched == nullptr) {
        int note = 0;
        if (chara->IsRideAction()) {
            chara->m_flags3c8 |= 0x400;
            note = 1;
        }
        if ((chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
            chara->m_flags3c8 |= 0x800;
            note = 1;
        }
        if (note != 0) {
            chara->sub_140485ee0(Eva::EmVector(point.m_place[0], point.m_place[1], point.m_place[2], 1.0f));
        }
    }
    return 1;
}

ILobbyChara* sub_1404b55d0(const MapPhysicsWorld* world, const MapBodyId& body) {
    ILobbyChara** chara = FindBodyValue<ILobbyChara*>(world, body, CHARA_KEY);
    if (chara != nullptr) return *chara;
    return nullptr;
}

void CustomMassModifier::vf03(MapSimulationContext& context, void* shared, const MapCollisionBody& body_a,
                              const MapCollisionBody& body_b, LobbyContactMass& mass) {
    MapBodyId id_a = body_a.m_body->m_id;
    MapBodyId id_b = body_b.m_body->m_id;
    CMapAdaptor* map = CMapAdaptor::s_instance;
    if (map == nullptr) return;
    const LobbyMapView* view = map->sub_1403b2c30();
    ILobbyChara* chara_a = sub_1404b55d0(reinterpret_cast<const MapPhysicsWorld*>(view->m_world70), id_a);
    ILobbyChara* chara_b = sub_1404b55d0(reinterpret_cast<const MapPhysicsWorld*>(view->m_world70), id_b);
    if (chara_a == nullptr || chara_b == nullptr) return;

    if (chara_a->sub_140489100() && IsPlayerOrLed(chara_b)) {
        mass.m_scale_b.v = _mm_setzero_ps();
    } else if (chara_b->sub_140489100() && IsPlayerOrLed(chara_a)) {
        mass.m_scale_a.v = _mm_setzero_ps();
    }

    const int kind_b = chara_b->m_unk39c;
    const int kind_a = chara_a->m_unk39c;
    if (kind_a == 0 && IsLed(chara_b)) {
        mass.m_scale_b.v = _mm_setzero_ps();
    } else if (kind_b == 0 && IsLed(chara_a)) {
        mass.m_scale_a.v = _mm_setzero_ps();
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
