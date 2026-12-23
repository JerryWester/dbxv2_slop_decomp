#pragma once
#include "Eva/EmMath.h"
#include "Job/Helper.h"

namespace XG {
namespace Eva {
class EmDrawContext;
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
    unsigned char m_pad04;          // 0x04 (which way it looks: 1 direction, 2 bone, 3 camera, 4 movement)
    unsigned char m_release_mode;   // 0x05 (Effect::vf04: 1 = Release, 2 = vf25)
    unsigned char m_axis;           // 0x06 (the axis that looks ahead: 0 x, 1 y, 2 -z)
    unsigned char m_pad07[0x11];    // 0x07..0x18
    float m_offset_scale;           // 0x18 (Effect sub_140962420)
    short m_timer;                  // 0x1c (Effect::InitFromDesc, s16.16 integer part)
    unsigned short m_motion_id;     // 0x1e (Effect::InitFromDesc -> SetMotion)
    unsigned int m_flags20;         // 0x20
    unsigned int m_flags24;         // 0x24
    float m_scale28;                // 0x28
    float m_scale2c;                // 0x2c
    float m_scale30;                // 0x30
    float m_rot_x_min;              // 0x34
    float m_rot_x_max;              // 0x38
    float m_rot_y_min;              // 0x3c
    float m_rot_y_max;              // 0x40
    float m_rot_z_min;              // 0x44
    float m_rot_z_max;              // 0x48
    float m_scale_min;              // 0x4c
    float m_scale_max;              // 0x50
    float m_fade_near;              // 0x54 (Effect::vf26 distance fade)
    float m_fade_far;               // 0x58
    short m_loop_start;             // 0x5c (Effect::GetLoopStart)
    short m_loop_end;               // 0x5e (Effect::GetLoopEnd)
    unsigned int m_bone_name_offset;  // 0x60

    const char* GetBoneName() const {
        return m_bone_name_offset == 0
                   ? nullptr
                   : reinterpret_cast<const char*>(this) + m_bone_name_offset;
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

// Owner bone name copied from the spawn entry (16 bytes, copied as a block).
struct EffectBoneName {
    union {
        char name[0x10];
        unsigned long long q[2];
    };
};

// Timed flag override set by Effect::vf09 and cleared by vf10/Update.
struct EffectOverride {
    unsigned int flags;  // +0x0
    int timer;           // +0x4 (s16.16)
};

// RTTI: XG::Game::Vfx::IEffect (vtable 0x14112dd20: _purecall in every slot
// except the virtual destructor in slot 16). Inherits the nonpolymorphic
// Job::Helper at +0x08, so derived Effect starts its EmMatrix right at +0x20.
class IEffect : public Job::Helper {
public:
    virtual void vf00() = 0;                                                 // [0] +0x00
    virtual void Update() = 0;                                               // [1] +0x08
    virtual void vf02(void* arg) = 0;                                        // [2] +0x10
    virtual void DebugDraw(Eva::EmDrawContext* context) = 0;                 // [3] +0x18
    virtual void vf04(void* owner, int id, int mode) = 0;                    // [4] +0x20
    virtual void vf05(int id) = 0;                                           // [5] +0x28
    virtual void vf06(int id) = 0;                                           // [6] +0x30
    virtual void vf07(int id) = 0;                                           // [7] +0x38
    virtual void vf08(int id) = 0;                                           // [8] +0x40
    virtual void vf09(int flags, short frames, int id) = 0;                  // [9] +0x48
    virtual void vf10() = 0;                                                 // [10] +0x50
    virtual EffectSfix32 vf11(void* a, int b) = 0;                           // [11] +0x58
    virtual EffectSfix32 vf12(void* a, int b) = 0;                           // [12] +0x60
    virtual int IsActive() const = 0;                                        // [13] +0x68
    virtual int vf14() = 0;                                                  // [14] +0x70
    virtual int vf15() = 0;                                                  // [15] +0x78
    virtual ~IEffect() {}                                                    // [16] +0x80
    virtual void vf17(int value) = 0;                                        // [17] +0x88
    virtual void vf18(unsigned int mask, int enable) = 0;                    // [18] +0x90
    virtual int vf19(unsigned int mask) = 0;                                 // [19] +0x98
    virtual void vf20(void* a, void* b) = 0;                                 // [20] +0xa0
    virtual void vf21(const Eva::EmMatrix& matrix, int flag) = 0;            // [21] +0xa8
    virtual const Eva::EmMatrix* vf22() = 0;                                 // [22] +0xb0
    virtual void* vf23() = 0;                                                // [23] +0xb8
    virtual void Release() = 0;                                              // [24] +0xc0
    virtual void vf25() = 0;                                                 // [25] +0xc8
    virtual void vf26() = 0;                                                 // [26] +0xd0
    virtual void vf27(float alpha) = 0;                                      // [27] +0xd8
    virtual void SetMotion(unsigned int id, const EffectSfix32& frame) = 0;  // [28] +0xe0
};

// Base class for VFX instances (0x190 bytes, 16-byte aligned via EmVector/EmMatrix).
// Vtable 0x14112ddc8. Slots 2, 3, 13, 22, 23, 24, 27 and 28 are ICF-shared
// bodies (empty or trivial returns) that live outside this class's TU.
class Effect : public IEffect {
public:
    Effect();                // 0x140961960
    virtual ~Effect();       // 0x140961b00

    void vf00() override;                                       // 0x140961ee0
    void Update() override;                                     // 0x140962040
    void vf02(void* arg) override;                              // ICF-shared
    void DebugDraw(Eva::EmDrawContext* context) override;       // ICF-shared
    void vf04(void* owner, int id, int mode) override;          // 0x140961d80
    void vf05(int id) override;                                 // 0x140961fb0
    void vf06(int id) override;                                 // 0x140962020
    void vf07(int id) override;                                 // 0x140962000
    void vf08(int id) override;                                 // 0x140961ec0
    void vf09(int flags, short frames, int id) override;        // 0x140961e10
    void vf10() override;                                       // 0x140961e40
    EffectSfix32 vf11(void*, int) override { return EffectSfix32(-1); }
    EffectSfix32 vf12(void*, int) override { return EffectSfix32(-1); }
    int IsActive() const override;                              // ICF-shared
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
    void vf20(void* a, void* b) override;                       // 0x140961ff0
    void vf21(const Eva::EmMatrix& matrix, int flag) override;  // 0x140961fd0
    const Eva::EmMatrix* vf22() override;                       // ICF-shared
    void* vf23() override;                                      // ICF-shared
    void Release() override;                                    // ICF-shared
    void vf25() override;                                       // 0x140961f60
    void vf26() override;                                       // 0x1409621b0
    void vf27(float alpha) override;                            // ICF-shared
    void SetMotion(unsigned int id, const EffectSfix32& frame) override;  // ICF-shared

    void InitFromDesc(const LightDesc* desc);  // sub_140961b70
    EffectSfix32 GetLoopEnd() const;           // sub_140961e60
    EffectSfix32 GetLoopStart() const;         // sub_140961e90
    int IsDoubleRate() const;                  // sub_140961f70
    int IsPaused() const;                      // sub_140961fa0

    // GUESS: getters; the containers load these values the way a call does.
    int GetId() const { return m_id88; }
    float GetFadeTimer() const { return m_fade_timer; }

    // Retained name for derived TUs: a direct call to Effect::vf00.
    void Cleanup() { Effect::vf00(); }

    void Destroy() {
        Cleanup();
        Release();
        Clear();
    }

    void UpdateTransform();   // sub_140962420
    void UpdateMotion();      // sub_1409625e0
    void UpdateChild1();      // sub_140962ac0
    void UpdateChild2();      // sub_140962d90
    void UpdateFrame();       // sub_140963600

    Eva::EmMatrix m_matrix;              // 0x020
    void* m_owner;                       // 0x060
    int m_speed;                         // 0x068 (s16.16 frame step)
    unsigned int m_flags;                // 0x06c
    Job::QueuePrefix* m_queue;           // 0x070
    Job::QueuePrefix* m_draw_queue;      // 0x078
    EffectUpdateCallback* m_callback;    // 0x080
    int m_id88;                          // 0x088
    unsigned char m_pad8c[0x04];         // 0x08c
    const SpawnEntry* m_entry;           // 0x090
    int m_bone98;                        // 0x098
    int m_bone9c;                        // 0x09c
    int m_boneA0;                        // 0x0a0
    unsigned int m_flagsA4;              // 0x0a4 (bit 0/1 child updates, bit 2 vf21 flag)
    float m_ground_height;               // 0x0a8 (LightDesc::m_unk18)
    float m_ground_moved;                // 0x0ac (way since the ground was looked for)
    Eva::EmVector m_vecB0;               // 0x0b0 (position)
    Eva::EmQuat m_rotC0;                 // 0x0c0
    Eva::EmVector m_scaleD0;             // 0x0d0
    Eva::EmVector m_posE0;               // 0x0e0
    Eva::EmQuat m_rotF0;                 // 0x0f0
    Eva::EmVector m_scale100;            // 0x100
    Eva::EmVector m_pos110;              // 0x110
    Eva::EmQuat m_rot120;                // 0x120
    Eva::EmVector m_scale130;            // 0x130
    Eva::EmVector m_vec140;              // 0x140
    unsigned short m_flags150;           // 0x150
    unsigned short m_flags152;           // 0x152
    int m_unk154;                        // 0x154
    int m_timer158;                      // 0x158 (s16.16, IsPaused while positive)
    float m_depth15c;                    // 0x15c
    EffectBoneName m_bone_name;          // 0x160
    int m_unk170;                        // 0x170
    unsigned int m_flags174;             // 0x174
    float m_fade_timer;                  // 0x178
    float m_fade_duration;               // 0x17c
    EffectOverride m_override;           // 0x180 (vf09)
    unsigned char m_pad188[0x08];        // 0x188..0x190
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
