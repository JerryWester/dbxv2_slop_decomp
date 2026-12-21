#include "Game/Battle/MobShareStateEvent.h"

#include <cstdint>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
extern void* g_141568368;  // vfx manager
extern void* g_14157f980;  // camera effect manager

void MobPlayAction(Mob* mob, int bacId);  // 0x1400c3be0
void MobOnDamageAirPostEnter(Mob* mob);   // 0x1400da800
void sub_1401051b0(Mob* mob);
void sub_14079c2e0(void* manager, MobVfxOwner* owner);
void sub_140963930(void* manager, MobVfxOwner* owner, unsigned int mask, int arg3);
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}
inline int IsActionFinished(MobAction* action, int bacId) {
    return bacId == action->m_actionIdB8 && action->IsCurrentAnimFinished() != 0;
}

}  // namespace

// 0x140129d10
void MobShareStateEvent::OnEnter() {
    MobStateShareBase::OnEnter();
    sub_140963930(g_141568368, m_mob08->GetVfxOwner(), 0x10e4, -1);
    if ((MobField<unsigned int>(m_mob08, 0x60) & 0x8000) == 0) {
        sub_14079c2e0(g_14157f980, m_mob08->GetVfxOwner());
    }
    if ((MobField<unsigned int>(m_mob08, 0x68) & 1) != 0) {
        MobField<unsigned int>(m_mob08, 0x68) &= ~1u;
        sub_1401051b0(m_mob08);
    }
}

// 0x140129d90
int MobShareStateEvent::OnUpdate(float) {
    if (IsActionFinished(GetMobAction(), 0xd6)) {
        MobPlayAction(m_mob08, 1);
        MobOnDamageAirPostEnter(m_mob08);
        return 1;
    }
    if (IsActionFinished(GetMobAction(), 0x72ae)) {
        MobPlayAction(m_mob08, 0);
        return 1;
    }
    if (IsActionFinished(GetMobAction(), 0x7292)) {
        MobPlayAction(m_mob08, 0);
        return 1;
    }
    if (IsActionFinished(GetMobAction(), 0x125)) {
        MobPlayAction(m_mob08, 0);
        return 1;
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
