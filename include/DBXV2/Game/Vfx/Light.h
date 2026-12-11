#pragma once
#include "Eva/EmMath.h"
#include "Job/Helper.h"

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
    EffectSfix32& operator+=(const EffectSfix32& other) {
        value += other.value;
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

struct SpawnEntry {
    unsigned short m_motion_index;  // 0x00
    unsigned char m_pad02;          // 0x02
    unsigned char m_attach_type;    // 0x03
    unsigned char m_pad04[0x1c];    // 0x04..0x20
    unsigned int m_flags20;         // 0x20
    unsigned int m_flags24;         // 0x24
    unsigned char m_pad28[0x0c];    // 0x28..0x34
    float m_rot_x_min;              // 0x34
    float m_rot_x_max;              // 0x38
    float m_rot_y_min;              // 0x3c
    float m_rot_y_max;              // 0x40
    float m_rot_z_min;              // 0x44
    float m_rot_z_max;              // 0x48
    float m_scale_min;              // 0x4c
    float m_scale_max;              // 0x50
    unsigned char m_pad54[0x0c];    // 0x54..0x60
    unsigned int m_bone_name_offset;  // 0x60

    const char* GetBoneName() const {
        return m_bone_name_offset != 0
                   ? reinterpret_cast<const char*>(this) + m_bone_name_offset
                   : nullptr;
    }
};

// Creation descriptor passed to Light::Create (0x1409564c0), 0x88 bytes.
struct alignas(16) LightDesc {
    LightDesc()
        : m_unk64(0), m_unk68(-1), m_param6c(0), m_unk70(nullptr), m_motion(nullptr) {}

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
    unsigned short m_flags;         // 0x60 (bit 0x10 selects m_param6c)
    unsigned short m_pad62;         // 0x62
    unsigned int m_unk64;           // 0x64
    int m_unk68;                    // 0x68
    unsigned int m_param6c;         // 0x6c
    void* m_unk70;                  // 0x70
    void* m_pad78;                  // 0x78
    Eva::EmMotion* m_motion;        // 0x80
};

// Non-16-byte-aligned base (IEffect) inheriting nonpolymorphic Job::Helper at
// +0x08 so derived Effect starts its 16-byte-aligned EmMatrix right at +0x20.
class EffectBase : public Job::Helper {
public:
    virtual void vf00();
    virtual void Update();                                               // [1] +0x08
    virtual void vf02(void* arg);                                        // [2] +0x10
    virtual void DebugDraw(Eva::EmDrawContext* context);                 // [3] +0x18
    virtual void vf04(void* a, int b, int c);                            // [4] +0x20
    virtual void vf05(int value);                                        // [5] +0x28
    virtual void vf06(int value);                                        // [6] +0x30
    virtual void vf07(int value);                                        // [7] +0x38
    virtual void vf08(int value);                                        // [8] +0x40
    virtual void vf09(int a, unsigned short b, int c);                   // [9] +0x48
    virtual void vf10();                                                 // [10] +0x50
    virtual EffectSfix32 vf11();                                         // [11] +0x58
    virtual EffectSfix32 vf12();                                         // [12] +0x60
    virtual int IsActive() const;                                        // [13] +0x68
    virtual int vf14();                                                  // [14] +0x70
    virtual int vf15();                                                  // [15] +0x78
    virtual ~EffectBase();                                               // [16] +0x80
    virtual void vf17(int value);                                        // [17] +0x88
    virtual void vf18(unsigned int mask, int enable);                    // [18] +0x90
    virtual int vf19(unsigned int mask);                                 // [19] +0x98
    virtual void vf20(void* a, void* b);                                 // [20] +0xa0
    virtual void vf21(const Eva::EmMatrix& matrix, int flag);            // [21] +0xa8
    virtual const Eva::EmMatrix* vf22();                                 // [22] +0xb0
    virtual void* vf23();                                                // [23] +0xb8
    virtual void Release();                                              // [24] +0xc0
    virtual void vf25();                                                 // [25] +0xc8
    virtual void vf26();                                                 // [26] +0xd0
    virtual void vf27();                                                 // [27] +0xd8
    virtual void SetMotion(unsigned int id, const EffectSfix32& frame);  // [28] +0xe0
};

// Base class for VFX instances (0x190 bytes, 16-byte aligned via EmVector/EmMatrix).
class Effect : public EffectBase {
public:
    Effect();
    virtual ~Effect();

    EffectSfix32 vf11() override { return EffectSfix32(-1); }
    EffectSfix32 vf12() override { return EffectSfix32(-1); }
    int vf14() override { return (m_flags150 >> 3) & 1; }
    int vf15() override {
        if (m_unk170 != 0) {
            return 0;
        }
        return (m_flags150 & 2) == 0;
    }
    void vf17(int value) override { m_unk170 = value; }
    void vf18(unsigned int mask, int enable) override {
        if (enable != 0) {
            m_flags174 |= mask;
        } else {
            m_flags174 &= ~mask;
        }
    }
    int vf19(unsigned int mask) override { return (m_flags174 & mask) != 0; }

    void InitFromDesc(const LightDesc* desc);  // sub_140961b70
    EffectSfix32 GetLoopEnd() const;           // sub_140961e60
    EffectSfix32 GetLoopStart() const;         // sub_140961e90
    void Cleanup();                            // XG::Game::Vfx::Effect::vf00 (0x140961ee0)
    int IsPaused() const;                      // sub_140961fa0

    void Destroy() {
        Cleanup();
        Release();
        Clear();
    }

    Eva::EmMatrix m_matrix;              // 0x020
    void* m_owner;                       // 0x060
    int m_speed;                         // 0x068
    unsigned int m_flags;                // 0x06c
    Job::QueuePrefix* m_queue;           // 0x070
    Job::QueuePrefix* m_draw_queue;      // 0x078
    EffectUpdateCallback* m_callback;    // 0x080
    int m_id88;                          // 0x088
    unsigned char m_pad8c[0x24];         // 0x08c..0x0b0
    Eva::EmVector m_vecB0;               // 0x0b0
    unsigned char m_padC0[0x80];         // 0x0c0..0x140
    Eva::EmVector m_vec140;              // 0x140
    unsigned short m_flags150;           // 0x150
    unsigned short m_flags152;           // 0x152
    unsigned char m_pad154[0x08];        // 0x154..0x15c
    float m_depth15c;                    // 0x15c
    unsigned char m_pad160[0x10];        // 0x160..0x170
    int m_unk170;                        // 0x170
    unsigned int m_flags174;             // 0x174
    float m_fade_timer;                  // 0x178
    float m_fade_duration;               // 0x17c
    unsigned char m_pad180[0x10];        // 0x180..0x190
};

class Light : public Effect {
public:
    Light();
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
