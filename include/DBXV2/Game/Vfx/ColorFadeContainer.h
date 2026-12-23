#pragma once
#include "Game/Vfx/ColorFade.h"
#include "Game/Vfx/LightContainer.h"

namespace XG {
namespace Game {
namespace Vfx {

class ColorFadeContainer : public IContainer {
public:
    explicit ColorFadeContainer(ResourceContainer* resource);
    ~ColorFadeContainer() override {
        Clear();
        for (std::list<ColorFade*>::iterator it = m_chunks.begin(); it != m_chunks.end(); ) {
            ColorFade* chunk = *it;
            if (chunk) {
                delete[] chunk;
            }
            it = m_chunks.erase(it);
        }
    }

    void vf00(const SpawnEntry* entry, const SpawnParams* params, int unk = 0) override;
    void vf01() override;
    void vf02(void*) override {}
    void vf03(void* a, int b, int c) override;
    void vf04(void* owner, int id) override;
    void vf05() override;
    void vf06(void*) override {}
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
    void vf20(ResourceContainer* resource) override;
    void vf21(int value) override;
    void vf22(int a, int b) override;

    void RemoveByOwner(void* owner);
    void JobCleanup(Job::HandlePrefix* job);

    ResourceContainer* m_resource;        // 0x20
    int m_chunk_size;                     // 0x28
    std::list<ColorFade*> m_chunks;       // 0x30
    std::vector<ColorFade*> m_free_pool;  // 0x40
    unsigned short m_used_count;          // 0x58
    std::list<ColorFade*> m_active_list;  // 0x60
    Monitor m_monitor;                    // 0x70
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
