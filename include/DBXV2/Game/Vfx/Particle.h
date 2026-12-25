#pragma once
#include "Game/Vfx/Light.h"

namespace XG {
namespace Eva {
class EmMaterialContainer;
class EmTextureContainer;
class IEmParticleEngine;
class ParticleObject;
}  // namespace Eva

namespace Game {
namespace Vfx {

struct alignas(16) ParticleDesc {
    unsigned char m_base[0x80];               // 0x00..0x80
    Eva::IEmParticleEngine* m_engine;         // 0x80
    Eva::ParticleObject* m_particle;          // 0x88
    Eva::EmMaterialContainer* m_material;     // 0x90
    Eva::EmTextureContainer* m_texture;       // 0x98
};

class Particle : public Effect {
public:
    Particle();
    ~Particle() override;

    void Create(const ParticleDesc* desc);

    void vf00() override { Destroy(); }
    void Update() override;
    void vf02(void* arg) override;
    void DebugDraw(Eva::EmDrawContext* context) override;
    int IsActive() const override;
    void vf20(void* a, void* b) override;
    void vf21(const Eva::EmMatrix& matrix, int flag) override;
    void Release() override;
    void vf25() override;
    void vf26() override;

    void JobUpdate(Job::HandlePrefix* handle);

    Eva::IEmParticleEngine* m_engine;         // 0x190
    Eva::ParticleObject* m_particle;          // 0x198
    Eva::EmMaterialContainer* m_material;     // 0x1a0
    Eva::EmTextureContainer* m_texture;       // 0x1a8
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
