#pragma once
#include "Game/Vfx/Light.h"

namespace XG {
namespace Eva {
class EmMaterialContainer;
class EmTextureContainer;
class IEmTraceEngine;
class TraceObject;
}  // namespace Eva

namespace Game {
namespace Vfx {

struct alignas(16) TraceDesc {
    unsigned char m_base[0x80];               // 0x00..0x80
    Eva::IEmTraceEngine* m_engine;            // 0x80
    Eva::TraceObject* m_trace;                // 0x88
    Eva::EmMaterialContainer* m_material;     // 0x90
    Eva::EmTextureContainer* m_texture;       // 0x98
};

class Trace : public Effect {
public:
    Trace();
    ~Trace() override;

    void Create(const TraceDesc* desc);

    void vf00() override { Destroy(); }
    void Update() override;
    void vf02(void* arg) override;
    void DebugDraw(Eva::EmDrawContext* context) override;
    int IsActive() const override;
    void vf20(void* a, void* b) override;
    void vf21(const Eva::EmMatrix& matrix, int flag) override;
    void Release() override;
    void vf25() override;

    void JobDraw(Job::HandlePrefix* handle);

    Eva::IEmTraceEngine* m_engine;            // 0x190
    Eva::TraceObject* m_trace;                // 0x198
    Eva::EmMaterialContainer* m_material;     // 0x1a0
    Eva::EmTextureContainer* m_texture;       // 0x1a8
    EffectSfix32 m_elapsed;                   // 0x1b0
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
