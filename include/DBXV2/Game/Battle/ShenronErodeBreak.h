#pragma once
#include <string>
#include "Eva/EmRandom.h"
#include "Game/Battle/ShenronErode.h"
#include "Game/Battle/ShenronObserver.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

// Struct ('U' in MSVC RTTI) for barrier observer notifications.
// GUESS: member name.
struct ShenronBarrierCommand {
    int m_type00;  // 0 -> vf04(1), 1 -> vf04(2)
};

// RTTI ShenronBarrierObserver (vtable 0x140f98068, 0x50 bytes).
class ShenronBarrierObserver : public ShenronCallBackObserver<ShenronBarrierCommand> {
public:
    ShenronBarrierObserver() : ShenronCallBackObserver<ShenronBarrierCommand>() {}
    ~ShenronBarrierObserver() override { m_callback10 = nullptr; }  // deleting 0x14024eed0
};
static_assert(sizeof(ShenronBarrierObserver) == 0x50, "ShenronBarrierObserver size");

class ShenronBarrierSubject : public ShenronSubject<ShenronBarrierCommand> {};

// Heap-allocated parameter block owned by ShenronErodeBreak (0x28 bytes).
// GUESS: struct and member names.
struct ShenronErodeBreakParam {
    ShenronErodeBreakParam(int maxHp, float unk04, const char* name) {
        m_maxHp00 = static_cast<float>(maxHp);
        m_unk04 = unk04;
        m_name08 = name;
    }

    float m_maxHp00;       // +0x00
    float m_unk04;         // +0x04
    std::string m_name08;  // +0x08..+0x27
};
static_assert(sizeof(ShenronErodeBreakParam) == 0x28, "ShenronErodeBreakParam size");

class ShenronErodeBreak;
class ShenronErodeBreakEffect;
struct ShenronErodeMapObject;
struct ShenronBreakRawHit;

// RTTI ShenronErodeBreakObject (vtable 0x140f98280, base ShenronErodeObject, 0x70 bytes):
// manages the breakable map object, HP, barrier state, hit callback, and VFX controller.
// GUESS: non-virtual method and member names.
class ShenronErodeBreakObject : public ShenronErodeObject {
public:
    ShenronErodeBreakObject(ShenronErodeBreak* owner, const ShenronErodeBreakParam* param);  // 0x1402501a0
    ~ShenronErodeBreakObject() override;                                                     // deleting 0x140250260

    Eva::EmMatrix GetMatrix() const override;                                                // 0x1402505d0

    void Initialize();                                       // 0x1402503e0
    ShenronErodeMapObject* FindMapObject() const;            // 0x140250660
    float GetHp() const;                                     // 0x140250690
    float GetMaxHp() const;                                  // 0x1402506a0
    void End();                                              // 0x1402506b0
    static void OnHitCallback(void* a1, const ShenronBreakRawHit* hit, void* a3, void* userData);  // 0x1402507e0
    int IsUpdating() const;                                  // 0x140250800
    int IsActive() const;                                    // 0x140250810
    void Reset();                                            // 0x140250820
    void ApplyMode1(const ShenronErodeArg* arg2, void* arg3);  // 0x140250830
    void ApplyMode2(float arg, void* arg3);                  // 0x140250900
    void SetEffectState(int a1, int a2);                     // 0x140250a10
    void OnHit(void* a1, const ShenronBreakRawHit* hit, void* a3);  // 0x140250a20
    void OnBarrierOn();                                      // 0x140250d10
    void OnBarrierOff();                                     // 0x140250e10
    void Update(float dt);                                   // 0x140250e90
    void UpdateTransform();                                  // 0x140250ed0

    Eva::EmVector GetDir() const;                            // 0x1401a69a0
    Eva::EmVector GetPos() const;                            // 0x1401a69b0

protected:
    const ShenronErodeBreakParam* m_param30;                 // +0x30
    float m_hp38;                                            // +0x38
    float m_hitCooldown3c;                                   // +0x3c
    int m_state40;                                           // +0x40 (1=normal, 2=barrier, 3=ended)
    ShenronErodeBreak* m_owner48;                            // +0x48
    ShenronErodeBreakEffect* m_effect50;                     // +0x50
    Eva::EmRandom m_random58;                                // +0x58..+0x67
};
static_assert(sizeof(ShenronErodeBreakObject) == 0x70, "ShenronErodeBreakObject size");

// RTTI ShenronErodeCreateParam (base of ShenronErodeBreakCreateParam, 0x10 bytes).
// GUESS: member names.
struct ShenronErodeCreateParam {
    explicit ShenronErodeCreateParam(int type = 0)
        : m_type08(type), m_name10(nullptr), m_maxHp18(0), m_unk1c(0.0f) {}
    virtual ~ShenronErodeCreateParam() = default;
    int m_type08;                 // +0x08 (1 = break erosion)
    const char* m_name10;         // +0x10
    int m_maxHp18;                // +0x18
    float m_unk1c;                // +0x1c
};
static_assert(sizeof(ShenronErodeCreateParam) == 0x20, "ShenronErodeCreateParam size");

// RTTI ShenronErodeBreakCreateParam (vtable 0x140f98118, base ShenronErodeCreateParam, 0x20 bytes).
struct ShenronErodeBreakCreateParam : public ShenronErodeCreateParam {
    ShenronErodeBreakCreateParam();  // 0x14024f4e0
};
static_assert(sizeof(ShenronErodeBreakCreateParam) == 0x20, "ShenronErodeBreakCreateParam size");

// RTTI ShenronErodeBreak (vtable 0x140f98008, base ShenronErode, 0x30 bytes).
// GUESS: method and member names.
class ShenronErodeBreak : public ShenronErode {
public:
    ShenronErodeBreak(unsigned char id, int maxHp, float unk1c, const char* name);  // 0x14024ec30
    ~ShenronErodeBreak() override;                                                  // deleting 0x14024ef50

    void vf01() override;                                                           // 0x14024f150
    void vf02(float dt) override;                                                   // 0x14024f440
    void vf03() override;                                                           // 0x14024f330
    void vf04(unsigned char mode) override;                                         // 0x14024f340
    void vf05(unsigned char mode, const ShenronErodeArg* arg2, void* arg3) override;  // 0x14024f380
    ShenronErodeObject* GetObject() const override { return m_object20; }           // 0x140022660
    int vf07() const override;                                                      // 0x14024f160

    void End();                                                                     // 0x14024f010
    void Start();                                                                   // 0x14024f0d0
    void BindBarrier(ShenronBarrierSubject* subject);                               // 0x14024f170
    void NotifyEvent(int arg1, int arg2);                                           // 0x14024f3c0

protected:
    ShenronErodeBreakParam* m_param18;           // +0x18
    ShenronErodeBreakObject* m_object20;         // +0x20
    ShenronBarrierObserver* m_barrierObserver28; // +0x28
};
static_assert(sizeof(ShenronErodeBreak) == 0x30, "ShenronErodeBreak size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
