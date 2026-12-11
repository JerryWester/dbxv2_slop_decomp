#include "XG/Heap.h"
#include "Game/Vfx/MassiveParticlesContainer.h"
#include "Game/Common/System/RenderSettings.h"
#include "MassPtcl/MassiveParticlesInterface.h"

namespace XG {
extern template class RENDERPASS_API Singleton<MassPtcl::MassiveParticlesInterface>;

namespace Job {
inline Helper::~Helper() {
    Clear();
}
}  // namespace Job

namespace Game {
namespace Vfx {

struct GlobalBattle1415681C0 {
    unsigned char pad00[0x24];
    unsigned int m_flags24;
    int IsDrawMassiveParticles() const { return (m_flags24 & 0x2000) == 0; }
};

extern GlobalBattle1415681C0* dat_1415681c0;

static_assert(offsetof(MassiveParticlesContainer, m_pool) == 0x20, "m_pool offset");
static_assert(offsetof(MassiveParticlesContainer, m_free_pool) == 0x28, "m_free_pool offset");
static_assert(offsetof(MassiveParticlesContainer, m_used_count) == 0x40, "m_used_count offset");
static_assert(offsetof(MassiveParticlesContainer, m_active_list) == 0x48, "m_active_list offset");
static_assert(offsetof(MassiveParticlesContainer, m_unk58) == 0x58, "m_unk58 offset");
static_assert(offsetof(MassiveParticlesContainer, m_monitor) == 0x60, "m_monitor offset");

static inline bool equalsVec(Eva::EmVector a, const Eva::EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

MassiveParticlesContainer::MassiveParticlesContainer()
    : m_pool(nullptr), m_used_count(0), m_unk58(-1), m_monitor(0) {
    m_pool = XG_NEW MassiveParticles[8];
    if (m_pool) {
        m_free_pool.resize(8);
        for (unsigned int i = 0; i < m_free_pool.size(); ++i) {
            m_free_pool[i] = &m_pool[i];
        }
    }
}

void MassiveParticlesContainer::vf00(const SpawnEntry* entry, const SpawnParams* params, int unk) {
    MonitorLock lock(m_monitor);
    if (m_used_count < m_free_pool.size()) {
        MassiveParticlesDesc desc;
        desc.m_unk00 = params->m_unk00;
        desc.m_entry = entry;
        desc.m_unk10 = params->m_unk08;
        desc.m_unk18 = params->m_unk54;
        desc.m_position = params->m_vec10;
        desc.m_vec30 = params->m_vec20;
        desc.m_vec40 = params->m_vec30;
        desc.m_flags = params->m_flags;
        desc.m_vec50 = params->m_vec40;
        desc.m_preset_index = params->m_unk00;
        desc.m_unk70 = params->m_unk70;

        MassiveParticles* mp = m_free_pool[m_used_count++];
        mp->Create(&desc);
        m_active_list.push_back(mp);

        if (params->m_created) {
            CreatedEffectRef ref;
            ref.effect = mp;
            ref.type = 5;
            params->m_created->push_back(ref);
        }
        m_unk58 = unk;
        SetActive(1);
    }
}

void MassiveParticlesContainer::vf01() {
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->Update();
    }
}

void MassiveParticlesContainer::vf02(void* arg) {
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf02(arg);
    }
}

void MassiveParticlesContainer::vf03(void* a, int b, int c) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf04(a, b, c);
    }
}

void MassiveParticlesContainer::vf04(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ) {
        MassiveParticles* mp = *it;
        if (mp->vf23() == owner && mp->m_id88 == id) {
            mp->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = mp;
        } else {
            ++it;
        }
    }
}

void MassiveParticlesContainer::vf05() {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        (*it)->vf00();
    }
    m_active_list.clear();
    for (unsigned int i = 0; i < m_free_pool.size(); ++i) {
        m_free_pool[i] = &m_pool[i];
    }
    m_used_count = 0;
}

void MassiveParticlesContainer::vf06(void* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        MassiveParticles* mp = *it;
        if (mp->vf23() == owner) {
            mp->vf00();
        }
    }
}

void MassiveParticlesContainer::vf07(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        MassiveParticles* mp = *it;
        if (!owner || mp->vf23() == owner) {
            mp->vf05(value);
        }
    }
}

void MassiveParticlesContainer::vf08(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        MassiveParticles* mp = *it;
        if (!owner || mp->vf23() == owner) {
            mp->vf06(value);
        }
    }
}

void MassiveParticlesContainer::vf09(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        MassiveParticles* mp = *it;
        if (!owner || mp->vf23() == owner) {
            mp->vf07(value);
        }
    }
}

void MassiveParticlesContainer::vf10(void* owner, int value) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        MassiveParticles* mp = *it;
        if (!owner || mp->vf23() == owner) {
            mp->vf08(value);
        }
    }
}

void MassiveParticlesContainer::vf11(int a, unsigned short b, void* owner, int c) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        MassiveParticles* mp = *it;
        if (!owner || mp->vf23() == owner) {
            mp->vf09(a, b, c);
        }
    }
}

void MassiveParticlesContainer::vf12(void* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        MassiveParticles* mp = *it;
        if (!owner || mp->vf23() == owner) {
            mp->vf10();
        }
    }
}

int MassiveParticlesContainer::vf17(void* owner, int id) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(); it != m_active_list.end(); ++it) {
        MassiveParticles* mp = *it;
        if (mp && mp->vf23() == owner && mp->m_id88 == id) {
            return 1;
        }
    }
    return 0;
}

int MassiveParticlesContainer::vf18() {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ++it) {
        MassiveParticles* mp = *it;
        if (mp && equalsVec(mp->m_vecB0, Eva::EmMathConst::vW) && equalsVec(mp->m_vec140, Eva::EmMathConst::vY)) {
            return 1;
        }
    }
    return 0;
}

void MassiveParticlesContainer::vf19(Job::QueuePrefix* q1, Job::QueuePrefix* q2, void* arg) {
    Clear();
    RegisterJob(q1, this, &MassiveParticlesContainer::JobUpdate, nullptr);
    RegisterJob(q2, this, &MassiveParticlesContainer::JobCleanup, nullptr);
    for (unsigned int i = 0; i < m_free_pool.size(); ++i) {
        m_pool[i].vf20(q1, arg);
    }
}

void MassiveParticlesContainer::vf21(int value) {
    for (unsigned int i = 0; i < m_free_pool.size(); ++i) {
        m_pool[i].vf17(value);
    }
}

void MassiveParticlesContainer::vf22(int a, int b) {
    for (unsigned int i = 0; i < m_free_pool.size(); ++i) {
        m_pool[i].vf18(a, b);
    }
}

void MassiveParticlesContainer::JobCleanup(Job::HandlePrefix*) {
    MonitorLock lock(m_monitor);
    for (std::list<MassiveParticles*>::iterator it = m_active_list.begin(), end = m_active_list.end(); it != end; ) {
        MassiveParticles* mp = *it;
        if (!mp->IsActive()) {
            mp->vf00();
            it = m_active_list.erase(it);
            m_free_pool[--m_used_count] = mp;
        } else {
            ++it;
        }
    }
    SetActive(m_active_list.size() > 0 ? 1 : 0);
}

void MassiveParticlesContainer::JobUpdate(Job::HandlePrefix*) {
    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    if (desc.unk24 == 0) {
        return;
    }
    vf01();
    MassPtcl::MassiveParticlesInterface* iface = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
    if (iface != nullptr) {
        if ((m_unk58 == 1 || m_unk58 == 0xb) && dat_1415681c0 != nullptr && !dat_1415681c0->IsDrawMassiveParticles()) {
            iface->RequestSkipRender();
        }
    }
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
