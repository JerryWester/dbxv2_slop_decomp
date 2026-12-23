#pragma once
#include "Eva/EmRandom.h"
#include "Eva/IEmParticleEngine.h"
#include "Eva/IEmParticleEngineHolder.h"
#include "Game/Vfx/LightContainer.h"
#include "Game/Vfx/Particle.h"

namespace XG {
namespace Game {
namespace Vfx {

class ParticleContainer : public IContainer {
public:
    explicit ParticleContainer(ResourceContainer* resource);
    ~ParticleContainer() override {
        Clear();
        if (m_pool != nullptr) {
            delete[] m_pool;
            m_pool = nullptr;
        }
        if (m_engine != nullptr) {
            Eva::IEmParticleEngineHolder::GetInstance()->RemoveEngine(m_engine);
        }
    }

    void vf00(const SpawnEntry* entry, const SpawnParams* params, int group = 0) override;
    void vf01() override;
    void vf02(void* arg) override;
    void vf03(void* a, int b, int c) override;
    void vf04(void* owner, int id) override;
    void vf05() override;
    void vf06(void* owner) override;
    void vf07(void* owner, int value) override;
    void vf08(void* owner, int value) override;
    void vf09(void* owner, int value) override;
    void vf10(void* owner, int value) override;
    void vf11(int a, unsigned short b, void* owner, int c) override;
    void vf12(void* owner) override;
    EffectSfix32 vf13(void*, int) override { return EffectSfix32(-1); }
    EffectSfix32 vf14(void*, int) override { return EffectSfix32(-1); }
    Effect* vf15(void*, int) override { return nullptr; }
    int vf17(void* owner, int id) override;
    int vf18(void* owner) override;
    void vf19(Job::QueuePrefix* q1, Job::QueuePrefix* q2, void* arg) override;
    void vf20(ResourceContainer*) override {}
    void vf21(int value) override;
    void vf22(int a, int b) override;

    void JobCleanup(Job::HandlePrefix* handle);
    void JobDraw(Job::HandlePrefix* handle);

    ResourceContainer* m_resource;         // 0x20
    Eva::IEmParticleEngine* m_engine;      // 0x28
    Particle* m_pool;                      // 0x30
    std::vector<Particle*> m_free_pool;    // 0x38..0x50
    unsigned short m_used_count;           // 0x50
    std::list<Particle*> m_active_list;    // 0x58..0x68
    Eva::EmRandom m_random;                // 0x68..0x78
    int m_last_group;                      // 0x78
    Monitor m_monitor;                     // 0x80..0xa8
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
