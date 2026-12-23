#pragma once
#include "Eva/EmRandom.h"
#include "Game/Vfx/LightContainer.h"
#include "Game/Vfx/Object.h"

namespace XG {
namespace Game {
namespace Vfx {

class ObjectContainer : public IContainer {
public:
    explicit ObjectContainer(ResourceContainer* resource);
    ~ObjectContainer() override {
        Clear();
        for (std::list<Object*>::iterator it = m_chunks.begin(); it != m_chunks.end(); ) {
            Object* chunk = *it;
            if (chunk != nullptr) {
                delete[] chunk;
            }
            it = m_chunks.erase(it);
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

    void JobCleanup(Job::HandlePrefix* handle);
    void JobDraw(Job::HandlePrefix* handle);

    ResourceContainer* m_resource;    // 0x20
    unsigned int m_chunk_size;        // 0x28
    std::list<Object*> m_chunks;      // 0x30..0x40
    std::vector<Object*> m_free_pool; // 0x40..0x58
    unsigned short m_used_count;      // 0x58
    std::list<Object*> m_active_list; // 0x60..0x70
    Eva::EmRandom m_random;           // 0x70..0x80
    int m_last_group;                 // 0x80
    Monitor m_monitor;                // 0x88..0xb0
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
