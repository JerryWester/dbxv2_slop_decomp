#pragma once
#include "Game/Vfx/Light.h"

namespace XG {
namespace Game {
namespace Vfx {

struct alignas(16) MassiveParticlesDesc {
    MassiveParticlesDesc()
        : m_unk64(0), m_unk68(-1), m_param6c(0), m_unk70(nullptr), m_preset_index(0) {}

    unsigned int m_unk00;           // 0x00
    unsigned int m_pad04;           // 0x04
    const SpawnEntry* m_entry;      // 0x08
    void* m_unk10;                  // 0x10
    float m_unk18;                  // 0x18
    unsigned int m_pad1c;           // 0x1c
    Eva::EmVector m_position;       // 0x20
    Eva::EmVector m_vec30;          // 0x30
    Eva::EmVector m_vec40;          // 0x40
    Eva::EmVector m_vec50;          // 0x50
    unsigned short m_flags;         // 0x60
    unsigned short m_pad62;         // 0x62
    unsigned int m_unk64;           // 0x64
    int m_unk68;                    // 0x68
    unsigned int m_param6c;         // 0x6c
    void* m_unk70;                  // 0x70
    void* m_pad78;                  // 0x78
    unsigned int m_preset_index;    // 0x80
};

class MassiveParticles : public Effect {
public:
    MassiveParticles();
    virtual ~MassiveParticles();

    void vf00() override;
    void Update() override;
    void DebugDraw(Eva::EmDrawContext* context) override;
    int IsActive() const override;
    void vf20(void* a, void* b) override {
        Clear();
        Effect::vf20(a, b);
        IsActive();
    }
    void vf21(const Eva::EmMatrix& matrix, int flag) override;
    void Release() override;

    void Create(const MassiveParticlesDesc* desc);

    unsigned __int64 m_client_handle;  // 0x190
    unsigned int m_preset_index;       // 0x198
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
