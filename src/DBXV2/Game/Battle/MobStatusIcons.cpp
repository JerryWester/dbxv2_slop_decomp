#include <cstring>
#include <new>
#include <vector>
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Vfx/Manager.h"

void sub_1409640e0(XG::Game::Vfx::Manager* manager, const MobVfxParam* param, int arg2, int arg3);
void sub_140964ea0(XG::Game::Vfx::Manager* manager, const MobVfxParam* param, int arg2, int arg3);

namespace XG {
namespace Game {
namespace Battle {

// The owner has 0x10 bytes in the game. Mob.h counts three helpers of the
// fighter behind it as part of the class.
static inline MobVfxOwner* ConstructOwner(void* memory) {
    MobVfxOwner* owner = new (memory) MobVfxOwner;
    *reinterpret_cast<Mob**>(owner->m_pad08) = nullptr;
    return owner;
}

static inline MobVfxOwner* NewOwner() {
    void* memory = operator new(0x10, nullptr, -1, nullptr);
    return memory != nullptr ? ConstructOwner(memory) : nullptr;
}

static inline float ToFrames(int time) { return static_cast<float>(time & 0xffff) / 65536.0f + static_cast<float>(time >> 16); }

// The constructor expands it, Func11D720 calls it.
static __forceinline int CreateOwnerInline(MobVfxOwner** owner, Mob* mob) {
    if (*owner != nullptr) return 1;
    *owner = NewOwner();
    if (*owner != nullptr) *reinterpret_cast<Mob**>((*owner)->m_pad08) = mob;
    return 0;
}

int MobObj11A8::CreateOwner(MobVfxOwner** owner, Mob* mob) { return CreateOwnerInline(owner, mob); }

inline MobObj11A8::Effect::~Effect() {
    if (m_owned14 && m_owner00 != nullptr) {
        delete m_owner00;
        m_owner00 = nullptr;
    }
}

inline void MobObj11A8::Effect::Stop(int release) {
    if (m_owner00 != nullptr) {
        if (release) {
            Vfx::Manager::GetInstancePtr()->Func964270(m_owner00);
            Vfx::Manager::GetInstancePtr()->Func963A60(m_owner00);
        } else if (m_playing10) {
            Vfx::Manager::GetInstancePtr()->Func963930(m_owner00, 0xffffffff, -1);
        }
    }
    m_playing10 = 0;
}

MobObj11A8::MobObj11A8(Mob* mob) : m_mob00(mob), m_timea0(0), m_timea4(0), m_timea8(0), m_timeac(0), m_ownerc0(nullptr), m_enabledd0(1) {
    memset(m_on08, 0, sizeof(m_on08));
    for (int i = 0; i < kEffects; ++i) {
        CreateOwnerInline(&m_effects40[i].m_owner00, m_mob00);
        m_effects40[i].m_effect08 = -1;
        m_effects40[i].m_playing10 = 0;
    }
    m_timea0 = 0;
    m_timea4 = 0;
    m_timea8 = 0;
    m_timeac = 0;
    m_levelb0 = 0;
    m_timeb4 = 0;
    m_ticksb8 = 0;
    CreateOwnerInline(&m_ownerc0, m_mob00);
    m_shownc8 = -1;
    m_playingcc = 0;
}

MobObj11A8::~MobObj11A8() {
    if (m_ownerc0 != nullptr) {
        MobVfxOwner* owner = m_ownerc0;
        Vfx::Manager::GetInstancePtr()->Func964270(owner);
        Vfx::Manager::GetInstancePtr()->Func963A60(owner);
    }
    if (m_ownerc0 != nullptr) {
        delete m_ownerc0;
        m_ownerc0 = nullptr;
    }
    for (int i = 0; i < kEffects; ++i) m_effects40[i].Stop(1);
}

void MobObj11A8::Func11C9E0() {
    Effect mark(m_ownerc0, 0, -1, m_playingcc);
    mark.Stop(1);
    if (m_ownerc0 != nullptr) {
        delete m_ownerc0;
        m_ownerc0 = nullptr;
    }
    for (int i = 0; i < kEffects; ++i) m_effects40[i].Stop(1);
}

// What the display of a status needs. Only the player at this screen gets the
// time that is left, for the others it is 9999.
void MobObj11A8::Func11CAC0(int index, int* on, int* level, float* time) {
    *on = 0;
    *level = 1;
    *time = 0.0f;
    Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
    const int shows_time = m_mob00->IsLocalPlayer() || battle->IsSplitScreen();
    switch (index) {
    case 0:
        *on = m_on08[0];
        if (*on) {
            if (shows_time) {
                *time = ToFrames(m_timea0);
            } else {
                *time = 9999.0f;
            }
        }
        break;
    case 1:
        *on = m_on08[1];
        if (*on) {
            if (shows_time) {
                *time = ToFrames(m_timea4);
            } else {
                *time = 9999.0f;
            }
        }
        break;
    case 2:
        *on = m_on08[2];
        if (*on) {
            if (shows_time) {
                memcpy(time, &m_timeb4, sizeof(*time));
            } else {
                *time = 9999.0f;
            }
        }
        *level = m_levelb0;
        break;
    case 3:
        *on = m_on08[3];
        if (shows_time) *time = ToFrames(m_timea8);
        *level = 0;
        break;
    case 4:
        *on = m_on08[4];
        break;
    case 5:
        *on = m_on08[5];
        if (shows_time) *time = ToFrames(m_timeac);
        *level = 0;
        break;
    case 6:
        *on = m_on08[6];
        break;
    case 7:
        *on = m_on08[7];
        *level = 0;
        break;
    case 8:
        *on = m_on08[8];
        break;
    case 9:
        *on = m_on08[9];
        *level = 0;
        break;
    }
}

void MobObj11A8::Func11CC80() {
    m_effects40[1].m_value18 = 0;
    m_effects40[1].m_playing10 = 0;
}

void MobObj11A8::Func11CC90() {
    if (m_on08[1]) {
        m_effects40[1].m_value18 = 1;
        m_effects40[1].m_playing10 = 0;
    }
}

void MobObj11A8::Func11CCB0() {
    m_shownc8 = -1;
    m_effects40[2].m_effect08 = -1;
    m_effects40[2].m_kind0c = -1;
}

// Shows the mark of the fighter again.
void MobObj11A8::Func11CCD0() {
    int any = 0;
    for (int i = 3; i < kStatuses; ++i) {
        if (m_on08[i]) any = 1;
    }
    if (any && m_enabledd0) m_shownc8 = -1;
}

void MobObj11A8::Func11CD40(int index, int value, int* arg, int arg4) {
    switch (index) {
    case 0:
        m_on08[0] = value;
        m_timea0 = *arg;
        break;
    case 1:
        if (m_effects40[1].m_effect08 != arg4) m_effects40[1].Stop(0);
        if (!m_on08[1] && value == 1) m_effects40[1].m_playing10 = 0;
        m_effects40[1].m_effect08 = arg4;
        m_on08[1] = value;
        m_timea4 = *arg;
        break;
    case 2:
        break;
    case 3:
        m_on08[3] = value;
        m_timea8 = *arg;
        break;
    case 4:
        m_on08[4] = value;
        break;
    case 5:
        m_on08[5] = value;
        m_timeac = *arg;
        break;
    case 6:
        m_on08[6] = value;
        break;
    case 7:
        m_on08[7] = value;
        break;
    case 8:
        m_on08[8] = value;
        break;
    case 9:
        m_on08[9] = value;
        break;
    }
}

void MobObj11A8::Effect::Play(Mob* mob) {
    Vfx::Manager::GetInstancePtr()->Func963930(m_owner00, 0xffffffff, -1);
    MobVfxParam param;
    param.m_effectId00 = m_effect08;
    param.m_owner08 = m_owner00;
    param.m_pos10 = mob->m_pos1a70;
    Vfx::Manager::GetInstancePtr()->Play(&param, 0, m_kind0c, 0, -1, -1);
    m_playing10 = 1;
}

// Shows the marks of all statuses in turn, 128 frames each. The one of status 9
// goes first.
void MobObj11A8::Func11D720() {
    if (!CreateOwner(&m_ownerc0, m_mob00)) return;
    std::vector<int> statuses;
    for (int i = 3; i < kStatuses; ++i) {
        if (m_on08[i]) statuses.push_back(i);
    }
    if (statuses.empty()) {
        Effect mark(m_ownerc0, 0, -1, m_playingcc);
        mark.Stop(0);
        m_shownc8 = -1;
        m_playingcc = 0;
        m_ticksb8 = 0;
        return;
    }
    if (!m_enabledd0) {
        Effect mark(m_ownerc0, 0, -1, m_playingcc);
        mark.Stop(0);
        m_shownc8 = -1;
        m_playingcc = 0;
        m_ticksb8 = 0;
        return;
    }
    if (!m_mob00->vf62() && m_mob00->vf43(1)) {
        Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
        if (battle != nullptr && battle->IsFlag17()) {
            Effect mark(m_ownerc0, 0, -1, m_playingcc);
            mark.Stop(0);
            m_shownc8 = -1;
            m_playingcc = 0;
            m_ticksb8 = 0;
            return;
        }
        if (!(m_mob00->m_flags5c & 0xc0000)) {
            ++m_ticksb8;
            const unsigned int next = static_cast<unsigned int>((m_ticksb8 >> 7) % statuses.size());
            int status;
            if (m_on08[9]) {
                status = 9;
            } else {
                status = statuses[next];
            }
            int effect = 0;
            int kind = 0;
            switch (status) {
            case 3: effect = 0x42; break;
            case 4: effect = 0x41; break;
            case 5: effect = 0x4b; break;
            case 6: effect = 0x4c; break;
            case 7: effect = 0x49; break;
            case 8: effect = 0x4a; break;
            case 9: effect = 0x14; kind = 6; break;
            case 10: effect = 0x1a5; break;
            case 11: effect = 0x1a6; break;
            case 12: effect = 0x1a7; break;
            }
            if (status != m_shownc8) {
                m_ticksb8 &= 0xffc0;
                Effect mark(m_ownerc0, effect, kind, m_playingcc);
                mark.Play(m_mob00);
                m_playingcc = 1;
                m_shownc8 = status;
            }
            Vfx::Manager* manager = Vfx::Manager::GetInstancePtr();
            MobVfxParam param;
            param.m_effectId00 = effect;
            param.m_owner08 = m_ownerc0;
            if (m_mob00->GetFormKind() == 12) {
                sub_1409640e0(manager, &param, 0, 0);
            } else {
                sub_140964ea0(manager, &param, 0, 0);
            }
        } else {
            Effect mark(m_ownerc0, 0, -1, m_playingcc);
            mark.Stop(1);
            m_shownc8 = -1;
            m_playingcc = 0;
            m_ticksb8 = 0;
        }
    } else {
        Effect mark(m_ownerc0, 0, -1, m_playingcc);
        mark.Stop(0);
        m_shownc8 = -1;
        m_playingcc = 0;
        m_ticksb8 = 0;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
