#pragma once
#include <list>
#include <vector>
#include "Game/Vfx/LightContainer.h"
#include "Game/Vfx/MassiveParticles.h"

namespace XG {
namespace Game {
namespace Vfx {

class MassiveParticlesContainer : public IContainer {
public:
    MassiveParticlesContainer();
    ~MassiveParticlesContainer() override {
        Clear();
        if (m_pool) {
            delete[] m_pool;
            m_pool = nullptr;
        }
    }

    void vf00(const SpawnEntry* entry, const SpawnParams* params, int unk = 0) override;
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
    EffectSfix32 vf13(void* a, int b) override;
    EffectSfix32 vf14(void* a, int b) override;
    Effect* vf15(void* owner, int id) override;
    int vf17(void* owner, int id) override;
    int vf18(void* owner) override;
    void vf19(Job::QueuePrefix* q1, Job::QueuePrefix* q2, void* arg) override;
    void vf20(ResourceContainer* resource) override;
    void vf21(int value) override;
    void vf22(int a, int b) override;

    void JobCleanup(Job::HandlePrefix* job);
    void JobUpdate(Job::HandlePrefix* job);

    MassiveParticles* m_pool;                   // 0x20
    std::vector<MassiveParticles*> m_free_pool; // 0x28
    unsigned short m_used_count;                // 0x40
    std::list<MassiveParticles*> m_active_list; // 0x48
    int m_unk58;                                // 0x58
    Monitor m_monitor;                          // 0x60
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
