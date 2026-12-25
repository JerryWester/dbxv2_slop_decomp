#pragma once
#include "Game/Vfx/Light.h"

namespace XG {
namespace Eva {
class ColorFadeEffect;
class IEmColorFadeEngine;
}  // namespace Eva

namespace Game {
namespace Vfx {

struct alignas(16) ColorFadeDesc {
    unsigned char m_base[0x80];               // 0x00..0x80 (Effect creation desc prefix)
    Eva::IEmColorFadeEngine* m_engine;        // 0x80
    Eva::ColorFadeEffect* m_effect;           // 0x88
};

class ColorFade : public Effect {
public:
    ColorFade();
    ~ColorFade() override;

    void Create(const ColorFadeDesc* desc);

    void vf00() override;
    void Update() override;
    void vf02(void* arg) override;
    int IsActive() const override;
    void vf20(void* a, void* b) override;
    void vf21(const Eva::EmMatrix&, int) override {}
    void Release() override;
    void vf25() override;

    void JobUpdate(Job::HandlePrefix* handle);

    Eva::IEmColorFadeEngine* m_engine;  // 0x190
    Eva::ColorFadeEffect* m_effect;     // 0x198
    EffectSfix32 m_elapsed;             // 0x1a0
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
