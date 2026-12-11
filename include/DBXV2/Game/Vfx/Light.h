#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmLight;
class EmMotion;
}  // namespace Eva

namespace Game {
namespace Vfx {

struct EffectSfix32 {
    EffectSfix32() {}
    EffectSfix32(const EffectSfix32& other) : value(other.value) {}
    explicit EffectSfix32(int raw) : value(raw) {}
    EffectSfix32& operator=(const EffectSfix32& other) {
        value = other.value;
        return *this;
    }
    int value;
};

struct EffectChildList {
    void Clear();  // sub_140153b80
    unsigned char m_data[0x18];
};

struct EffectUpdateCallback {
    virtual ~EffectUpdateCallback();
    virtual void OnUpdate(void* effect, void* owner);
};

// GUESS: layout of the creation descriptor passed to Light::Create (0x1409564c0).
struct LightDesc {
    unsigned char m_pad00[0x20];
    Eva::EmVector m_position;     // 0x20
    unsigned char m_pad30[0x30];
    unsigned int m_flags;         // 0x60 (bit 0x10 selects m_param6c)
    unsigned char m_pad64[0x08];
    unsigned int m_param6c;       // 0x6c
    unsigned char m_pad70[0x10];
    Eva::EmMotion* m_motion;      // 0x80
};

// Non-16-byte-aligned base holding vptr (+0x00) and child list (+0x08..+0x20)
// so derived Effect starts its 16-byte-aligned EmMatrix right at +0x20.
class EffectBase {
public:
    virtual void vf00();
    virtual void Update();                                               // [1] +0x08
    virtual void vf02();                                                 // [2] +0x10
    virtual void DebugDraw(Eva::EmDrawContext* context);                 // [3] +0x18
    virtual void vf04();                                                 // [4] +0x20
    virtual void vf05();                                                 // [5] +0x28
    virtual void vf06();                                                 // [6] +0x30
    virtual void vf07();                                                 // [7] +0x38
    virtual void vf08();                                                 // [8] +0x40
    virtual void vf09();                                                 // [9] +0x48
    virtual void vf10();                                                 // [10] +0x50
    virtual void vf11();                                                 // [11] +0x58
    virtual void vf12();                                                 // [12] +0x60
    virtual int IsActive() const;                                        // [13] +0x68
    virtual int vf14();                                                  // [14] +0x70
    virtual void vf15();                                                 // [15] +0x78
    virtual ~EffectBase();                                               // [16] +0x80
    virtual void vf17();                                                 // [17] +0x88
    virtual void vf18();                                                 // [18] +0x90
    virtual void vf19();                                                 // [19] +0x98
    virtual int vf20(void* a, void* b);                                  // [20] +0xa0
    virtual void vf21(const Eva::EmMatrix& matrix, int flag);            // [21] +0xa8
    virtual void vf22();                                                 // [22] +0xb0
    virtual void vf23();                                                 // [23] +0xb8
    virtual void Release();                                              // [24] +0xc0
    virtual void vf25();                                                 // [25] +0xc8
    virtual void vf26();                                                 // [26] +0xd0
    virtual void vf27();                                                 // [27] +0xd8
    virtual void SetMotion(unsigned int id, const EffectSfix32& frame);  // [28] +0xe0

    EffectChildList m_children;  // 0x008..0x020
};

// Base class for VFX instances (0x190 bytes, 16-byte aligned via EmVector/EmMatrix).
class Effect : public EffectBase {
public:
    Effect();
    virtual ~Effect();

    void InitFromDesc(const LightDesc* desc);  // sub_140961b70
    EffectSfix32 GetLoopEnd() const;           // sub_140961e60
    EffectSfix32 GetLoopStart() const;         // sub_140961e90
    void Cleanup();                            // XG::Game::Vfx::Effect::vf00 (0x140961ee0)
    int IsPaused() const;                      // sub_140961fa0

    void Destroy() {
        Cleanup();
        Release();
        m_children.Clear();
    }

    Eva::EmMatrix m_matrix;              // 0x020
    void* m_owner;                       // 0x060
    int m_speed;                         // 0x068
    unsigned int m_flags;                // 0x06c
    unsigned char m_pad70[0x10];         // 0x070
    EffectUpdateCallback* m_callback;    // 0x080
    unsigned char m_pad88[0x108];        // 0x088..0x190
};

class Light : public Effect {
public:
    Light();
    virtual void Update();
    virtual void DebugDraw(Eva::EmDrawContext* context);
    virtual int IsActive() const;
    virtual ~Light();
    virtual int vf20(void* a, void* b);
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
