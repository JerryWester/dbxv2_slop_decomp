#pragma once
#include "Game/Vfx/Effect.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmLight;
class EmMotion;
}  // namespace Eva

namespace Game {
namespace Vfx {

class Light : public Effect {
public:
    Light();
    virtual void vf00() { Destroy(); }
    virtual void Update();
    virtual void DebugDraw(Eva::EmDrawContext* context);
    virtual int IsActive() const;
    virtual ~Light();
    virtual void vf20(void* a, void* b);
    virtual void vf21(const Eva::EmMatrix& matrix, int flag);
    virtual void Release();
    virtual void SetMotion(unsigned int id, const EffectSfix32& frame);

    void Create(const LightDesc* desc);

    Eva::EmLight* m_light;     // 0x190
    Eva::EmMotion* m_motion;   // 0x198
    int m_unk1a0;              // 0x1a0
    int m_fix_frame;           // 0x1a4
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
