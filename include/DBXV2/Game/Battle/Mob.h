#pragma once
#include <map>
#include "Eva/EmMath.h"
#include "Game/Battle/MobStatsB0.h"
#include "Eva/EmRandom.h"
#include "Game/Lobby/CharaPet.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

struct MobLockerSearch;
struct MobPortraitAccess;
struct MobNetStateDelta;
struct MobVfxParam;
struct MobVfxSystem2;
namespace XG {
namespace Eva {
struct EAN_HEADER;
}
}  // namespace XG

extern const XG::Eva::EmVector g_mob_forwardv;  // dat_140f62cb0

namespace XG {
namespace Eva {
class Skeleton;
}  // namespace Eva
}  // namespace XG

namespace XG {
namespace Eva {
class EmDrawContext;
}  // namespace Eva
namespace Game {
namespace Battle {

// GUESS: an unaligned float4 filled from an Eva vector (retail: movaps
// constant load, movups store), like HudVec4.
struct MobVec4 {
    void Set(const Eva::EmVector& v) { _mm_storeu_ps(m, v.v); }
    float m[4];
};

class MobBase {
public:
    virtual ~MobBase() {}

protected:
    XG::Monitor m_monitor;  // +0x008 (0x28B)
};

// Effect handles of the action in progress (Mob +0x9f0 and +0x9f8).
struct MobVfx9F0 {
    void Reset();  // sub_140105820 (GUESS: name)
    virtual void vf00();
    virtual void vf01(int ticks);  // slot 1, 16.16 frames
    unsigned char m_pad08[0x08];
    unsigned int m_flags10;  // +0x10
    unsigned char m_pad14[0x04];
    int m_frame18;  // +0x18, 16.16 frame it started on, -1 for none (GUESS)
};
struct MobVfxA00 {
    ~MobVfxA00();       // sub_140102240
    static void operator delete(void* p) { XG::HeapFree(p); }
    void Func1026D0();  // sub_1401026d0
    void Func102720();  // sub_140102720
    void Func102DD0(float frames);  // sub_140102dd0
#define XG_MOB_VFX_SLOT(n) virtual void vf##n();
    XG_MOB_VFX_SLOT(00) XG_MOB_VFX_SLOT(01) XG_MOB_VFX_SLOT(02) XG_MOB_VFX_SLOT(03) XG_MOB_VFX_SLOT(04)
    XG_MOB_VFX_SLOT(05) XG_MOB_VFX_SLOT(06) XG_MOB_VFX_SLOT(07) XG_MOB_VFX_SLOT(08) XG_MOB_VFX_SLOT(09)
    XG_MOB_VFX_SLOT(10) XG_MOB_VFX_SLOT(11) XG_MOB_VFX_SLOT(12) XG_MOB_VFX_SLOT(13) XG_MOB_VFX_SLOT(14)
    XG_MOB_VFX_SLOT(15) XG_MOB_VFX_SLOT(16) XG_MOB_VFX_SLOT(17)
#undef XG_MOB_VFX_SLOT
    virtual int GetState();  // slot 18 (GUESS: name)
    void Func102950();  // sub_140102950
    void Func102810();  // sub_140102810
    void Func102800();  // sub_140102800
    void Func1028A0();  // sub_1401028a0
    void Func1023A0();  // sub_1401023a0
    void Hide();        // sub_1401025c0 (GUESS: name)
    void Func103570(int arg);  // sub_140103570
    void Func102AF0(int arg1, int arg2);  // sub_140102af0
    int m_value08;  // +0x08; SetupState leaves the aura alone unless it is 0
    int m_value0c;  // +0x0c; vf23 skips the two calls while negative
};

class MobVfxOwner : public Vfx::IVfxOwner {
public:
    virtual ~MobVfxOwner() {}
    unsigned char m_pad08[0x08];
    void Func121360();  // sub_140121360
    MobVfx9F0* m_obj10;  // +0x10 (Mob +0x9f0)
    MobVfx9F0* m_obj18;  // +0x18 (Mob +0x9f8)
    MobVfxA00* m_obj20;  // +0x20 (Mob +0xa00)
    unsigned char m_pad28[0x08];  // total 0x30
};

class Mob;
// What IsBusy() is asked with (GUESS).
struct MobBusyArg {
    unsigned char m_pad00[0x4c];
    int m_kind4c;
};
// An ultimate skill that is put in place during the battle; the arrays are by player (GUESS: names).
struct MobSkillFiles {
    MobStatsB0::SkillData* m_data00;
    float m_rate08;
    int m_values0c[14];
    int m_values44[14];
    unsigned char m_pad7c[0x04];
    void* m_motions80[14];
    const Eva::EAN_HEADER* m_animationsf0[14];
    void* m_actions160;
    const struct MobCommandTable* m_commands168;
    void* m_file170;
};
struct MobSubA10 {
    MobSubA10();                     // sub_14010d2d0
    ~MobSubA10();                    // 0x14001f580
    void Reset();                    // sub_14010d7c0 (GUESS: name)
    void Forget(Mob* mob);           // sub_14010d950 (GUESS: name)
    void Func10D880();               // sub_14010d880
    void Func10D990();               // sub_14010d990, clears it
    void Func10D3D0();               // sub_14010d3d0
    void Func10D7A0();               // sub_14010d7a0
    void Func10DAD0(const Eva::EmVector* pos);  // sub_14010dad0
    int Func10D760();                // sub_14010d760
    Eva::EmVector Func10D4B0();      // sub_14010d4b0
    Mob* m_owner00;
    unsigned char m_pad08[0x08];
    Mob* m_mob10;                    // +0x10 (Mob +0xa20), attacker of the last hit; vf61 falls back to its index
    unsigned char m_pad18[0x08];
    Mob* m_mob20;                    // +0x20 (Mob +0xa30), fighter that was hit
    unsigned char m_pad28[0x18];
    unsigned short m_kind40;         // +0x40 (Mob +0xa50)
    unsigned char m_pad42[0x0e];
    int m_value50;                   // +0x50 (Mob +0xa60)
    unsigned char m_pad54[0x2c];
    int m_value80;                   // +0x80 (Mob +0xa90)
    unsigned char m_pad84[0x7c];
};
// What IgnoresHit reads from the hit that arrives (GUESS: layout of a larger record).
struct MobHitSource {
    unsigned char m_pad00[0x19];
    unsigned char m_kind19;  // +0x19; 0x33, 0x34, 0x41 and 0x48..0x4d are ignored
    unsigned char m_pad1a[0x17];
    unsigned char m_team31;  // +0x31; compared with Mob +0x2300 in GBB mode
};
// The action an IsAirborne check is made for.
struct BacType02Movement;
struct MobActionRef {
    unsigned char m_pad00[0x18];
    unsigned int m_flags18;  // +0x18, 1 on the ground, 2 in the air
    unsigned char m_pad1c[0x04];
    short m_bacId20;  // +0x20
    unsigned char m_pad22[0x08];
    short m_airBacId2a;  // +0x2a, negative without one
    short m_targetBacId2c;  // +0x2c, the same with a target
    short m_perBody2e;  // +0x2e, 1 when the size of the body picks the entry (GUESS: names)
};

struct MobSubB10 {
    MobSubB10();                     // sub_140105fd0
    ~MobSubB10();                    // sub_1401062f0
    void Reset();                    // sub_140109460 (GUESS: name)
    void Func10A1D0();               // sub_14010a1d0
    int Func1088F0();                // sub_1401088f0
    void Func1099C0();               // sub_1401099c0, clears it
    void SetOwner(Mob* mob);         // folded, 0x140104980
    void Forget(Mob* mob);           // sub_1401095c0 (GUESS: name)
    Mob* Func107470();               // sub_140107470
    Mob* Func1074A0();               // sub_1401074a0
    Mob* Func1074E0();               // sub_1401074e0
    int Func108630();                // sub_140108630
    Mob* Func107570();               // sub_140107570
    Mob* Func107520();               // sub_140107520
    void Func109DD0(Mob* source, float a, float b, float c);  // observed caller ABI
    void Func108C30(int value);  // observed caller ABI,0x140108c30
    int Func108810(int value);   // observed caller ABI, 0x140108810
    int Func108610();            // sub_140108610
    void Func109B30(int value);  // observed caller ABI, 0x140109b30
    unsigned char m_data[0x4a0];
};
// Object at Mob +0x1198, or the default instance dat_141487b38 when null.
class MobRelation {
public:
    virtual void vf00();
    virtual void Forget(Mob* self, Mob* mob);  // slot 1 (GUESS: name)
    virtual void vf02(); virtual void vf03(); virtual void vf04(); virtual void vf05();
    virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10();
    virtual void Update(Mob* mob);  // slot 11 (GUESS: name)
    virtual void OnHit(Mob* mob, const struct MobHitReaction* hit);  // slot 12 (GUESS: name)
};
struct MobShadowState {
    unsigned char m_pad000[0x10];
    int m_value10;   // +0x010, cleared when an action starts
    unsigned char m_pad014[0x240];
    int m_moved254;  // +0x254, set when the fighter is placed somewhere
};
struct MobShadowHolder {
    MobShadowState* m_state00;
};
struct MobObj11B8 {
    ~MobObj11B8();      // sub_1402a07b0
    static void operator delete(void* p) { XG::HeapFree(p); }
    void Func2A08C0();  // sub_1402a08c0
    void Func2A0800(class MobBody* body, int mode);  // sub_1402a0800
    void Func2A0900(const Eva::EmMatrix* place, class Mob* mob, int arg3);  // sub_1402a0900
    MobShadowState* GetState() {
        return m_holder08 != nullptr ? m_holder08->m_state00 : nullptr;
    }
    void* m_unk00;
    MobShadowHolder* m_holder08;  // +0x08
};
struct MobObj11C0 {
    ~MobObj11C0();     // folded, 0x14001f580
    static void operator delete(void* p) { XG::HeapFree(p); }
    void Reset();      // sub_140114f80 (GUESS: name)
    void Func114F70();  // sub_140114f70 (sets +0x74 to 1)
    void Func115080(float seconds);  // sub_140115080
    int Func114F30(int kind);   // sub_140114f30
    void Func115010(int kind);  // sub_140115010
    void Func115040();  // sub_140115040
};
struct MobObj11B0 {
    void Func101A30(Mob* mob);  // sub_140101a30
};
struct MobObj11A8 {
    ~MobObj11A8();       // sub_14011c8d0
    static void operator delete(void* p) { XG::HeapFree(p); }
    void Func11C9E0();  // sub_14011c9e0
    void Func11CCB0();  // sub_14011ccb0
    void Func11CED0(const int& frame);  // sub_14011ced0
    void Func11CD40(int index, int value, int* arg, int arg4);  // sub_14011cd40 (index 0..9 handled)
};
// Object at MobBadStatus +0x1f0 (Mob +0x11a0); only slot 1 is called.
class MobStatusHook {
public:
    void Func06FFE0();  // 0x14006ffe0
    virtual void vf00();
    virtual void vf01();
    // GUESS: names; the quest mob cast sets its skin and tint (vf05).
    void SetSkin(int skin);  // sub_140070070
    void SetTint(int on, int a, int b, float x, float y, float z);  // sub_1400700e0
    void Func070090(int value);  // sub_140070090
    int GetSkin();  // shared_vfunc_14006F880
    int Func06FA10(int arg);  // sub_14006fa10
    void Func0700C0(void* file);  // sub_1400700c0

    unsigned char m_pad08[0x70];
    int m_state78;  // +0x78; 0x18..0x1a keep the quest mob cast busy (vf78)
};

struct MobBadStatus {
    MobBadStatus();           // sub_1401040f0
    ~MobBadStatus();          // 0x140104370
    void AddTime(unsigned int* time);  // sub_140105080 (GUESS: name)
    void Func104800(int state);        // sub_140104800
    void Func104820();                 // sub_140104820, clears it
    void SetOwner(Mob* mob);           // folded, 0x140104980
    void Func1047A0(int status);       // sub_1401047a0
    void Func1049A0(int status, const int* time);  // sub_1401049a0
    unsigned char m_pad000[0x1e8];
    MobRelation* m_relation1e8;  // +0x1e8 (Mob +0x1198)
    MobStatusHook* m_hook1f0;    // +0x1f0 (Mob +0x11a0)
    MobObj11A8* m_obj1f8;        // +0x1f8 (Mob +0x11a8)
    MobObj11B0* m_obj200;        // +0x200 (Mob +0x11b0)
    MobObj11B8* m_obj208;        // +0x208 (Mob +0x11b8)
    MobObj11C0* m_obj210;        // +0x210 (Mob +0x11c0)
    unsigned char m_pad218[0x08];
};
// Record returned by MobSub11D0::FindAwokenSkill.
struct MobAwokenSkill {
    unsigned char m_pad00[0x08];
    short m_id08;     // +0x08
    unsigned char m_pad0a[0x2c];
    short m_level36;  // +0x36 (vf28/vf29 treat 1 and 10 alike)
};
// Action controller at Mob +0x11d0 (vtable 0x140f6d148, symbolized as
// MobAction). Slot 3 calls a member function pointer on itself; vf39 passes
// several slots that way. The remaining slots are placeholders.
class MobSub11D0 {
public:
    MobSub11D0();   // 0x1400ed660
    ~MobSub11D0();  // sub_1400edbe0
#define XG_MOB_ACTION_SLOT(n) virtual void vf##n();
    XG_MOB_ACTION_SLOT(00) XG_MOB_ACTION_SLOT(01) XG_MOB_ACTION_SLOT(02)
    virtual void Invoke(void (MobSub11D0::*method)());  // slot 3 (GUESS: name)
    XG_MOB_ACTION_SLOT(04) XG_MOB_ACTION_SLOT(05) XG_MOB_ACTION_SLOT(06) XG_MOB_ACTION_SLOT(07)
    XG_MOB_ACTION_SLOT(08) XG_MOB_ACTION_SLOT(09) XG_MOB_ACTION_SLOT(10) XG_MOB_ACTION_SLOT(11)
    XG_MOB_ACTION_SLOT(12) XG_MOB_ACTION_SLOT(13) XG_MOB_ACTION_SLOT(14) XG_MOB_ACTION_SLOT(15)
    XG_MOB_ACTION_SLOT(16) XG_MOB_ACTION_SLOT(17) XG_MOB_ACTION_SLOT(18) XG_MOB_ACTION_SLOT(19)
    XG_MOB_ACTION_SLOT(20) XG_MOB_ACTION_SLOT(21) XG_MOB_ACTION_SLOT(22) XG_MOB_ACTION_SLOT(23)
    XG_MOB_ACTION_SLOT(24) XG_MOB_ACTION_SLOT(25) XG_MOB_ACTION_SLOT(26) XG_MOB_ACTION_SLOT(27)
    XG_MOB_ACTION_SLOT(28) XG_MOB_ACTION_SLOT(29) XG_MOB_ACTION_SLOT(30) XG_MOB_ACTION_SLOT(31)
    XG_MOB_ACTION_SLOT(32) XG_MOB_ACTION_SLOT(33) XG_MOB_ACTION_SLOT(34) XG_MOB_ACTION_SLOT(35)
    XG_MOB_ACTION_SLOT(36) XG_MOB_ACTION_SLOT(37) XG_MOB_ACTION_SLOT(38) XG_MOB_ACTION_SLOT(39)
    XG_MOB_ACTION_SLOT(40)
#undef XG_MOB_ACTION_SLOT
    MobAwokenSkill* FindAwokenSkill();  // nt_awoken_skills_1400EEA10 (GUESS: name)
    void SetCharge(int value);   // sub_1400ee4c0 (GUESS: name)
    void SetRate(float value);   // sub_1400ef800 (GUESS: name)
    int GetSound();              // nt_xenokit_audio_library_1400EE9B0
    void Func0F6C90();           // sub_1400f6c90
    void Forget(unsigned short index);  // sub_1400ef500 (GUESS: name)
    unsigned char m_pad008[0x10];
    void* m_data018;  // +0x018 (Mob +0x11e8), what slot 5 works on
    unsigned char m_pad020[0x08];
    union {
        void* m_sets28[14];  // +0x028 (Mob +0x11f8), BAC files
        struct {
            void* m_common28[5];
            void* m_sets50[9];  // +0x050 (Mob +0x1220), by skill slot
        };
    };
    void* m_set98;    // +0x098 (Mob +0x1268)
    unsigned char m_pad0a0[0x18];
    int m_bacId0b8;   // +0x0b8 (Mob +0x1288), the action that runs
    unsigned char m_pad0bc[0x04];
    const unsigned int* m_entry0c0;  // +0x0c0 (Mob +0x1290), BAC entry; its flags come first
    unsigned char m_pad0c8[0x04];
    int m_previousFrame0cc;   // +0x0cc (Mob +0x129c), 16.16 frame before the current one
    int m_value0d0;   // +0x0d0 (Mob +0x12a0)
    unsigned char m_pad0d4[0x24];
    float m_rate0f8;  // +0x0f8 (Mob +0x12c8), speed of the action
    unsigned char m_pad0fc[0x18];
    int m_value114;   // +0x114 (Mob +0x12e4), given to the state object when the ki runs out
    int m_value118;   // +0x118 (Mob +0x12e8)
    unsigned char m_pad11c[0x244];
    unsigned int m_flags360;  // +0x360 (Mob +0x1530); 0x20 while ReplaceAction runs the entries
    unsigned char m_pad364[0x1c];
    float m_turn380;  // +0x380 (Mob +0x1550), share of the turn made in one step, 0 for the usual one (GUESS: name)
    unsigned char m_pad384[0x6c];
    int GetStateId() const { return m_state3f0; }
    int GetBacId() const { return m_bacId0b8; }
    int m_state3f0;   // +0x3f0 (Mob +0x15c0); 0x12 and 0x33 enable the awoken rates
    int m_previousState3f4;  // +0x3f4 (Mob +0x15c4)
    class IMobState* m_states3f8[0x56];  // +0x3f8 (Mob +0x15c8), by MobStateId
    union {
        void* m_value6a8;  // +0x6a8 (Mob +0x1878), cleared by SetupState
        int m_absorbs6a8;  // GUESS: name
    };
    union {
        void* m_pointer6b0;
        int m_value6b0;
    };
};
// Object pointed to by Mob +0x9d8; vf23 calls these resets in order.
struct MobObj9D8 {
    ~MobObj9D8();        // sub_140115660
    static void operator delete(void* p) { XG::HeapFree(p); }
    void Func17440();  // sub_140117440
    void Func117760();  // sub_140117760
    void Func117270(int arg1, int arg2);  // sub_140117270
    void Func17480();  // sub_140117480
    void Func17710();  // sub_140117710
    void Func17540();  // sub_140117540
    void Func176C0();  // sub_1401176c0
    void Func17610();  // sub_140117610
    void Play(int a, int b, Eva::EmVector pos, Eva::EmVector dir, int flag);  // sub_140116350 (GUESS: name)
    void Func17380();  // sub_140117380
    void Func117050(int slot, const void* skill);  // sub_140117050
    void Func16210();  // sub_140116210
    void Func1158D0();  // sub_1401158d0
    void Func115D70();  // sub_140115d70
    void Func115CC0(int slot, const void* skill);  // sub_140115cc0
    void Func115E30(const struct MobHitEntry* entry, unsigned __int64 command);  // sub_140115e30
    void Func116030(const struct MobHitEntry* entry, unsigned __int64 command, Eva::EmVector pos, Eva::EmVector dir);  // sub_140116030
    unsigned char m_pad000[0x178];
    int m_skillSlot178;  // +0x178, slot of the skill the effects belong to, -1 for none
    unsigned char m_pad17c[0xe4];
    int m_value260;  // +0x260
};
// Warp in progress, Mob +0x1bf0 (GUESS).
// What starts such a way, the entry of the action fills it.
struct MobPathParam {
    short m_kind00;            // 0 ahead of the target, 1 at an offset, 2, 3 stops at the ground (GUESS)
    unsigned short m_flags02;  // 1 turns to the target, 2 constant speed, 4 pitches to it, 8 bone to bone, 0x40 quest object
    union {
        int m_value04;  // +0x04 (Mob +0x1bf4), frames
        float m_speed04;  // with flag 2
    };
    int m_lead08;         // +0x08, frames before the path ends that the target is followed
    int m_bone0c;         // +0x0c
    int m_targetBone10;   // +0x10
    unsigned char m_pad14[0x0c];
    Eva::EmVector m_offset20;    // +0x20
};
struct MobSub1BF0 : MobPathParam {
    MobSub1BF0();
    void Reset();  // 0x1400d5430 (GUESS: name)
    Eva::EmVector m_start30;     // +0x30
    Eva::EmVector m_end40;       // +0x40
    float m_time50;              // +0x50
    int m_value54;
    int m_value58;
    int m_warps5c;               // +0x5c, compared with Mob +0x2730 of the target
    Eva::EmVector m_dest60;      // +0x60
    Eva::EmVector m_control70;   // +0x70, what pulls the curve
    unsigned int m_step80;       // +0x80
    unsigned char m_pad84[0x0c];
    Eva::EmVector m_velocity90;  // +0x90, last movement of the target
    Eva::EmVector m_dira0;       // +0xa0
    float m_ceilingb0;           // +0xb0
    unsigned char m_padb4[0x0c];
};
// Mob +0x63f0 (GUESS).
struct MobSub63F0 {
    MobSub63F0() { Reset(); }
    int IsActive();  // sub_1402a22b0 (GUESS: name)
    void Advance(float seconds);  // sub_1402a22c0 (GUESS: name)
    void Reset();    // sub_1402a2290 (GUESS: name)
    int m_active00;  // +0x00 (Mob +0x63f0)
    int m_value04;
    int m_value08;
    int m_value0c;
    float m_value10;
    float m_value14;
    float m_time18;   // frames
    float m_total1c;
    float m_fade20;
    int m_value24;
    int m_flags28;   // +0x28 (Mob +0x6418)
};
struct MobSub1CF0 {
    MobSub1CF0();
    void Reset();  // sub_14010b300 (GUESS: name)
    void Update(class Mob* mob, const int& frame);  // sub_14010b5d0 (GUESS: name)
    float m_height00;  // +0x00 (Mob +0x1cf0), floor used instead of the one below while bit 1 is set
    unsigned int m_flags04;  // +0x04 (Mob +0x1cf4)
    unsigned char m_pad08[0x0c];
};
struct MobSub1D04 {
    MobSub1D04();
    void Reset();  // sub_14010b2f0 (GUESS: name)
    void Func10B3A0();  // 0x14010b3a0
    void Update(class Mob* mob, const int& frame);  // sub_14010b430 (GUESS: name)
    unsigned char m_pad00[0x10];
    int m_splashFrames10;  // +0x10 (Mob +0x1d14), 16.16 frames until the next splash (GUESS: names)
    int m_splashed14;      // +0x14 (Mob +0x1d18), the last look found water
    float m_value18;  // +0x18 (Mob +0x1d1c), the quest cast's value 370
    int m_value1c;  // +0x1c (Mob +0x1d20), set to 0x39 by vf21
    unsigned char m_pad20[0x04];
};
// Vector of 4-byte elements (sub_1400602e0 frees it through XG::HeapFree).
struct MobSub602E0 {
    MobSub602E0() : m_begin(nullptr), m_end(nullptr), m_capacity(nullptr) {}
    ~MobSub602E0();  // sub_1400602e0
    void Clear() { m_end = m_begin; }
    int* m_begin;
    int* m_end;
    int* m_capacity;
};
struct MobVec18 {
    MobVec18();   // sub_14004c200
    ~MobVec18();  // 0x14003e8b0
    void Reserve(unsigned __int64 count, MobVec18* self);  // sub_1400be940 (GUESS: name)
    void* m_begin;
    void* m_end;
    void* m_capacity;
};
// Vector of {id, mob} links (sub_14006f480 destroys it).
struct MobLink {
    int m_id;
    Mob* m_mob;
};
struct MobSub6F480 {
    MobSub6F480() : m_begin(nullptr), m_end(nullptr), m_capacity(nullptr) {}
    ~MobSub6F480();  // sub_14006f480
    void Clear() { m_end = m_begin; }
    MobLink* m_begin;
    MobLink* m_end;
    MobLink* m_capacity;
};
struct MobSub1FD0 {
    MobSub1FD0();
    ~MobSub1FD0();  // sub_1400bffc0
    void Forget(Mob* mob);  // sub_14010f900 (GUESS: name)
    void Func10F740();      // sub_14010f740
    void Func10FBA0();      // sub_14010fba0
    int Func10F490();       // sub_14010f490
    Eva::EmVector* Func10F2D0(Eva::EmVector* out);  // sub_14010f2d0
    void Func10F940();      // sub_14010f940
    int Func10F1F0();       // sub_14010f1f0
    Eva::EmVector Func10EEF0();  // sub_14010eef0
    void* Func10F260();     // sub_14010f260
    void Func110E60();      // sub_140110e60, forgets the target
    int HasRequest() const { return *reinterpret_cast<const int*>(&m_ptr238); }
    void ClearRequest() {
        m_value230 = 0;
        m_id234 = -1;
        m_ptr238 = nullptr;
    }
    int Func10F430();  // shared_vfunc_14010F430
    struct MobPointSource* Func10F420();  // shared_vfunc_14010F420
    Eva::EmVector Func10E900();  // sub_14010e900
    Eva::EmVector Func10EA70();  // sub_14010ea70
    Eva::EmVector Func10E870();  // sub_14010e870
    void* Func10F310();     // sub_14010f310
    // Inlined into Mob::vf43; the two early returns keep the bounds unfused.
    Mob* GetTarget() const {
        if (m_target_mode164 >= 2) {
            return nullptr;
        }
        if (m_target_mode164 < 0) {
            return nullptr;
        }
        return m_target050;
    }
    // Entry of the table at +0x240 (Mob +0x2210), cleared by vf23.
    struct Slot {
        int m_lo;  // 1 while the fighter aims at this one
        int m_hi;  // frames left, a float
        int m_id;
        float& Time() { return reinterpret_cast<float&>(m_hi); }
        void Clear() {
            m_lo = 0;
            m_hi = 0;
            m_id = -1;
        }
    };
    unsigned char m_pad000[0x14];
    int m_value014;     // +0x014 (Mob +0x1fe4)
    unsigned char m_pad018[0x38];
    Mob* m_target050;   // +0x050 (Mob +0x2020), read by vf43 while +0x164 is 0 or 1
    int m_value058;     // +0x058 (Mob +0x2028)
    unsigned char m_pad05c[0x3c];
    unsigned int m_value098;  // +0x098 (Mob +0x2068)
    unsigned char m_pad09c[0x3c];
    int m_value0d8;  // +0x0d8 (Mob +0x20a8), slot given to SetTargetSlot
    unsigned char m_pad0dc[0x88];
    int m_target_mode164;  // +0x164 (Mob +0x2134)
    unsigned char m_pad168[0x08];
    int m_value170;  // +0x170 (Mob +0x2140)
    int m_value174;  // +0x174 (Mob +0x2144)
    unsigned char m_pad178[0xb8];
    int m_value230;     // +0x230 (Mob +0x2200)
    int m_id234;        // +0x234 (Mob +0x2204)
    union {
        void* m_ptr238;  // +0x238 (Mob +0x2208)
        struct {
            int m_value238;
            union { int m_time23c; float m_requestTime23c; };  // +0x23c (Mob +0x220c), given to the slot of the fighter aimed at
        };
    };
    Slot m_slots240[14];  // +0x240..+0x2e8 (Mob +0x2210)
    int m_slot_count2e8;  // +0x2e8 (Mob +0x22b8)
    int m_id2ec;        // +0x2ec (Mob +0x22bc)
    int m_id2f0;        // +0x2f0 (Mob +0x22c0)
    union {
        int m_value2f4;     // +0x2f4 (Mob +0x22c4)
        float m_guardTime2f4;  // frames since the guard went up (GUESS: name)
    };
    float m_breakTime2f8;   // +0x2f8 (Mob +0x22c8) frames left of the stamina break
    float m_breakTotal2fc;  // +0x2fc (Mob +0x22cc) its whole length
    int m_track300;     // +0x300 (Mob +0x22d0); 1 accumulates damage into +0x304
    float m_damage304;  // +0x304 (Mob +0x22d4)
    int m_value308;     // +0x308 (Mob +0x22d8)
    int m_id30c;        // +0x30c (Mob +0x22dc)
    unsigned char m_pad310[0x04];
    int m_count314;     // +0x314 (Mob +0x22e4); vf21 clears it and calls body slot 43
    int m_color318;     // +0x318 (Mob +0x22e8), colour set of the transformation
    int m_kind31c;      // +0x31c (Mob +0x22ec); vf19 keeps the body for some kinds
    int m_value320;     // +0x320 (Mob +0x22f0)
    int m_value324;     // +0x324 (Mob +0x22f4)
    int m_partSet328;   // +0x328 (Mob +0x22f8), part set worn for the action, -1 for none
    int m_restore32c;   // +0x32c (Mob +0x22fc), the next action puts the costume back on
    int m_event_id330;  // +0x330 (Mob +0x2300), passed to QmlIdToEventCast
    int m_value334;     // +0x334 (Mob +0x2304); vf43 picks the gate test by it
    float m_stamina338; // +0x338 (Mob +0x2308)
    float m_stamina33c; // +0x33c (Mob +0x230c), before it was filled up
    int m_value340;     // +0x340 (Mob +0x2310)
    int m_value344;     // +0x344 (Mob +0x2314)
    int GetEventId() const { return m_event_id330; }
    int m_value348;     // +0x348 (Mob +0x2318), the effects of the gauge play while it is positive
    int m_value34c;     // +0x34c (Mob +0x231c)
    int m_reviveSlot350;  // +0x350 (Mob +0x2320), -1 for none (GUESS: name)
    unsigned char m_pad354[0x04];
};
struct MobSub577F0 {
    MobSub577F0() : m_begin00(nullptr), m_end08(nullptr) { *reinterpret_cast<int**>(m_pad10) = nullptr; }
    ~MobSub577F0();  // 0x1400577f0
    void Clear() { m_end08 = m_begin00; }
    const int* begin() const { return m_begin00; }
    const int* end() const { return m_end08; }
    int* m_begin00;  // +0x00, a vector of bit numbers
    int* m_end08;
    unsigned char m_pad10[0x08];
    short m_command18;  // +0x18 (Mob +0x2340), command another machine gave
    unsigned char m_pad1a[0x02];
    float m_time1c;  // +0x1c (Mob +0x2344), how long it holds (GUESS)
    float m_scale20;  // +0x20 (Mob +0x2348)
    float m_scale24;  // +0x24 (Mob +0x234c), final factor of vf28/vf29
    float m_scale28;  // +0x28 (Mob +0x2350)
    int m_value2c;  // +0x2c (Mob +0x2354)
};
struct MobSubC0050 {
    MobSubC0050();          // 0x1400bfbf0
    void SetOwner(Mob* mob) { *reinterpret_cast<Mob**>(m_data + 0x08) = mob; }
    ~MobSubC0050();         // loc_1400c0050
    void Forget(Mob* mob);  // sub_14011e110 (GUESS: name)
    void SetFirst(Mob* mob) { *reinterpret_cast<Mob**>(m_data + 0x10) = mob; }
    void SetSecond(Mob* mob) { *reinterpret_cast<Mob**>(m_data + 0x18) = mob; }
    unsigned char m_data[0x20];
};

struct MobListIterator {
    MobListIterator(void* node) : m_node(node) {}
    void* m_node;
};
// std::remove over the list (0x1400bea80).
MobListIterator MobListRemove(MobListIterator first, MobListIterator last, class Mob* mob);
struct MobList2840 {
    MobList2840() : m_head(nullptr), m_size(0) { m_head = NewNode(nullptr, nullptr); }
    void* NewNode(void* next, void* previous);  // sub_140047200 (GUESS: name)
    MobListIterator Begin() { return *static_cast<void**>(m_head); }
    MobListIterator End() { return m_head; }
    MobListIterator Erase(MobListIterator first, MobListIterator last);  // 0x1400e14e0
    ~MobList2840() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // sub_1400e1050
    void* m_head;
    unsigned __int64 m_size;
};

struct MobSub13B0 {
    MobSub13B0();                // sub_1400bec20
    ~MobSub13B0();               // 0x14001f580
    void Func10B1F0(int value);  // sub_14010b1f0
    void Func10B3C0(int value);  // sub_14010b3c0
    int Func10B280(int value);   // sub_14010b280
    int Func10B2C0(int value);   // sub_14010b2c0
    void Func10B320(int value, const struct ::MobVfxParam& param, int kind, int arg);  // sub_14010b320, keeps the effect
    unsigned char m_data[0x13b0];
};
// Which attacks a counter skill answers, by the attacker's skill slot.
struct MobSkillCounter {
    short m_level00;    // +0x00 highest shot level that is answered
    int m_super04;      // +0x04 answers super skills (slots 0 to 3)
    int m_ultimate08;   // +0x08 answers ultimate skills (slots 4 and 5)

    __forceinline int Answers(int slot) const {
        switch (slot) {
        case 0:
        case 1:
        case 2:
        case 3:
            return m_super04 != 0;
        case 4:
        case 5:
            return m_ultimate08 != 0;
        case 7:
            return 1;
        }
        return 0;
    }
};
struct MobSub6430 {
    MobSub6430();
    void Func274710();  // sub_140274710
    ~MobSub6430();  // sub_140274930
    unsigned char m_pad000[0x1c];
    int m_hasHitPos01c;         // +0x1c (Mob +0x644c)
    unsigned char m_pad020[0x20];
    MobVec4 m_hitPos040;        // +0x40 (Mob +0x6470), where the fighter was hit (GUESS: name)
    unsigned char m_pad050[0x80];
    int m_checked0d0;           // +0xd0 (Mob +0x6500), the next one is up to date
    int m_altCancel0d4;         // +0xd4 (Mob +0x6504)
    unsigned int m_layer_mask;  // +0xd8 (Mob +0x6508), last mask applied by Mob::vf45
    unsigned char m_pad0dc[0x04];
    int m_value0e0;             // +0xe0 (Mob +0x6510)
    int m_portraitState0e4[4][3];  // +0xe4 (Mob +0x6514), 1 once the portrait is prepared
    int m_portraitWait114;         // +0x114 (Mob +0x6544), frames until the next step
    int m_portraitsDone118[4];     // +0x118 (Mob +0x6548)
    int m_value128;             // +0x128 (Mob +0x6558)
    int m_value12c;             // +0x12c (Mob +0x655c), returned by GetFpfValue
    int m_value130;             // +0x130 (Mob +0x6560)
    int m_value134;             // +0x134 (Mob +0x6564)
    int m_value138;             // +0x138 (Mob +0x6568)
    unsigned char m_pad13c[0x04];
    float m_value140;           // +0x140 (Mob +0x6570)
    unsigned char m_pad144[0x0c];
    MobVec4 m_vec150;           // +0x150 (Mob +0x6580)
    unsigned char m_pad160[0x04];
    unsigned char m_flag164;    // +0x164 (Mob +0x6594), cleared by vf03 for itself
    unsigned char m_pad165[0x03];
    int m_value168;              // +0x168 (Mob +0x6598)
    int m_overridden16c;         // +0x16c (Mob +0x659c)
    unsigned char m_override170[0x70];  // +0x170 (Mob +0x65a0), a MobSkillOverride
    int m_overrideSlot1e0;       // +0x1e0 (Mob +0x6610), its last field
    int m_value1e4;              // +0x1e4 (Mob +0x6614)
    int m_value1e8;              // +0x1e8 (Mob +0x6618)
    int m_value1ec;              // +0x1ec (Mob +0x661c)
    unsigned __int64 m_value1f0; // +0x1f0 (Mob +0x6620)
    int m_value1f8;              // +0x1f8 (Mob +0x6628)
    int m_value1fc;              // +0x1fc (Mob +0x662c)
    int m_value200;              // +0x200 (Mob +0x6630)
    float m_swayCost204;         // +0x204 (Mob +0x6634)
    float m_value208;            // +0x208 (Mob +0x6638)
    MobSkillCounter m_counter20c;  // +0x20c (Mob +0x663c), status 0x16
    int m_id218;                // +0x218 (Mob +0x6648), -1 when unset; vf20 clears it
    int m_id21c;                // +0x21c (Mob +0x664c)
    float m_value220;           // +0x220 (Mob +0x6650)
    short m_value224;           // +0x224 (Mob +0x6654)
    int m_super228;             // +0x228 (Mob +0x6658)
    int m_ultimate22c;          // +0x22c (Mob +0x665c)
    int m_awoken230;            // +0x230 (Mob +0x6660)
    int m_value234;             // +0x234 (Mob +0x6664)
    MobSkillCounter m_counter238;  // +0x238 (Mob +0x6668), status 0x18
    unsigned char m_pad244[0x04];

    // Reflecting skill, status 0x17 (level at +0x224).
    __forceinline int Reflects(int slot) const {
        switch (slot) {
        case 0:
        case 1:
        case 2:
        case 3:
            return m_super228 != 0;
        case 4:
        case 5:
            return m_ultimate22c != 0;
        case 6:
            return m_awoken230 != 0;
        case 8:
            return 0;
        }
        return 1;
    }
};
static_assert(sizeof(MobSub6430) == 0x248, "MobSub6430 size");

struct MobList6678 {
    MobList6678() : m_head(nullptr), m_size(0) { m_head = NewHead(); }
    void* NewHead();  // sub_1400df230 (GUESS: name)
    ~MobList6678() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // sub_1400e1000
    struct Node { Node* m_left; Node* m_parent; Node* m_right; };
    void EraseTree(Node* root);  // sub_1400df310
    __forceinline void ClearNodes() {
        Node*& head = reinterpret_cast<Node*&>(m_head);
        Node* first = head;
        EraseTree(first->m_parent);
        head->m_parent = first;
        head->m_left = head;
        head->m_right = head;
        m_size = 0;
    }
    struct Inner { int& Func0C0070(const int* key); };  // 0x1400c0070, operator[] of the inner map
    Inner* Func0C0110(const int* key);  // 0x1400c0110, operator[]
    void* m_head;
    unsigned __int64 m_size;
};

// Result of MobBody slot 104; vf21 resets +0x7c to 1.0f.
struct MobBodyAnim {
    unsigned char m_pad00[0x28];
    int m_value28;  // +0x28, RevertForm hands it back to vf21
    unsigned char m_pad2c[0x04];
    float m_value30;  // +0x30, the last frame (GUESS)
    float m_first34;  // +0x34, frames that are repeated (GUESS)
    float m_last38;  // +0x38
    float m_value3c;  // +0x3c
    unsigned char m_pad40[0x04];
    float m_value44;  // +0x44
    unsigned int m_flags48;  // +0x48
    unsigned char m_pad4c[0x2c];
    float m_value78;  // +0x78, the frame (GUESS)
    float m_value7c;  // +0x7c
    unsigned char m_pad80[0x04];
    float m_value84;  // +0x84
    unsigned char m_pad88[0xac];
    float m_value134;  // +0x134
};

// Polymorphic body object at Mob +0x4d8. Only the called slots have
// recovered signatures; the rest are placeholders that keep the slot order.
class MobBody {
public:
    virtual void vf00(struct MobBcsFile* file);
    virtual void vf01(float arg1, int arg2);
    virtual void vf02(float seconds);
    virtual void vf03(float seconds);
    virtual void vf04(float seconds, int still);
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09(void* arg);
    virtual void vf10();
    virtual void vf11(void* arg);
    virtual void vf12();
    virtual void vf13(void* arg);
    virtual void vf14(void* arg);
    virtual void vf15(void* arg);
    virtual void vf16(void* arg);
    virtual void vf17(void* arg);
    virtual void vf18(void* arg);
    virtual void vf19();
    virtual void vf20(short motion, void* pose, int arg3);
    virtual void vf21(int part, int arg2, float arg3, int arg4);  // slot 21
    virtual void vf22();
    virtual void vf23();
    virtual void vf24(short id, void* motion);
    virtual void vf25(int motion);
    virtual void SetPartSet(int index);  // slot 26 (GUESS: name)
    virtual void vf27(int partSet, int arg2, int arg3);
    virtual void vf28();
    virtual int GetFpfVariant();  // slot 29 (GUESS: name)
    virtual int vf30();  // slot 30, the kind of body (GUESS)
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34(void* arg);
    virtual void vf35(void* world);
    virtual void vf36(int arg);
    virtual void vf37();
    virtual void vf38();
    virtual void vf39(int color);
    virtual void vf40(int color, int extra);
    virtual void vf41();
    virtual void vf42(float arg1);
    virtual void vf43();  // called by Mob::vf21 without arguments
    virtual void vf44();
    virtual void vf45();
    virtual void vf46();
    virtual void vf47();
    virtual void vf48();
    virtual void vf49(int arg);
    virtual void vf50();
    virtual void vf51();
    virtual void vf52();
    virtual void vf53(int enable, int arg);  // slot 53, toggled by Mob::vf39
    virtual void vf54();
    virtual void vf55();
    virtual void vf56();
    virtual void vf57();
    virtual void vf58(int arg1, int arg2, float arg3);
    virtual void vf59(const Eva::EmVector* pos);  // slot 59
    virtual void vf60(const Eva::EmMatrix* rotation);
    virtual void vf61();
    virtual void vf62();
    virtual void vf63();
    virtual void vf64();
    virtual int GetRootNode(int arg);  // slot 65 (GUESS: name)
    virtual void vf66(Eva::EmVector* out, int bone);
    virtual void vf67();
    virtual Eva::EmQuat vf68(unsigned short bone);
    virtual void vf69();
    virtual Eva::EmVector vf70(int arg);  // slot 70, a size: z is the height (GUESS)
    virtual void vf71();
    virtual void vf72(Eva::EmMatrix& out, unsigned int arg2);  // CameraScouter caller-ABI view; original types/names unproved
    virtual void vf73();
    virtual void vf74();
    virtual void vf75(const Eva::EmVector* value);
    virtual const Eva::EmVector* vf76();
    virtual void vf77(const Eva::EmVector* value);
    virtual const Eva::EmVector* vf78();
    virtual int vf79(float damage);  // 0x1400c9910
    virtual void vf80();
    virtual void vf81();
    virtual void vf82();
    virtual void vf83(float arg);
    virtual void vf84();
    virtual void vf85();
    virtual void vf86();
    virtual void vf87();
    virtual void vf88();
    virtual void vf89();
    virtual void vf90();
    virtual void SetLayerWeight(unsigned int index, float weight, unsigned int mask);  // GUESS: name
    virtual void vf92(float weight, float arg2, unsigned int flags, MobBody* target, int bone, Eva::EmVector pos);  // turns the head (GUESS)
    virtual void vf93();
    virtual const int* vf94();
    virtual void SetRotation(const Eva::EmQuat& rotation);  // slot 95 (GUESS: name)
    virtual void vf96();
    virtual float vf97();
    virtual void vf98();
    virtual void vf99();
    virtual void vf100();
    virtual float vf101();
    virtual void vf102();
    virtual void vf103();
    virtual struct MobBodyAnim* vf104(int index);  // slot 104; vf21 passes -1
    virtual void vf105();
    virtual void vf106();
    virtual void vf107();
    virtual int vf108(void* view, float scale, int arg3, int arg4);  // slot 108, used by Mob::vf43
    virtual void vf109(int arg1, int arg2);
    virtual void vf110();
    virtual void vf111();
    virtual void vf112();
    virtual void vf113();
    virtual void vf114();
    virtual void vf115();
    virtual void vf116();
    virtual void vf117(int arg1);
    virtual void vf118();
    virtual void vf119();
    virtual void vf120();
    virtual void vf121();
    virtual void vf122();
    virtual void vf123(int arg1, void* arg2);
    virtual void vf124(int arg1, int motion, float arg3, int arg4, float arg5, int arg6, float arg7);
    virtual void* vf125(int layer);
    virtual void vf126();
    virtual void vf127();
    virtual const struct MobMotionState* vf128(int layer);
    virtual float vf129(int layer);
    virtual void vf130(int arg1, const char* prefix);  // slot 130, material names by prefix
    virtual void vf131(int arg1, const char* prefix);
    virtual void vf132(int color, int arg2, const char* prefix);
    virtual void vf133();
    virtual void vf134();
    virtual void vf135();
    virtual void vf136();
    virtual void vf137();
    virtual void vf138();
    virtual void vf139(const Eva::EmMatrix* world);
    virtual const Eva::EmMatrix* vf140();
    virtual void vf141();
    virtual void vf142();
    virtual void vf143();
    virtual void vf144();
    virtual void vf145();
    virtual void Func146(float value, int arg);  // slot 146; vf50 passes 0.0f, 1
    virtual void vf147();
    virtual void vf148();
    virtual void vf149();
    virtual void vf150(int arg);
    virtual void vf151();
    virtual void vf152();
    virtual void vf153();
    virtual void vf154();
    virtual int vf155();  // slot 155, read by the quest mob cast (vf51)
    virtual void vf156();
    virtual void vf157();
    virtual void vf158();
    virtual void vf159();
    virtual void vf160();
    virtual void vf161();
    virtual short vf162();
    virtual void vf163();
    virtual void vf164();
    virtual void vf165();
    virtual Eva::Skeleton* GetSkeleton();  // slot 166 (GUESS: name)
    virtual void vf167();
    virtual void vf168();
    virtual void vf169();
    virtual void vf170();
    virtual void vf171();
    virtual void vf172();
    virtual void Func173(int arg);  // slot 173; vf24 passes -1
    virtual void vf174(int arg);
};

// Object at Mob +0x4e0, owned and deleted through its virtual destructor.
// Physics character owned at Mob +0x4e0 (0x120 bytes).
class PhysVarChar {
public:
    PhysVarChar(void* world, class Mob* owner);  // 0x140141040
    virtual ~PhysVarChar();
    virtual int vf01();  // 1 keeps a list of bodies, 2 is asked for them
    virtual void Activate();  // slot 2 (GUESS: name)
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();  // called by Mob::vf21
    virtual void vf06(int* frames);  // slot 6; vf39 passes the frame count
    virtual void vf07();
    virtual void Deactivate();  // slot 8 (GUESS: name)
    virtual void vf09();  // slot 9; vf19 calls it after setting Mob +0x78 bit 0
    Eva::EmVector GetPos();             // sub_14013efe0
    void* GetBody();                    // 0x14013eff0
    void SnapToGround();                // sub_140140130 (GUESS: name)
    void SetPos(const Eva::EmVector& pos);  // sub_140140340
    void SetRadius(float value);        // sub_1401402f0 (GUESS: name)
    void Func141230(int value);         // sub_140141230
    void Func1412C0(int value);         // sub_1401412c0
    void Func141240(int value);         // sub_140141240
    void Func141280(int value);         // sub_140141280
    void Func1412D0(int a, int b);      // sub_1401412d0
    int Func141500();                   // sub_140141500
    void GetBodyIds(std::vector<unsigned int>* out);  // sub_140141440 (GUESS: name)
    struct Shape { unsigned char m_pad00[0x50]; int m_priority50; unsigned char m_pad54[0x04]; };
    struct Shapes { Shape* m_entries00; };
    const Shapes* GetShapes() const { return *reinterpret_cast<Shapes* const*>(m_padF4 + 0x0c); }
    const std::vector<unsigned int>& BodyIds() const { return *reinterpret_cast<const std::vector<unsigned int>*>(m_padF4 + 0x14); }
    unsigned char m_pad08[0x80];
    float m_value88;  // +0x88
    unsigned char m_pad8c[0x24];
    float m_groundHeightb0;  // +0xb0
    float m_ceilingHeightb4;  // +0xb4
    unsigned __int64 m_groundFlagsb8;  // +0xb8
    MobVec4 m_upc0;  // +0xc0
    unsigned char m_padd0[0x04];
    int m_hasFloord4;  // +0xd4
    float m_floorHeightd8;  // +0xd8
    int m_onGrounddc;  // +0xdc
    unsigned char m_pade0[0x04];
    float m_stepe4;  // +0xe4
    int m_slidinge8;  // +0xe8 (GUESS: name)
    int m_wallec;  // +0xec (GUESS: name)
    int m_valueF0;  // +0xf0; vf39 toggles body slot 53 by it
    unsigned char m_padF4[0x1c];
    int m_value110;  // +0x110, read by the quest mob cast (vf51)
    unsigned char m_pad114[0x0c];
};
static_assert(sizeof(PhysVarChar) == 0x120, "observed allocation size");

struct PhysWorldEntry {
    unsigned char m_pad00[0x70];
    void* m_world70;  // +0x70
};

// Message argument of Mob::vf11.
struct MobMessageHead {
    unsigned char m_pad00[0x02];
    signed char m_target02;  // +0x02
};

class MobMessage {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual int GetType();  // slot 3
    MobMessageHead* m_head08;  // +0x08
};

// Commands of a skill slot; the entries follow at an offset (GUESS: names).
struct MobCommandTable {
    const unsigned char* GetEntries() const {
        return m_offset0c < 0x10 ? nullptr : reinterpret_cast<const unsigned char*>(this) + m_offset0c;
    }
    unsigned char m_pad00[0x08];
    int m_count08;
    unsigned int m_offset0c;
};

// Polymorphic (vf22 calls slot 40); the other slots are placeholders.
class MobState4E8 {
public:
#define XG_MOB_STATE_SLOT(n) virtual void vf##n();
    XG_MOB_STATE_SLOT(00) XG_MOB_STATE_SLOT(01) XG_MOB_STATE_SLOT(02) XG_MOB_STATE_SLOT(03)
    XG_MOB_STATE_SLOT(04) XG_MOB_STATE_SLOT(05) XG_MOB_STATE_SLOT(06) XG_MOB_STATE_SLOT(07)
    XG_MOB_STATE_SLOT(08) XG_MOB_STATE_SLOT(09) XG_MOB_STATE_SLOT(10) XG_MOB_STATE_SLOT(11)
    XG_MOB_STATE_SLOT(12) XG_MOB_STATE_SLOT(13) XG_MOB_STATE_SLOT(14) XG_MOB_STATE_SLOT(15)
    XG_MOB_STATE_SLOT(16) XG_MOB_STATE_SLOT(17) XG_MOB_STATE_SLOT(18) XG_MOB_STATE_SLOT(19)
    XG_MOB_STATE_SLOT(20) XG_MOB_STATE_SLOT(21) XG_MOB_STATE_SLOT(22) XG_MOB_STATE_SLOT(23)
    XG_MOB_STATE_SLOT(24) XG_MOB_STATE_SLOT(25) XG_MOB_STATE_SLOT(26) XG_MOB_STATE_SLOT(27)
    XG_MOB_STATE_SLOT(28) XG_MOB_STATE_SLOT(29) XG_MOB_STATE_SLOT(30) XG_MOB_STATE_SLOT(31)
    XG_MOB_STATE_SLOT(32) virtual int vf33(int arg1, int arg2); XG_MOB_STATE_SLOT(34) XG_MOB_STATE_SLOT(35)
    XG_MOB_STATE_SLOT(36) XG_MOB_STATE_SLOT(37) XG_MOB_STATE_SLOT(38) XG_MOB_STATE_SLOT(39)
#undef XG_MOB_STATE_SLOT
    virtual void Func40(float arg1, float arg2);  // slot 40; vf22 passes 0.0f, 0.0f
    void Reset(int mode);  // sub_1401f62a0 (GUESS: name)
    void Func1F6370(int strength, float duration);  // sub_1401f6370
    void Func1F63B0();     // sub_1401f63b0
    void Func1F7850();     // sub_1401f7850
    void Func1F78D0();     // sub_1401f78d0
    void Func1F7840();     // sub_1401f7840
    unsigned char m_pad08[0x10];
    int m_value18;  // +0x18
    unsigned char m_pad1c[0xd2c];
    void* m_padd48;  // +0xd48, the pad (ChangeController of Change/ChangeView)
    unsigned char m_padd50[0x08];
    const MobCommandTable* m_commandsd58[9];  // +0xd58, by skill slot
};

// Hit tables handed to Mob::vf73 (GUESS: names). Only the read fields are named.
struct MobHitEntry {
    unsigned short m_code00;   // +0x00
    unsigned char m_pad02[0x02];
    unsigned short m_damage04;  // +0x04
    unsigned short m_ki06;      // +0x06
    float m_recover08;          // +0x08, share of the damage that can be recovered
    short m_value0c;
    short m_value0e;
    short m_value10;
    short m_value12;
    unsigned char m_value14;
    unsigned char m_pad15[0x03];
    short m_value18;
    short m_value1a;
    unsigned char m_value1c;
    unsigned char m_pad1d[0x03];
    short m_value20;
    short m_value22;
    unsigned char m_value24;
    unsigned char m_pad25[0x0b];
    short m_stop30;            // +0x30, hit stop of the attacker, frames
    short m_remoteTime32;      // +0x32, frames
    unsigned short m_stop34;   // +0x34, these and the two below start the timers at Mob +0x1e38
    unsigned short m_time36;
    unsigned short m_time38;
    unsigned char m_pad3a[0x12];
    short m_lastHitTable4c;    // +0x4c, other entries when the hit is the last one, -1 for none
    unsigned short m_time4e;
    short m_invincible50;      // +0x50, frames, negative for the default
    unsigned char m_pad52;
    unsigned char m_flags53;
    unsigned int m_status54;   // +0x54, bad statuses that the hit causes
    unsigned char m_pad58[0x04];
    float m_statusTime5c;      // +0x5c
    float m_value60;
    float GetValue60() const { return m_value60; }
    unsigned int m_flags64;    // +0x64; bit 27 is passed to Mob::vf74
    signed char m_shake68;     // +0x68, kind of the camera shake
    unsigned char m_pad69;
    unsigned short m_shakeFrames6a;
    short m_value6c;
    short m_value6e;
    short m_breakTable70;      // +0x70, other entries in a stamina break, -1 for none
    unsigned short m_time72;
    unsigned short m_stop74;
    unsigned short m_stop76;
    float m_stop78;
    float m_stop7c;
};
struct MobHitTable {
    unsigned char m_pad00[0x04];
    MobHitEntry m_entries[1];  // +0x04, indexed by the vf74 result
    int GetFlag() const { return (m_entries[0].m_flags64 >> 27) & 1; }
};
struct MobHitShot {
    unsigned char m_pad00[0x32];
    short m_level32;              // +0x32
};
struct MobHitRecord {
    const float* GetTarget() const { return reinterpret_cast<const float*>(m_pos10 + 0x10); }
    unsigned char m_pad00[0x10];
    unsigned char m_pos10[0x20];  // +0x10, passed to Mob::vf74
    int m_part30;                 // +0x30, the part of the body it hits (GUESS: name)
    int m_id34;                   // +0x34
    int m_attackerLayer38;        // +0x38
    unsigned char m_pad3c[0x04];
    class Mob* m_mob40;           // +0x40
    class Mob* m_other48;         // +0x48
    unsigned char m_pad50[0x10];
    struct MobHitShot* m_shot60;  // +0x60, the shot that hit, or null
    const void* m_file68;         // +0x68, the file with its tables
    MobHitTable* m_table70;       // +0x70
    void* m_data78;               // +0x78
    int m_skillSlot80;            // +0x80
    float m_attack84;             // +0x84 (GUESS: name)
    unsigned short m_damage88;    // +0x88
    unsigned short m_guardDamage8a;  // +0x8a
    unsigned short m_ki8c;        // +0x8c
    unsigned char m_pad8e[0x02];
    unsigned int m_flags90;       // +0x90
    unsigned char m_pad94[0x14];
    int m_valuea8;                // +0xa8
    int m_valueac;                // +0xac
    int m_kindb0;                 // +0xb0 (GUESS: name)
    unsigned char m_padb4[0x04];
    int m_valueb8;                // +0xb8
    short m_valuebc;              // +0xbc
    short m_shotIdbe;             // +0xbe (GUESS: name)
    unsigned short m_valuec0;     // +0xc0
    unsigned char m_padc2[0x02];
    int m_valuec4;                // +0xc4
    unsigned char m_padc8[0x08];
    int m_valued0;                // +0xd0
    unsigned char m_padd4[0x04];
    int m_kindd8;                 // +0xd8
    unsigned char m_paddc[0x04];
};
static_assert(sizeof(MobHitRecord) == 0xe0, "record stride");
// The effects of a bad status: three on the fighter and two of the camera (GUESS: names).
struct MobStatusEffects {
    struct Entry {
        short m_effect00;  // negative for none
        short m_bone02;
        signed char m_place04;
        unsigned char m_pad05[0x03];
    };
    unsigned short m_status00;
    unsigned char m_pad02[0x0e];
    Entry m_entries10[3];
    unsigned char m_pad28[0x44];
    short m_cameraEffect6c;  // for the player that landed the hit
    short m_cameraEffect6e;  // for the player that took it
};
struct MobNetHead {
    unsigned char m_type00;
    unsigned char m_subType01;
    signed char m_session02;
    unsigned char m_index03;
    int m_sequence04;
};
struct MobNetHit {
    MobNetHit() {
        std::memset(this, 0, 0x3c);
        m_head.m_type00 = 0x22;
        m_head.m_subType01 = 0x23;
        m_head.m_session02 = -1;
        m_attacker18 = -1;
        m_kind19 = 1;
        m_target22 = -1;
        m_slot3a = -1;
        m_slot3b = -1;
    }
    void Read(const void* data);  // sub_14021db10
    void Apply(const MobNetHit* base, const MobNetStateDelta* delta);  // sub_14021d540 (GUESS: name)
    MobNetHead m_head;
    int m_value08;
    int m_value0c;
    int m_value10;
    int m_value14;
    signed char m_attacker18;
    unsigned char m_kind19;
    short m_value1a;
    short m_value1c;
    short m_value1e;
    short m_value20;
    short m_target22;
    int m_value24;
    int m_value28;
    int m_value2c;
    int m_value30;
    int m_value34;
    short m_value38;
    signed char m_slot3a;
    signed char m_slot3b;
};
// The same packet, read as the state of a fighter (GUESS: names).
struct MobNetState {
    unsigned char m_type00;
    unsigned char m_subType01;
    signed char m_index02;
    signed char m_session03;
    int m_sequence04;
    unsigned short m_pos08[3];   // half floats
    unsigned short m_velocity0e[3];
    short m_pitch14;             // pitch and yaw to reach, 0x10000 to a turn
    short m_yaw16;
    signed char m_target18;      // the fighter aimed at plus ten times its part, -1 for none
    unsigned char m_state19;
    unsigned short m_actions1a;  // how many actions it has started
    short m_bacId1c;
    unsigned short m_frame1e;
    unsigned short m_previousFrame20;  // frame the action before ended on
    short m_command22;
    float m_health24;
    unsigned char m_pad28;
    unsigned char m_value29;
    unsigned short m_ki2a;       // half floats
    unsigned short m_value2c;
    unsigned short m_stamina2e;
    unsigned char m_combo30;
    unsigned char m_team31;
    unsigned short m_rate32;
    unsigned int m_flags34;
    unsigned short m_replays38;
    signed char m_slot3a;
    unsigned char m_status3b;
};
static_assert(sizeof(MobNetState) == 0x3c, "size of the packet");
// What a player picked for a fighter, 0x1f0 bytes per slot (GUESS: names).
struct MobPlayerSetup {
    int m_chara00;
    int m_costume04;
    unsigned char m_pad08[0x14];
    unsigned int m_flags1c;
    int m_kind20;
    unsigned char m_pad24[0x10];
    short m_skills34[9];   // +0x34, by skill slot
    short m_skills46[9];   // +0x46, the ones of file set 4
    int m_values58[9];     // +0x58, by skill slot
    int m_values7c[9];     // +0x7c, the same for the borrowed animations
    unsigned char m_pada0[0x150];
};
static_assert(sizeof(MobPlayerSetup) == 0x1f0, "one player slot");
// What a hit does to the fighter (GUESS: names).
struct MobHitReaction {
    int m_state00;           // state it goes into, 0 for none
    unsigned int m_flags04;
    float m_stop08;          // hit stop, frames
    float m_stop0c;
    float m_stop10;
    short m_shake14;         // kind of the camera shake
    unsigned short m_shakeFrames16;
    MobHitRecord* m_record18;

    float GetShakeTime() const {
        float frames = static_cast<float>(m_shakeFrames16) - m_stop08;
        return (frames > 1.0f ? frames : 1.0f) * (1.0f / 60.0f) - 0.001f;
    }
};
// The hits vf71 picked, by the fighter that landed them (GUESS: names).
struct MobGrabResult {
    struct Hit {
        void* m_data00;
        MobHitRecord* m_record08;
        MobHitEntry* m_entry10;
        unsigned char m_pad18[0x08];
    };
    class Mob* m_mob00;
    class Mob* m_others08[14];
    unsigned char m_pad78[0x08];
    Hit m_hits80[14];
    unsigned char m_pad240[0x08];
    int m_category248;
};
struct MobHitList {
    unsigned char m_pad00000[0x18068];
    int m_count18068;               // +0x18068
    unsigned char m_pad1806c[0x14];
    MobHitRecord m_records[1];      // +0x18080

    // Some entry of the second list has both sides set (GUESS: names).
    __forceinline int HasPair() const {
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(this);
        int count = *reinterpret_cast<const int*>(bytes + 0x18070);
        int has = 0;
        for (__int64 i = 0; i < count; ++i) {
            const int* sides = reinterpret_cast<const int*>(bytes + 0x34080 + i * 0xe0 + 0x94);
            if (sides[0] != 0 && sides[1] != 0) {
                has = 1;
            }
        }
        return has;
    }
};
struct MobHitLink {
    void* m_data;
    MobHitRecord* m_record;
    MobHitEntry* m_entry;
    MobHitEntry* m_entries;
    void* m_pad;
};
struct MobHitResult {
    class Mob* m_mob00;           // +0x000
    class Mob* m_others08[15];    // +0x008, indexed by the other mob's index
    MobHitLink m_links80[14];     // +0x080
    int m_value2b0;               // +0x2b0
};

// Entry of the skill set at Mob +0x268 (0x10 bytes per slot).
struct MobSkillInfo {
    unsigned char m_pad00[0x0a];
    short m_id0a;  // +0x0a
    int m_value0c;  // +0x0c
};
struct MobSkillSlot {
    const MobSkillInfo* m_info00;  // +0x00
    unsigned char m_pad08[0x08];
};
// Skill in use that replaces the last command, at Mob +0x65a0 (GUESS).
struct MobSkillOverride {
    unsigned char m_pad00[0x70];
    int m_slot70;  // +0x70
};

// Where the fighter was and what it did at the end of the last frame.
// Where a fighter goes in the battle; the constructor copies it to Mob +0x40 (GUESS: names).
struct MobPlace {
    int m_mode00;
    int m_index04;
    int m_setupFlags08;
    int m_value0c;
};
// Looks for the nearest of the fighters it is given (GUESS: names).
struct MobNearestSearch {
    void Find();        // 0x1400c73e0
    void FindAiming();  // 0x1400c7460
    class Mob* m_self00;
    class Mob* m_mobs08[14];
    class Mob* m_nearest78;
};
struct MobSnapshot {
    MobSnapshot()
        : m_pos00(Eva::EmMathConst::vW), m_previous10(Eva::EmMathConst::vW), m_body20(Eva::EmMathConst::vW), m_center30(Eva::EmMathConst::vW),
          m_target40(Eva::EmMathConst::vZero), m_targetCenter50(Eva::EmMathConst::vZero), m_dir60(g_mob_forwardv),
          m_rotation70(Eva::EmMathConst::mIdentity), m_flagsb0(0), m_bacIdb4(0), m_stateb8(0), m_targetIndexbc(-1), m_framec0(0.0f), m_idlec4(0) {}
    Eva::EmVector m_pos00;
    Eva::EmVector m_previous10;
    Eva::EmVector m_body20;    // position of the physics body
    Eva::EmVector m_center30;
    Eva::EmVector m_target40;
    Eva::EmVector m_targetCenter50;
    Eva::EmVector m_dir60;
    Eva::EmMatrix m_rotation70;
    unsigned int m_flagsb0;    // Mob +0x54
    int m_bacIdb4;
    int m_stateb8;
    int m_targetIndexbc;       // -1 without a target
    float m_framec0;           // frame of the action
    int m_idlec4;              // standing or walking (GUESS: name)
    unsigned char m_padc8[0x08];
};
// Something with a position that the fighter aims at (GUESS).
struct MobPointSource {
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10();
    virtual const Eva::EmVector* vf11();
};
struct MobLockOnTarget {
    unsigned char m_pad00[0xd0];
    Eva::EmVector m_posd0;
};
// What a fighter is told about a hit it landed.
struct MobHitReport {
    class Mob* m_attacker00;
    class Mob* m_target08;
    int m_state10;           // state the attacker goes into, 0 for none
    unsigned int m_flags14;
    int m_damage18;          // -1 for none (GUESS: name)
    float m_stop1c;          // hit stop of the attacker, frames
    float m_stop20;
    float m_stop24;
    float m_ki28;
    short m_shake2c;         // kind of the camera shake
    unsigned short m_shakeFrames2e;
    int m_value30;           // from the record, +0xa8, +0xac and +0xb8
    int m_value34;
    int m_value38;
    int m_value3c;

    __forceinline void SetFlag(unsigned int flag, bool on) {
        if (on) {
            m_flags14 |= flag;
        } else {
            m_flags14 &= ~flag;
        }
    }
    float GetShakeTime() const {
        float frames = static_cast<float>(m_shakeFrames2e) - m_stop1c;
        return (frames > 1.0f ? frames : 1.0f) * (1.0f / 60.0f) - 0.001f;
    }
};
// Where the replaced command comes from (GUESS: names).
struct MobOverrideSource {
    int m_flags00;  // bit 31 marks a command of a skill, bits 8-11 hold its slot + 1
    const void* m_file08;
    const void* m_entry10;
    unsigned char m_pad18[0x08];
    unsigned char m_data20[0x4c];
    int m_kind6c;
};
// Eva::AnimationSequencer, of which only the destructor is needed here.
struct MobSequencer {
    virtual ~MobSequencer();
};

// Part sets of a character (BCS file).
struct MobBcsHeader {
    const void* GetPartSet(int index) const {
        if (index < m_count0c && m_offsets18 != 0 && static_cast<unsigned int>(index) < m_count0c) {
            unsigned int offset = reinterpret_cast<const unsigned int*>(reinterpret_cast<const unsigned char*>(this) + m_offsets18)[static_cast<unsigned int>(index)];
            if (offset != 0) {
                return reinterpret_cast<const unsigned char*>(this) + offset;
            }
        }
        return nullptr;
    }
    unsigned char m_pad00[0x0c];
    unsigned short m_count0c;  // +0x0c
    unsigned char m_pad0e[0x0a];
    unsigned int m_offsets18;  // +0x18
    unsigned char m_pad1c[0x10];
    unsigned char m_value2c;
    unsigned char m_value2d;
    unsigned char m_pad2e[0x12];
    float m_value40;  // +0x40
    float m_value44;  // +0x44, a height
};
struct MobBcsFile {
    void* GetMotion(int index);  // sub_140298090
    void* m_unk00;
    MobBcsHeader* m_header08;
    unsigned char m_pad10[0xc0];
    int m_modeld0;  // +0xd0
};
struct MobCharacterFiles {
    void* Func113D20();  // sub_140113d20
    void* Func113DB0();  // sub_140113db0
    void* Func113D70();  // sub_140113d70
    void* Func113D30();  // 0x140113d30
    void* Func113D40(int index);  // 0x140113d40
    const MobCommandTable* Func113D80(int index);  // 0x140113d80
    void* Func113D90(int index);  // 0x140113d90
    const Eva::EAN_HEADER* Func113D60(int index);  // 0x140113d60
    void Func114CA0(int index);  // 0x140114ca0
    void Func114C90(int index);  // 0x140114c90
    void Func114CC0(int index);  // 0x140114cc0
    void Func114CD0(int index);  // 0x140114cd0
    void Func114CB0(int index);  // 0x140114cb0
    MobBcsFile* m_bcs00;
};

int IsIdleAction(int bacId, const class Mob* mob);  // 0x1400e2c80
float SnapAngle(float angle);                 // 0x1400c6980, to a multiple of 2 pi / 65536
void SetRotationFromAngles(Eva::EmMatrix* out, float pitch, float yaw, float roll);  // 0x1400d9ba0

class Mob : public MobBase {
public:
    void PlayAction(int bacId);     // 0x1400c3be0; -1 keeps the action
    void ChangeState(int state);    // 0x1400c4570
    int GetSkillType() const;      // 0x1400c87a0; kind of the action's skill, or -1
    int IsNtg() const;              // 0x1400c92a0
    unsigned __int64 Func0C8B00();  // 0x1400c8b00
    int GetFpfValue();              // 0x1400cff30 (GUESS: name)
    void Teleport(const Eva::EmVector* pos);  // 0x1400e73b0 (GUESS: name)
    void SetKind22ec(int value);    // 0x1400d9270
    int TurnToRoot(int keepPitch);  // 0x1400c30d0 (GUESS: name)
    void SetupState(int state, int arg);  // 0x1400e5870 (GUESS: name)
    // Contact counts the player slots have on this fighter (GUESS: names).
    __forceinline void RemoveContact(int index, int count) {
        if (index >= 8) {
            return;
        }
        if (index < 0) {
            index = m_index44;
        }
        m_contacts1b30[index] -= count;
        if (m_contacts1b30[index] < 0) {
            m_contacts1b30[index] = 0;
        }
        for (int i = 0; i < 8; ++i) {
            if (m_contacts1b30[i] > 0) {
                return;
            }
        }
        m_vec1b20 = Eva::EmMathConst::vZero;
        m_value1b50 = 0;
        m_vec1b60 = Eva::EmMathConst::vZero;
    }
    int GetContact(int index) const {
        if (index >= 8) {
            return 0;
        }
        if (index < 0) {
            index = m_index44;
        }
        return m_contacts1b30[index];
    }
    int DelayState(int state);      // 0x1400e2980 (GUESS: name)
    void AddKi(float amount, int notify);  // 0x1400c0c90 (GUESS: name)
    void Heal(float amount);        // 0x1400c0e00 (GUESS: name)
    void DrainHealth(float amount, float recoverRate, int clearRecoverable);  // 0x1400c7500 (GUESS: name)
    void SetVelocity(const Eva::EmVector* velocity, float decay);  // 0x1400cea50 (GUESS: name)
    void SetActionRate(float rate);  // 0x1400d70a0 (GUESS: name)
    int IsInvincible();             // 0x1400e2d50 (GUESS: name)
    int IgnoresHit(const MobHitSource* source);  // 0x1400e2e10 (GUESS: name)
    int IsAirborne(const MobActionRef* action);  // 0x1400cf600 (GUESS: name)
    void PlayEffect(int arg, int effectId, int attach);  // 0x1400d30d0 (GUESS: name)
    void SetEffect29(int stop, int immediate);  // 0x1400c2f30 (GUESS: name)
    float GetBoostedFactor();       // 0x1400c9430 (GUESS: name)
    void Func0D6F70();              // 0x1400d6f70
    void Func0D7030();              // 0x1400d7030
    void RotateToWorld(Eva::EmVector* v) const;  // 0x1400d18c0 (GUESS: name)
    void RemoveYaw(Eva::EmVector* v) const;      // 0x1400df180 (GUESS: name)
    Eva::EmVector GetUp() const;    // 0x1400c8950
    void ResetMovement();           // 0x1400e56a0 (GUESS: name)
    void ResetDamageState();        // 0x1400e5510 (GUESS: name)
    void ReplaceAction(int bacId);  // 0x1400c4340 (GUESS: name)
    void ClearSkillOverride();      // 0x1400d55d0 (GUESS: name)
    void ApplyPull(float seconds);  // 0x1400eafd0 (GUESS: name)
    void Func121160();              // sub_140121160
    int GetControlKind();   // 0x1400c9340; 0 and 1 local, 2 and 3 remote
    int IsLocal();          // 0x1400d0210
    int IsLocalPlayer();    // 0x1400d0230
    int IsRemote();         // 0x1400d02d0
    Eva::EmVector GetPos();        // 0x1400c96a0
    Eva::EmVector GetCenterPos();  // 0x1400c8550
    int GetQuestCastValue();       // 0x1400c95f0 (GUESS: name)
    int IsTouchingGround();        // 0x1400e0900 (GUESS: name)
    int CheckGroundContact(int ignoreGroup);  // 0x1400c3b30
    float GetGroundHeight();       // 0x1400c8b40
    int IsAboveGround(float height);  // 0x1400d0030
    int IsLowInAir(float height);  // 0x1400d00c0
    int IsStaminaEmpty();          // 0x1400d0020
    int IsVfxState4Or5();          // 0x1400d0370
    int IsVfxState6();             // 0x1400d03b0
    void SetGrounded();            // 0x1400d0ed0
    void SetAirborne();            // 0x1400da800
    void SetAirborneOrGrounded(int airborne);  // 0x1400da850
    void StartStaminaBreak(float seconds, int noAttacker);  // 0x1400d8f50
    void Func0C3B90(int value);    // 0x1400c3b90
    void Func0DA8C0(int value);    // 0x1400da8c0
    int Func120520();  // observed predicate, 0x140120520
    int Func0BC3B0();  // sub_1400bc3b0
    int Func0C7F60(int slot);  // sub_1400c7f60
    int Func0CFFE0();  // 0x1400cffe0, the fighter is in a stamina break
    int Func0DA420(int flag);  // sub_1400da420
    void SetControl(int enable);  // sub_1400d9990 (GUESS: name)
    // Takes `damage` off the health and reports it (0x1400c6ae0). `recoverRate`
    // is the share of it that can be recovered. Always returns 1.
    int Damage(float damage, float recoverRate, int clearRecoverable, int keepAlive, int noCombo, int byHit);
    void AddDamageTaken(int index, float damage);  // 0x1400c0c50 (GUESS: name)
    void OnKnockedOut();                           // 0x1400e6de0 (GUESS: name)
    void Func0E6FC0(Mob* victim);                  // sub_1400e6fc0
    int Func0BAE60();                              // sub_1400bae60
    int Func0BA9E0();                              // sub_1400ba9e0
    int GetMode40() const { return m_mode40; }
    int GetIndex() const { return m_index44; }  // player slot (+0x44)
    std::vector<int>& GetVolumeIds() { return reinterpret_cast<std::vector<int>&>(m_sub1d28); }
    MobSubB10& GetCombiHudComponent() { return m_sub_b10; }
    MobStatsB0& GetStats() { return m_stats0b0; }
    MobStatusHook* GetStatusHook() { return m_bad_status.m_hook1f0; }
    void SetValue1d1c(float value) { m_sub1d04.m_value18 = value; }
    int GetEventId() { return m_sub1fd0.m_event_id330; }
    void SetEventId(int id) { m_sub1fd0.m_event_id330 = id; }
    unsigned int& GetFlags74() { return m_flags74; }
    void Func0BC300(float value);  // sub_1400bc300
    void Func0BCA80(float value);  // sub_1400bca80
    void Func0BC420();             // sub_1400bc420
    void Func0BC400();             // sub_1400bc400
    void AwokenCA320(int a, int b, int c, int d, int e, int f, float g);  // nt_awoken_skills_1400CA320
    void Func9A20(int a, int b);   // sub_1400c9a20
    int FuncCFB30();               // sub_1400cfb30
    int GetGroup();                // sub_1400c8bb0
    int FuncDA660(int slot, int set);  // 0x1400da660
    int GetSlot27cc() { return m_slot27cc; }
    void SetFlag78(unsigned int bit, int on) {
        if (on) {
            m_flags78 |= bit;
        } else {
            m_flags78 &= ~bit;
        }
    }
    void SetFlag70(unsigned int bit) { m_flags70 |= bit; }
    unsigned int& GetFlags58() { return m_flags58; }
    float GetVal6728() const {
        return *reinterpret_cast<const float*>(reinterpret_cast<const unsigned char*>(this) + 0x6728);
    }
    float GetVal672c() const {
        return *reinterpret_cast<const float*>(reinterpret_cast<const unsigned char*>(this) + 0x672c);
    }
    void ClearFlags68Low() { m_flags68_lo = 0; }
    MobSub1CF0& GetSub1cf0() { return m_sub1cf0; }
    MobSub11D0& GetSub11d0() { return m_sub11d0; }
    int GetLevel() { return m_sub11d0.m_bacId0b8; }
    MobObj9D8* GetObj9d8() { return m_obj9d8; }
    void SetSlot27cc(int slot) { m_slot27cc = slot; }
    MobBody* GetBody() { return m_body4d8; }
    PhysVarChar* GetOwned() { return m_owned4e0; }
    MobState4E8* GetState4e8() { return m_state4e8; }
    MobVfxOwner* GetVfxOwner() { return &m_vfx9e0; }
    Eva::EmVector GetPos1a70() const {
        return m_pos1a70;
    }
    const Eva::EmVector& GetDir1cd0() const {
        return *reinterpret_cast<const Eva::EmVector*>(&m_dir1cd0);
    }
    Eva::EmVector GetDir() const;  // 0x1400c8890
    unsigned char GetKind2759() { return m_kind2759; }
    unsigned short GetHalf275e() { return m_half275e; }
    void SetControlKind(int value);  // 0x1400d9930
    void SetPos(const Eva::EmVector* pos, int force);  // 0x1400d9290
    void SetDir(const Eva::EmVector* dir, int apply);  // 0x1400d8e90
    void SetYaw(float yaw, int apply);                 // 0x1400d8ef0
    void SetPitch(float pitch, int apply);             // 0x1400e7950
    // Skill slot of the attack in use, or -1 (inlined into OnKnockedOut; GUESS: name).
    int GetUsedSkillSlot() const;
    const struct MobSkillInfo* GetSkillInfo(int slot) const {
        return reinterpret_cast<const MobSkillSlot*>(m_stats0b0.m_unknown178 + 0x40)[slot].m_info00;
    }
    void ClearLink1() { m_link1e20[1] = nullptr; }
    virtual ~Mob();
    // Mob vtable 0x140f6c078 has 85 slots; unrecovered slots are placeholders.
    virtual void vf01();
    virtual void vf02();
    virtual void vf03(Mob* mob);  // 0x1400d5b10
    virtual void vf04();
    virtual void vf05();
    virtual int vf06(class NetPacketBase* packet);
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual int vf11(MobMessage* message);  // 0x1400d0100
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();  // 0x1400c7ac0
    virtual void vf16(int start, int keep);
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();  // 0x1400d5810
    virtual void vf20();  // 0x1400d6170
    virtual void vf21();  // 0x1400d5f40
    virtual void vf22();  // 0x1400d65a0
    virtual void vf23();  // 0x1400d63b0
    virtual void vf24();  // 0x1400d6980
    virtual void vf25();  // 0x1400d5ef0
    virtual void vf26();
    virtual void vf27();  // 0x1400d5650
    virtual float vf28();  // 0x1400c7fe0
    virtual float vf29();  // 0x1400c8130
    virtual float vf30(int part);  // factor of the damage
    virtual float vf31(int part);  // factor of the stamina it costs
    virtual int vf32(int arg);
    virtual void vf33();
    virtual void vf34();  // 0x1400c6a30
    virtual void vf35();  // 0x1400c75d0
    virtual void vf36(float seconds);  // 0x1400dd330
    virtual void vf37(float seconds);
    virtual void vf38(float seconds);  // 0x1400c3410
    virtual void vf39(float seconds);  // 0x1400d4730
    virtual void vf40();
    virtual void vf41();
    virtual void vf42();
    virtual int vf43(int check_view);  // 0x1400cfbd0
    virtual void vf44();
    virtual void vf45(void* arg);  // 0x1400c7600
    virtual void vf46(void* arg);  // 0x1400c7900
    virtual void vf47(void* arg);  // 0x1400c7740
    virtual void vf48(void* arg);  // 0x1400c76f0
    virtual void vf49(void* arg);  // 0x1400c7a70
    virtual void vf50(Eva::EmDrawContext* context);  // 0x1400c7790
    virtual void vf51(void* arg);  // 0x1400c7980
    virtual void vf52(void* arg);  // 0x1400c7a20
    virtual void vf53(void* arg);  // 0x1400c79d0
    virtual int vf54();  // 0x1400c8420
    virtual void vf55();
    virtual void vf56();
    virtual int vf57(struct BcmFile* file, struct BcmEntry* entry, int slot, int arg4, int arg5);
    virtual int vf58(unsigned int bacEntryId, struct BcmEntry* entry);
    virtual void vf59();
    virtual void vf60();
    virtual void vf61();  // 0x1400c7000
    virtual int vf62();
    virtual void vf63();  // 0x1400cb0c0
    virtual void vf64(int keepControl);
    virtual int vf65();  // used by vf39
    virtual void vf66(Eva::EmVector* out, int bone);
    virtual void vf67();
    virtual void vf68(class Hit* hit);
    virtual void vf69(void* data);
    virtual MobHitReaction vf70(MobHitList* list, struct MobHitReport* report);  // 0x1400cb680
    virtual void vf71(MobHitList* list, MobGrabResult* result);  // 0x1400d12d0
    virtual void vf72(MobHitList* list);
    virtual void vf73(MobHitList* list, MobHitResult* result);  // 0x1400d0f70
    virtual int vf74(const void* pos, int frame, int arg3, int arg4);  // 0x1400c8bf0
    virtual void vf75(const struct MobHitReport* report);
    virtual void vf76(const MobHitReaction* hit);  // 0x1400ce4c0
    virtual int vf77(int index);
    virtual void vf78(int index, int value);
    virtual int vf79(float damage, Mob* attacker, int arg3, int arg4, int arg5);  // 0x1400c9910
    virtual class IMobState* vf80(unsigned int state);
    virtual int vf81();  // 0x1400e08a0
    virtual int vf82(int part, const void* pos);
    virtual void vf83(int blocked, int broken, int stays, int where, unsigned char* out5,
                      short* out6, short* out7);  // 0x1400e10d0
    virtual void vf84(int blocked, int broken, int stays, unsigned __int64 command, const MobHitEntry* entry, int where,
                      int code, int* out8, int* out9);  // 0x1400e1100

private:
    friend int IsIdleAction(int bacId, const Mob* mob);
    friend class CameraDefault;
    friend struct MobShareMotion;
    friend struct ::MobPortraitAccess;
    friend struct ::MobLockerSearch;
    friend class CameraLocal;
    friend class CameraMotion;
    friend class CameraScouter;
    int IsNtgInline() const;

    class Command* GetCommand() const { return reinterpret_cast<class Command*>(m_state4e8); }
    // Puts on another part set of the character's file.
    void WearPartSet(int index) {
        const MobBcsHeader* bcs = m_files4d0->m_bcs00->m_header08;
        if (bcs != nullptr && bcs->GetPartSet(index) != nullptr) {
            m_body4d8->SetPartSet(index);
            m_body4d8->vf01(0.0f, 0);
            if (index != m_stats0b0.m_partSet08) {
                m_sub1fd0.m_partSet328 = index;
                m_sub1fd0.m_restore32c = 0;
            }
        }
    }
    void StartPull(int inAir, Eva::EmVector target, float speed, float decay, float time) {
        ResetPitchTarget();
        m_pullSpeed1ef0 = speed;
        m_pullDecay1ef4 = decay;
        m_pullTime1ef8 = time;
        m_pullInAir1ed4 = inAir;
        reinterpret_cast<Eva::EmVector&>(m_pullTarget1ee0) = target;
        reinterpret_cast<Eva::EmVector&>(m_vec1f00) = Eva::EmMathConst::vZero;
    }
    void ResetPitchTarget();
    void ApplyDir(const Eva::EmVector* dir, int apply);  // 0x1400e7150
    void ApplyYaw(float yaw, int apply);                 // 0x1400e72e0
    int IsRemoteKind() {
        switch (GetControlKind()) {
        case 2:
        case 3:
            return 1;
        }
        return 0;
    }
    // Another machine sends everything this fighter does.
    int IsReplayed() { return IsRemoteKind() && m_value273c == 1; }
    unsigned char IsPhysicsOff() const { return static_cast<unsigned char>(m_flags78 & 1); }
    float GroundHeight() const { return m_owned4e0 != nullptr ? m_owned4e0->m_groundHeightb0 : 0.0f; }
    __forceinline Eva::EmVector GetPosInline() {
        if (m_owned4e0 != nullptr && !IsPhysicsOff()) {
            Eva::EmVector pos = m_owned4e0->GetPos();
            pos.y -= m_bodyOffset1b10.y;
            return pos;
        }
        return m_pos1a70;
    }
    void LeaveGround() {
        if ((m_flags70 & 1) != 0 || (m_flags78 & 0x1000) != 0) {
            return;
        }
        if (IsReplayed() || (m_flags54 & 0x30) == 0) {
            m_flags54 |= 0x10;
        }
    }
    Eva::EmVector& Forward() { return *reinterpret_cast<Eva::EmVector*>(&m_dir1cd0); }
    void RevertForm(int hideAura, int keepStatus);  // 0x1400c9a20 (GUESS: name)
    int GetFormColor(int form, int* extra);  // 0x1400e1840 (GUESS: name)
    // Small accessors (names are GUESSes from their callers and fields).
    void* Func0C7FC0();  // 0x1400c7fc0
    float GetValue6694() const;  // 0x1400c7fd0
    float GetSwayCost() const;  // 0x1400c8280
    const MobBcsHeader* GetBcs() const;  // 0x1400c8290
    unsigned int Func0C8360() const;  // 0x1400c8360
    float GetBcsHeight() const;  // 0x1400c8370
    float GetCeilingHeight() const;  // 0x1400c8530
    MobSkillOverride* GetOverride();  // 0x1400c8650
    int GetOverrideSlot() const;  // 0x1400c8670
    int GetOverrideValue1e4() const;  // 0x1400c8680
    int GetOverrideValue1ec() const;  // 0x1400c8690
    unsigned __int64 GetOverrideValue1f0() const;  // 0x1400c86a0
    int GetOverrideValue1e8() const;  // 0x1400c86b0
    int GetOverrideValue168() const;  // 0x1400c86c0
    int GetValue662c() const;  // 0x1400c86d0
    int GetValue6628() const;  // 0x1400c86e0
    const char* GetSkillCode() const;  // 0x1400c86f0
    int GetRunningSkillKind() const;  // 0x1400c8740
    int GetKnockOutLevel() const;  // 0x1400c8a10
    MobRelation* GetActionMapper();  // 0x1400c8a70
    const MobRelation* GetRelation() const;  // 0x1400c8a90
    MobSub63F0* GetSub63f0();  // 0x1400c8ab0
    int GetKnockOutCount() const;  // 0x1400c8ac0
    int GetKnockOutBy(int index) const;  // 0x1400c8ad0
    float GetValue6570() const;  // 0x1400c8af0
    void* GetPhysWorld();  // 0x1400c8b60
    int GetFormValue320() const;  // 0x1400c8b90
    int GetFormColorSet() const;  // 0x1400c8ba0
    int GetFormKind() const;  // 0x1400c8bb0
    void* GetPad() const;  // 0x1400c8bc0
    float GetHp() const;  // 0x1400c8be0
    int GetLastKnockOut() const;  // 0x1400c90b0
    int GetKnockOutSkill() const;  // 0x1400c90c0
    int GetValue1f34() const;  // 0x1400c9280
    Eva::EmVector GetFrameMove() const;  // 0x1400c9290
    Mob* GetTargetPlayer();  // 0x1400c93d0
    unsigned int GetPortraitA(int index) const;  // 0x1400c9400
    unsigned int GetPortraitC(int index) const;  // 0x1400c9410
    unsigned int GetPortraitB(int index) const;  // 0x1400c9420
    float GetStaminaRate();  // 0x1400c9570
    short GetReflectLevel() const;  // 0x1400c95c0
    short GetCounter18Level() const;  // 0x1400c95d0
    short GetCounter16Level() const;  // 0x1400c95e0
    float GetStageReturnTime() const;  // 0x1400c9680
    float GetStageReturnTotal() const;  // 0x1400c9690
    MobSubC0050* GetLinkA(int index);  // 0x1400c9730
    MobSubC0050* GetLinkB(int index);  // 0x1400c9750
    int GetValue66d0() const;  // 0x1400c98d0
    float GetFloorHeight() const;  // 0x1400c98e0
    int GetValue6510() const;  // 0x1400c9a10
    int GetSlotCount() const;  // 0x1400cf740
    int IsFlag78Bit18() const;  // 0x1400cf790
    int GetValue1a50() const;  // 0x1400cf9e0
    int HasSkillTelemetry() const;  // 0x1400cf9f0
    int IsSkillSealed(int slot);  // 0x1400cfa10
    int GetValue6560() const;  // 0x1400cffb0
    int IsOutOfKi() const;  // 0x1400cffc0
    int GetStat304() const;  // 0x1400cffd0
    int GetKnockOutFlag() const;  // 0x1400d01c0
    int IsPortraitDrawn() const;  // 0x1400d02b0
    int GetValue2310() const;  // 0x1400d02c0
    int ReflectsSuper() const;  // 0x1400d02f0
    int ReflectsUltimate() const;  // 0x1400d0300
    int GetValue2304() const;  // 0x1400d0310
    int Counter18Super() const;  // 0x1400d0320
    int Counter18Ultimate() const;  // 0x1400d0330
    int Counter16Super() const;  // 0x1400d0340
    int Counter16Ultimate() const;  // 0x1400d0350
    int IsStageReturning() const;  // 0x1400d0360
    int IsTargetable() const;  // 0x1400d03e0
    int GetValue2354() const;  // 0x1400d0410
    int GetValue6558() const;  // 0x1400d0420
    int IsOverFloor() const;  // 0x1400d0e60
    void Func0D18A0();  // 0x1400d18a0
    void Func0D18B0();  // 0x1400d18b0
    void SetHitstopFlash(float frames);  // 0x1400d5390
    int EndSsp(int bacId);  // 0x1400d53c0
    int StartSspSkill(int bacId);  // 0x1400d53f0
    int FailSsp(int bacId);  // 0x1400d5400
    void Func0D5570();  // 0x1400d5570
    void Func0D5580();  // 0x1400d5580
    void ClearValue6694();  // 0x1400d5590
    void ClearForcedState();  // 0x1400d55a0
    void ResetWarp();  // 0x1400d55c0
    void RestoreRadius();  // 0x1400d5630
    void Func0D57F0();  // 0x1400d57f0
    void StopMovement();  // 0x1400d6380
    void ClearStageReturn();  // 0x1400d6f10
    void Func0D6F20();  // 0x1400d6f20
    void ResetSpeedScales();  // 0x1400d6f40
    void Func0D6F60();  // 0x1400d6f60
    void SetValue6638(float value);  // 0x1400d7100
    void SetSwayCost(float value);  // 0x1400d7110
    void SetValue6568(int value);  // 0x1400d7120
    void SetValue63e8(int frames);  // 0x1400d86c0
    void SetFpfValue(int value);  // 0x1400d8e30
    void SetValue6564(int value);  // 0x1400d8e40
    void SetKnockOutCount(int count);  // 0x1400d8e50
    void SetVec6580(const Eva::EmVector* value);  // 0x1400d8e60
    void SetValue6570(float value);  // 0x1400d8e70
    void SetValue6560(int value);  // 0x1400d8e80
    void Func0D9280(int value);  // 0x1400d9280
    void SetHp(float value);  // 0x1400d95d0
    void SetValue1f3c(float value);  // 0x1400d95e0
    void SetValue1f34(int value);  // 0x1400d9600
    void SetValue1f40(int value);  // 0x1400d9610
    void ClearRadius();  // 0x1400d9910
    void SetCounter18(short level, int super, int ultimate);  // 0x1400d9d10
    void SetCounter16(short level, int super, int ultimate);  // 0x1400d9d30
    void SetStageReturn(int on, float time, float total);  // 0x1400d9d50
    void SetTargetSlot(const Mob* target, int slot);  // 0x1400d9d80
    void SetValue2354(int value);  // 0x1400d9db0
    void SetValue6558(int value);  // 0x1400d9dc0
    void SetValue6630(int value);  // 0x1400d9dd0
    void SetValue66d0(int value);  // 0x1400d9de0
    void Func0D9DF0();  // 0x1400d9df0
    void SetValues6628(int a, int b);  // 0x1400d9e00
    int GetSkillKind(int slot) const;  // 0x1400da160
    int GetSkillSlotType(int slot) const;  // 0x1400da190
    // Lookups and setters (names are GUESSes from their callers and fields).
    int FindSkill(int type, int id) const;  // 0x1400c82f0
    int GetSkillSlot() const;  // 0x1400c8700
    int GetRunningSkillIndex() const;  // 0x1400c87f0
    int GetFormVoice() const;  // 0x1400c8840
    int GetVec1f20(Eva::EmVector* out) const;  // 0x1400c8a20
    unsigned int GetIdMask2328() const;  // 0x1400c9520
    int GetCounterAction() const;  // 0x1400c9770
    int IsLockedOn(const Mob* mob) const;  // 0x1400cf750
    int IsNotDefeated();  // 0x1400cf7a0
    int IsState54InMode();  // 0x1400cfb30
    int IsLowHealthFlag200() const;  // 0x1400cfeb0
    int IsLowHealthFlag10() const;  // 0x1400cfef0
    int IsUntouchable();  // 0x1400d0150
    int IsStaminaBreakStarting();  // 0x1400d01d0
    int HasLink(int id) const;  // 0x1400d0270
    MobVec4 ToFrameSpeed(const MobVec4& move) const;  // 0x1400d25b0
    void PlayBodyMotion(int motion);  // 0x1400d2f60
    void ClearTargetSlots();  // 0x1400d50c0
    void Func0D5110(int index);  // 0x1400d5110
    void SetMoveSpeed(float a, float b);  // 0x1400d5350
    void ClearList2840();  // 0x1400d5530
    void ClearPair2850(int a, int b);  // 0x1400d5790
    void ClearList6678(int a, int b);  // 0x1400df080
    // The quest cast of the fighter lives on while its health is gone (GUESS: name).
    int IsReallyDefeated();
    Mob* FindLink(int id) const {
        for (const MobLink* link = m_sub1d40.m_begin; link != m_sub1d40.m_end; ++link) {
            if (link->m_id == id) {
                return link->m_mob;
            }
        }
        return nullptr;
    }
    // Lookups and setters (names are GUESSes from their callers and fields).
    int IsOrdOrCkdSkill() const;  // 0x1400cfab0
    void Revive(Mob* helper);  // 0x1400d4a20
    void ResetForStart(int inAir);  // 0x1400d5c90
    void Func0E5F30(int arg);  // sub_1400e5f30
    void Func0BC8D0();             // sub_1400bc8d0
    void Func0BADD0();             // sub_1400badd0
    // Lookups and setters (names are GUESSes from their callers and fields).
    void SetPartSet(int index, int restore);  // 0x1400c44b0
    MobSequencer* GetSequencer(int kind) const;  // 0x1400c8460
    int IsTargetElsewhere();  // 0x1400cf810
    int IsOwnerLost();  // 0x1400cf940
    int IsOnScreen();  // 0x1400cfdc0
    int CanUseUltSlot(int slot);  // 0x1400d0430
    int CanTransform(int slot);  // 0x1400d0990
    void TurnToPoint(const MobVec4* point, int apply);  // 0x1400d1930
    void StartFace(int kind, int arg2, int arg3, int frames, int fade, float arg6, float arg7, int flags);  // 0x1400d1a10
    void ReleaseSkills();  // 0x1400d51a0
    void ReleaseBorrowed();  // 0x1400d52b0
    int SetSkillOverride(const BcmEntry* skill, const MobOverrideSource* source);  // 0x1400d8550
    void LoadSkill(int slot, int id);  // 0x1400d8820
    void SetHitSkill(const Mob* attacker, int slot);  // 0x1400d8d60
    void StopFormEffect();  // 0x1400d9130
    void StopReflect(int keepShots);  // 0x1400da010
    void StartReflect(int id, int id2, float scale, short level, int super, int ultimate, int awoken, int arg8);  // 0x1400da090
    // Lookups and setters (names are GUESSes from their callers and fields).
    void ResetForDemo(int inAir);  // 0x1400d6cb0
    void StartStageMove(const float* height);  // 0x1400d7130
    void UseKi(float amount, int report);  // 0x1400df0c0
    void UpdateBodyOffset();  // 0x1400dffe0
    int StartGuardedHit(unsigned __int64 source, const MobHitEntry* entry);  // 0x1400e0980
    void ApplyHitStatus();  // 0x1400e6b10
    void SetInvincibleTime(float time);  // 0x1400e6c70
    void StartClash(Mob* other);  // 0x1400e6cf0
    void UpdateDelayedState();  // 0x1400e8470
    MobHitEntry& LastHit() { return reinterpret_cast<MobHitEntry&>(m_kind1d94); }
    __forceinline void Aim(Mob* target) {
        if (target == this) {
            m_sub1fd0.m_target_mode164 = -1;
            m_sub1fd0.m_target050 = nullptr;
            m_sub1fd0.m_value058 = -1;
            m_sub1fd0.m_value170 = 0;
        } else {
            m_sub1fd0.m_value170 = 1;
            m_sub1fd0.m_value174 = 1;
            m_sub1fd0.m_target_mode164 = 0;
            m_sub1fd0.m_target050 = target;
            m_sub1fd0.m_value058 = 0;
        }
    }
    // Lookups and setters (names are GUESSes from their callers and fields).
    void PlayEntranceEffects();  // 0x1400d2fa0
    void GiveSupport(int from, int to, int kind);  // 0x1400e7500
    void UpdateLockers(float frames);  // 0x1400e8220
    void ShowSupport(int from, int to, int kind);
    void Func0D3250(Mob* mob, int kind, int form);  // sub_1400d3250
    // Lookups and setters (names are GUESSes from their callers and fields).
    int ShakeForHit(void* system, const MobHitReport* report, int kind);
    void Func0E7460(Mob* other, int arg2, int arg3, int arg4);  // sub_1400e7460
    void Func0DF3A0(const void* hit, int arg2);  // sub_1400df3a0
    int Func0E4F10(class NetPacketBase* packet);  // sub_1400e4f10
    int Func0E4B20(class NetPacketBase* packet);  // sub_1400e4b20
    void SetSequence34(int sequence);  // sub_1401fd1d0
    void HandOver(int kind);
    int GetCommandAction(const struct BcmEntry* entry);  // sub_1400c8590 (GUESS: name)
    // Lookups and setters (names are GUESSes from their callers and fields).
    int Func0DD5A0();              // 0x1400dd5a0
    void Func0EA5A0(float frames);  // sub_1400ea5a0
    void Func0EAA10(float frames);  // sub_1400eaa10
    void Func0DD360(float seconds);  // sub_1400dd360
    float Func0EB1C0(float frames);  // sub_1400eb1c0, frames that really pass
    void Func0EB3B0(float frames);  // sub_1400eb3b0
    void Func0EBAD0(float seconds);  // sub_1400ebad0
    void Func0DD890();             // sub_1400dd890
    void AddStamina(float amount, int notify);  // sub_1400c0d40 (GUESS: name)
    void UpdateGoalMarker(Eva::EmVector* pos);
    // The five timers from +0x1e38 on, in frames; the second one is the hit stop.
    float& Timer1e38(int index) { return reinterpret_cast<float*>(&m_value1e38)[index]; }
    struct MobPadButton* GetPadButton();
    __forceinline void SetContact(int index, int count) {
        m_contacts1b30[index] = count;
        for (int i = 0; i < 8; ++i) {
            if (m_contacts1b30[i] > 0) {
                return;
            }
        }
        m_vec1b20 = Eva::EmMathConst::vZero;
        m_value1b50 = 0;
        m_vec1b60 = Eva::EmMathConst::vZero;
    }
    __forceinline void ClearContacts() {
        m_vec1b20 = Eva::EmMathConst::vZero;
        for (int i = 0; i < 8; ++i) {
            SetContact(i, 0);
        }
        m_value1b50 = 0;
        m_vec1b60 = Eva::EmMathConst::vZero;
    }
    // Lookups and setters (names are GUESSes from their callers and fields).
    // Lookups and setters (names are GUESSes from their callers and fields).
    int Func0C8590(const MobActionRef* action);  // 0x1400c8590
    void Func0D9390(Mob* mob, int arg);  // sub_1400d9390
    void Func0BB400();             // sub_1400bb400
    void SetCharacterFiles(MobCharacterFiles* files);  // 0x1400c2b10
    void SendDamageStats(int value);  // 0x1400e60f0
    void SendFinish(int value);  // 0x1400e62b0
    int Func0D0A10(Mob* mob, int kind, int index, int arg4);  // sub_1400d0a10
    friend void MobNoteSkillUse(Mob* mob, int mobIdx, int statC, int statB, int slot);
    void SetUltMotions(const MobPlayerSetup* setup, MobCharacterFiles* files, int index, const MobPlayerSetup* owner, MobCharacterFiles* otherFiles);  // 0x1400c11c0
    int Func0C3AE0();  // sub_1400c3ae0
    void Func0BBCB0(const void* state);  // sub_1400bbcb0
    void Func0BBCB0Of2(const void* state);  // the same code, folded with it (GUESS)
    void Func0BA960(const void* state);  // sub_1400ba960
    void Func0D86E0(MobCharacterFiles* files, int slot, int id);  // nt_ki_blast_type_1400D86E0
    void Func0E6460(const void* state, int arg2, int options);  // 0x1400e6460
    void Func0BCC20(void* state);  // sub_1400bcc20
    void Func0BCC20Of2(void* state);  // the same code, folded with it (GUESS)
    void Func0BB260(void* state);  // sub_1400bb260
    int NextSequence();    // sub_1401fd1e0
    void Func01F580();     // an empty function
    void Func0C1BC0();  // 0x1400c1bc0
    void Func0E1C30(const MobHitRecord* record, const MobStatusEffects* effects);  // 0x1400e1c30
    int IsAnswered(const MobHitRecord* record) const;  // inlined (GUESS: name)
    static void PlayStatusCameraEffect(struct ::MobVfxSystem2* effects, int id, Mob* owner, const Mob* watched, const Eva::EmVector& pos);
    void Func0BC410();  // sub_1400bc410
    void Func0BC430();  // sub_1400bc430
    class MobAction& Action() { return reinterpret_cast<class MobAction&>(m_sub11d0); }
    // Forgets the state that came from another machine.
    void DropNetState() {
        m_flags70 &= 0xff557ffa;
        m_flags54 &= ~4u;
        m_value273c = 0;
        m_value2834 = 0;
    }
    int FindCommandSlot(const struct BcmFile* file);  // inlined (GUESS: names)
    const MobLink* FindLinkEntry(int slot) const;
    Mob* GetAimed() const {
        return static_cast<unsigned int>(m_sub1fd0.m_target_mode164) <= 1 ? m_sub1fd0.m_target050 : nullptr;
    }
    float Func0BBE80(int part);   // sub_1400bbe80
    float Func0BAAC0(int part);   // sub_1400baac0
    int Func0BBE70();             // sub_1400bbe70
    int Func0BAAF0(const MobHitEntry* entry);  // sub_1400baaf0
    void Func0E2620(MobHitRecord* record, unsigned __int64 command, MobHitEntry* entry, int code, int where, int blocked, int broken,
                    int freed, int stays);  // sub_1400e2620 (GUESS: names)
    int Func0E1590(int code, unsigned __int64 command, MobHitEntry* entry);  // sub_1400e1590, the state for a hit code
    int IsUnshaken();  // inlined (GUESS: names)
    unsigned int GetAbsorbFlags(const MobHitEntry* entry, const MobHitRecord* record);
    float GetHitStamina(const MobHitRecord* record, int where, int isShot, int code);
    void SetRequest(int on, int value, float time);  // 0x1400c2ee0
    void SetAimRequest(int on, float time);  // 0x1400c2f10
    int StartState35(int id);  // 0x1400c4ba0
    int IsBusy(unsigned int mask, const MobBusyArg* arg);  // 0x1400c6120
    void ApplyLevel(int always);  // 0x1400c6480
    int HasKi(float amount);  // 0x1400c66a0
    int FindWall(float distance, const Eva::EmVector* way, Eva::EmVector* normal);  // 0x1400c66c0
    void EmptyList6678();  // 0x1400c69d0
    void Func0C7F90(int arg1, int arg2);  // 0x1400c7f90
    void SetBorrowedUltimates(const MobPlayerSetup* setup, MobCharacterFiles* files, int index, const MobPlayerSetup* owner, MobCharacterFiles* otherFiles);  // 0x1400d8950
    int SetUltimate(int slot, const MobSkillFiles* files);  // 0x1400da1b0
    void TryClash();  // 0x1400dd130
    int HasBadStatus();  // 0x1400e2b30
    void Func0E87F0(float frames);  // sub_1400e87f0, moves by a push (GUESS)
    void Func0E8EC0(float frames);  // sub_1400e8ec0, moves by a warp (GUESS)
    Eva::EmVector GetCenterInline();  // GetCenterPos, inlined
    void ClearDash();                 // inlined (GUESS: names)
    int SweepStep(const Eva::EmVector* from, Eva::EmVector* to, int layers, float away);  // shortens a step that meets a wall
    void UpdateGrounded();
    void SetDirInline(const Eva::EmVector* dir, int apply);  // SetDir and SetPitch, inlined
    void SetPitchInline(float pitch);
    void Func0EA1B0();              // sub_1400ea1b0
    // The state when a hit meets a guard (GUESS: name).
    __forceinline int GetGuardedState(unsigned __int64 command, MobHitEntry* entry) {
        if ((m_flags54 & 0x30) != 0) {
            return StartGuardedHit(command, entry);
        }
        return 0x23;
    }
public:
    void AddCausedDamage(float damage);  // 0x1400c0c30
    int ResolveAction(const MobActionRef* action);  // 0x1400c1160
    void PlaceBody();  // 0x1400c1aa0
    void StartShake(int kind);  // 0x1400c3ac0
    int IsSessionLost();  // 0x1400cfb70
    void ApplyMovement(const BacType02Movement* movement, float seconds);  // 0x1400d2470
    void NotifySkillHit(int index, int victim, int kind, int slot, unsigned short id);  // 0x1400d25f0
    void ResetBody(int flag);  // 0x1400d6f00
    void StartPath(const MobPathParam* param);  // 0x1400d72e0
    void AddSkillLevel(int id, int kind, int amount);  // 0x1400deff0
    Mob(const MobPlace& place, int controlKind);  // 0x1400bf180
    const std::map<int, std::map<int, int>>& GetSkillLevels() const {
        return reinterpret_cast<const std::map<int, std::map<int, int>>&>(m_list6678);
    }
    friend struct MobNearestSearch;
private:
    int Func0E7A00(int arg);  // nt_ki_blast_type_1400E7A00
    int Func0E0B80();        // 0x1400e0b80
    // Transforms; `kind` -1 picks it by `partSet` or the running skill.
    void StartForm(int partSet, int showAura, int kind, int arg5, int arg6, int voiceFromSkill, float seconds);  // 0x1400ca320 (GUESS: name)
    int IsEvolvedSkill();  // 0x1400cfa40 (GUESS: name)
    int IsRunningSkill(const char** codes, unsigned int count);
    int IsRunningUltraSkill();
    // Moves by a velocity and an acceleration per frame. Low four bits of the
    // flags: 1 in the directions of the fighter, 2 of the world, 4 where the
    // stick points, 8 sub_1400e2f80.
    void Move(unsigned int flags, const Eva::EmVector* velocity, const Eva::EmVector* accel, float seconds);  // 0x1400d1a90 (GUESS: name)
    void MoveLocal(const Eva::EmVector* step);  // 0x1400c0e80 (GUESS: name)
    void Func0E2F80(unsigned int flags, const Eva::EmVector* velocity);  // sub_1400e2f80
    int CanUseSkill(int slot, int arg);  // 0x1400d04e0 (GUESS: name)
    Eva::EmVector GetRootMotion();       // 0x1400e1a80 (GUESS: name)
    void RecordKnockOut(Mob* victim);    // 0x1400e6fc0 (GUESS: name)
    void FaceMove(const Eva::EmVector* dir);
    __forceinline int HasTarget() {
        return (static_cast<unsigned int>(m_sub1fd0.m_target_mode164) <= 1 && m_sub1fd0.m_target050 != nullptr) ||
               m_sub1fd0.Func10F260() != nullptr || m_sub1fd0.Func10F310() != nullptr;
    }
    void Integrate(const Eva::EmVector* step, const Eva::EmVector* accel, float frames);
    void SetDefaultBody(int arg);  // 0x1400e52f0
    int Func0BC3F0();     // sub_1400bc3f0 (reads +0x676c)
    int Func0C8770();         // 0x1400c8770 (awoken skill +0x08, or -1)
    // Inlined into vf77 and vf79 (GUESS: name).
    int IsGuarded() {
        if (m_mode40 == 2) {
            return Func0BC3F0();
        }
        if (m_sub1fd0.m_breakTime2f8 <= 0.0f || m_sub1fd0.m_breakTotal2fc <= 0.0f) {
            return 0;
        }
        return 1;
    }
    // The same test written the other way round (vf77 uses both).
    __forceinline int HasBreak() {
        if (m_mode40 == 2) {
            return Func0BC3F0();
        }
        if (m_sub1fd0.m_breakTime2f8 > 0.0f && m_sub1fd0.m_breakTotal2fc > 0.0f) {
            return 1;
        }
        return 0;
    }
    // Index of the mob linked at +0x1e28, or -1 (inlined into vf61; GUESS: name).
    int GetLinkIndex() const {
        if (m_link1e20[1] != nullptr) {
            return m_link1e20[1]->m_index44;
        }
        return -1;
    }
    void Func121040();    // sub_140121040
    void Func0D9E10();    // sub_1400d9e10
    void Func0E5260();    // sub_1400e5260
    void Func0E04D0();    // sub_1400e04d0
    int HasInvincibleTime() const { return m_invincibleTime1e98 > 0.0f; }
    // Decides if the current status (vf77) stops the hit, and changes the hit
    // reaction `code` to match (0x1400df7b0; GUESS: names). Returns 1 when the
    // status takes the hit, 0 otherwise.
    int Func0DF7B0(MobHitEntry* entry, MobHitList* list, MobHitRecord* record, int index,
                   int* out1, float* out2, int* code, int* out4, int* out5);
    void Func0E6AA0(MobHitEntry* entry, void* data);  // sub_1400e6aa0
    int Func1473B0();     // sub_1401473b0
    int Func11F880(int arg);  // sub_14011f880
    void Func0E5510();    // sub_1400e5510
    void Func0E6090();    // sub_1400e6090

    unsigned char m_pad0030[0x10];      // +0x0030
    int m_mode40;                       // +0x0040
    int m_index44;                      // +0x0044
    int m_setupFlags48;                 // +0x0048, what vf16 sets up (GUESS: name)
    unsigned char m_pad004c[0x04];      // +0x004c
    int m_controlKind50;                // +0x0050, see GetControlKind
    unsigned int m_flags54;             // +0x0054
    unsigned int m_flags58;             // +0x0058 (bit 6: vf79 damage boost)
    unsigned int m_flags5c;             // +0x005c (vf77 state requests)
    unsigned int m_flags60;             // +0x0060 (vf77 state requests)
    unsigned int m_flags64;             // +0x0064 (bit 4: vf28/vf29 apply the global rate)
    union {
        unsigned int m_flags68;         // +0x0068 (bit 0 blocks vf43)
        unsigned short m_flags68_lo;    // vf61 clears the low half with one store
    };
    unsigned int m_immune6c;            // +0x006c, bad statuses that do not work (GUESS: name)
    unsigned int m_flags70;             // +0x0070
    unsigned int m_flags74;             // +0x0074
    unsigned int m_flags78;             // +0x0078
    float m_seconds7c;                  // +0x007c; vf39 uses it at a 30 fps render rate
    float m_seconds80;                  // +0x0080
    int m_startFrame84;                 // +0x0084 (GUESS: name)
    unsigned char m_pad0088[0x04];      // +0x0088
    int m_dashBackwards8c;              // +0x008c, 1 looks away from the end of the dash (GUESS: name)
    XG::Eva::EmRandom m_rand090;        // +0x0090 (0x10B)
    XG::Eva::EmRandom m_rand0a0;        // +0x00a0 (0x10B)
    MobStatsB0 m_stats0b0;              // +0x00b0 (0x340B)
    struct { unsigned char m_pad00[0x10]; unsigned int m_value10; }* m_obj3f0;  // +0x03f0
    unsigned char m_pad03f8[0x08];      // +0x03f8
    MobSnapshot m_snapshot400;          // +0x0400 (0xd0B), written by vf55
    MobCharacterFiles* m_files4d0;      // +0x04d0
    MobBody* m_body4d8;                 // +0x04d8
    PhysVarChar* m_owned4e0;            // +0x04e0
    MobState4E8* m_state4e8;            // +0x04e8
    void* m_files4f0[2];                // +0x04f0
    void* m_skillFiles500[9];           // +0x0500
    MobSequencer* m_sequencer548;       // +0x0548, the character's own animations
    MobSequencer* m_skillSequencers550[9];       // +0x0550, by skill slot
    MobSequencer* m_sequencer598;       // +0x0598
    MobSequencer* m_sequencer5a0;       // +0x05a0
    MobSequencer* m_sequencer5a8;       // +0x05a8
    MobSequencer* m_borrowedSequencers5b0[14][9];  // +0x05b0, by fighter and skill slot
    int m_portraitFrames9a0;            // +0x09a0, vf42 waits 30 of them
    unsigned int m_portrait9a4[4];      // +0x09a4 portrait unit ids (0xffffffff: none)
    unsigned int m_portrait9b4[4];      // +0x09b4
    unsigned int m_portrait9c4[4];      // +0x09c4
    int m_portrait_drawn9d4;            // +0x09d4, set when vf50 renders a portrait
    MobObj9D8* m_obj9d8;                // +0x09d8
    MobVfxOwner m_vfx9e0;               // +0x09e0 (0x30B)
    MobSubA10 m_sub_a10;                // +0x0a10 (0x100B)
    MobSubB10 m_sub_b10;                // +0x0b10 (0x4a0B)
    MobBadStatus m_bad_status;          // +0x0fb0 (0x220B)
    MobSub11D0 m_sub11d0;               // +0x11d0 (0x6b8B)
    MobSub602E0 m_sub1888;              // +0x1888 (0x18B)
    MobVec18 m_vec18a0[9];              // +0x18a0..+0x1978 (0xd8B)
    MobVec18 m_vec1978[9];              // +0x1978..+0x1a50 (0xd8B)
    int m_value1a50;                    // +0x1a50
    unsigned char m_pad1a54[0x04];      // +0x1a54
    MobSub6F480 m_sub1a58;              // +0x1a58 (0x18B)
    Eva::EmVector m_pos1a70;            // +0x1a70
    Eva::EmVector m_previousPos1a80;    // +0x1a80
    Eva::EmVector m_velocity1a90;       // +0x1a90
    Eva::EmVector m_vec1aa0;            // +0x1aa0
    Eva::EmVector m_vec1ab0;            // +0x1ab0
    Eva::EmVector m_vec1ac0;            // +0x1ac0
    Eva::EmVector m_vec1ad0;            // +0x1ad0
    Eva::EmVector m_vec1ae0;            // +0x1ae0
    Eva::EmVector m_vec1af0;            // +0x1af0
    Eva::EmVector m_vec1b00;            // +0x1b00, up
    Eva::EmVector m_bodyOffset1b10;     // +0x1b10, what the physics body adds to the position
    Eva::EmVector m_vec1b20;            // +0x1b20
    int m_contacts1b30[8];              // +0x1b30, pushes against each player slot (GUESS: name)
    int m_value1b50;                    // +0x1b50
    unsigned char m_pad1b54[0x0c];      // +0x1b54
    Eva::EmVector m_vec1b60;            // +0x1b60
    int m_ascending1b70;                // +0x1b70, the ascend button moves the fighter
    int m_descending1b74;               // +0x1b74, the descend button does
    int m_descendingByBoth1b78;         // +0x1b78, descends while the ascend button is held
    int m_value1b7c;                    // +0x1b7c
    int m_value1b80;                    // +0x1b80
    unsigned char m_pad1b84[0x0c];      // +0x1b84
    int m_value1b90;                    // +0x1b90
    unsigned char m_pad1b94[0x0c];      // +0x1b94
    Eva::EmVector m_vec1ba0;            // +0x1ba0
    Eva::EmVector m_vec1bb0;            // +0x1bb0
    float m_value1bc0;                  // +0x1bc0
    union {
        int m_value1bc4;                // +0x1bc4
        float m_dashTime1bc4;
    };
    unsigned char m_pad1bc8[0x08];      // +0x1bc8
    Eva::EmVector m_vec1bd0;            // +0x1bd0
    unsigned __int64 m_value1be0;       // +0x1be0
    unsigned char m_pad1be8[0x08];      // +0x1be8
    MobSub1BF0 m_sub1bf0;               // +0x1bf0 (0xc0B)
    float m_motion1cb0[7];              // +0x1cb0..+0x1ccc: yaw, yaw to reach, pitch, pitch to reach; zeroed by vf21
    unsigned char m_pad1ccc[0x04];      // +0x1ccc
    MobVec4 m_dir1cd0;                  // +0x1cd0, vf21 sets (0, 0, -1, 0)
    float m_value1ce0;                  // +0x1ce0, vf21 sets 0.5f
    int m_value1ce4;                    // +0x1ce4, Move flag 0x80
    int m_value1ce8;                    // +0x1ce8
    int m_value1cec;                    // +0x1cec
    MobSub1CF0 m_sub1cf0;               // +0x1cf0 (0x14B)
    MobSub1D04 m_sub1d04;               // +0x1d04 (0x24B)
    MobSub602E0 m_sub1d28;              // +0x1d28 (0x18B)
    MobSub6F480 m_sub1d40;              // +0x1d40 (0x18B)
    unsigned char m_pad1d58[0x08];      // +0x1d58
    Eva::EmVector m_vec1d60;            // +0x1d60
    Eva::EmVector m_hitDir1d70;         // +0x1d70, direction the last hit pushes in
    Eva::EmVector m_vec1d80;            // +0x1d80
    unsigned char m_pad1d90[0x04];      // +0x1d90
    unsigned short m_kind1d94;          // +0x1d94; 6 and 0x15 make vf74 return 8
    unsigned char m_pad1d96[0x26];      // +0x1d96
    float m_hitSpeed1dbc;               // +0x1dbc
    float m_hitDecay1dc0;               // +0x1dc0
    unsigned char m_pad1dc4[0x0c];      // +0x1dc4
    float m_hitTarget1dd0[3];           // +0x1dd0, point the hit pulls the fighter to
    unsigned char m_pad1ddc[0x06];      // +0x1ddc
    unsigned short m_hitTime1de2;       // +0x1de2
    unsigned char m_pad1de4[0x14];      // +0x1de4
    unsigned int m_hitFlags1df8;        // +0x1df8
    unsigned char m_pad1dfc[0x1c];      // +0x1dfc
    unsigned __int64 m_value1e18;       // +0x1e18
    Mob* m_link1e20[3];                 // +0x1e20..+0x1e38
    unsigned __int64 m_value1e38;       // +0x1e38
    unsigned __int64 m_value1e40;       // +0x1e40
    int m_value1e48;                    // +0x1e48
    float m_lastDamage1e4c;             // +0x1e4c
    float m_comboDamage1e50;            // +0x1e50
    float m_comboDamageBy1e54[14];      // +0x1e54..+0x1e8c, per attacker
    int m_comboCount1e8c;               // +0x1e8c
    Mob* m_comboMob1e90;                // +0x1e90, attacker of the combo
    float m_invincibleTime1e98;         // +0x1e98 (GUESS: name)
    int m_code1e9c;                     // +0x1e9c, last hit code (-1: none)
    float m_time1ea0;                   // +0x1ea0
    int m_state1ea4;                    // +0x1ea4, current state that vf77 resolves against
    float m_value1ea8;                  // +0x1ea8
    float m_value1eac;                  // +0x1eac
    float m_value1eb0;                  // +0x1eb0
    unsigned char m_pad1eb4[0x0c];      // +0x1eb4
    Eva::EmVector m_push1ec0;           // +0x1ec0, velocity SetVelocity gave
    float m_pushDecay1ed0;              // +0x1ed0
    int m_pullInAir1ed4;                // +0x1ed4
    unsigned char m_pad1ed8[0x08];      // +0x1ed8
    MobVec4 m_pullTarget1ee0;           // +0x1ee0
    float m_pullSpeed1ef0;              // +0x1ef0
    float m_pullDecay1ef4;              // +0x1ef4
    float m_pullTime1ef8;               // +0x1ef8
    unsigned char m_pad1efc[0x04];      // +0x1efc
    MobVec4 m_vec1f00;                  // +0x1f00
    int m_value1f10;                    // +0x1f10
    int m_value1f14;                    // +0x1f14
    int m_value1f18;                    // +0x1f18
    unsigned char m_pad1f1c[0x04];      // +0x1f1c
    Eva::EmVector m_vec1f20;            // +0x1f20
    int m_value1f30;                    // +0x1f30
    int m_value1f34;                    // +0x1f34
    int m_value1f38;                    // +0x1f38
    float m_value1f3c;                  // +0x1f3c
    int m_value1f40;                    // +0x1f40
    int m_value1f44;                    // +0x1f44
    int m_knockOutBy1f48[14];           // +0x1f48, own index, per fighter knocked out
    int m_knockedOut1f80[14];           // +0x1f80, 1 per fighter knocked out
    int m_knockOuts1fb8;                // +0x1fb8
    int m_knockOutSkill1fbc;            // +0x1fbc, 0 super, 1 ultimate, -1 other
    int m_knockOutFlag1fc0;             // +0x1fc0
    int m_knockOutLast1fc4;             // +0x1fc4, index of the last one
    int m_knockedOutBy1fc8;             // +0x1fc8
    int m_knockOutLevel1fcc;            // +0x1fcc, largest level lead of one of them
    MobSub1FD0 m_sub1fd0;               // +0x1fd0 (0x358B)
    MobSub577F0 m_sub2328;              // +0x2328 (0x30B)
    MobSubC0050 m_arr2358[14];          // +0x2358..+0x2518 (0x1c0B)
    MobSubC0050 m_arr2518[14];          // +0x2518..+0x26d8 (0x1c0B)
    int m_count26d8[14];                // +0x26d8..+0x2710
    int m_clash2710;                    // +0x2710, both hit each other at once (GUESS: name)
    int m_clashIndex2714;               // +0x2714, the other fighter of state 0x41 (GUESS: name)
    int m_clashPartner2718;             // +0x2718, sent to the other machines (GUESS: name)
    int m_value271c;                    // +0x271c
    int m_value2720;                    // +0x2720
    unsigned short m_sendFlags2724;     // +0x2724, 1 and 2 as in vf76, 4 (GUESS: name)
    unsigned char m_pad2726[0x02];      // +0x2726
    int m_rateFrames2728;               // +0x2728, 16.16 frames until the rate below (GUESS: names)
    float m_rateAfter272c;              // +0x272c
    int m_unk2730;                      // +0x2730
    int m_value2734;                    // +0x2734
    int m_value2738;                    // +0x2738
    int m_value273c;                    // +0x273c
    union {
        struct {
    unsigned char m_pad2740[0x08];      // +0x2740
    unsigned short m_halfPos2748[3];    // +0x2748, half floats: where another machine has the fighter
    unsigned short m_halfVelocity274e[3];  // +0x274e, its velocity
    unsigned char m_pad2754[0x05];      // +0x2754
    unsigned char m_kind2759;           // +0x2759 (0x12: charged attack)
    unsigned char m_pad275a[0x04];      // +0x275a
    unsigned short m_half275e;          // +0x275e, half float charge time
    unsigned char m_pad2760[0x58];      // +0x2760
        };
        struct {
            MobNetState m_net2740;      // +0x2740, the state to send, or the last one that came
            MobNetState m_net277c;      // +0x277c, the one before
        };
        struct {
            MobNetHit m_netHit2740;
            MobNetHit m_netHit277c;
        };
    };
    int m_value27b8;                    // +0x27b8, 1 and 2 switch root motion off
    int m_ultRequests27bc;              // +0x27bc, team attacks asked for over the network (GUESS: name)
    unsigned int m_sendFlags27c0;       // +0x27c0, flags for the next state (GUESS: names)
    unsigned int m_sendWait27c4;        // +0x27c4, milliseconds
    unsigned int m_lastStats27c8;       // +0x27c8
    int m_slot27cc;                     // +0x27cc, compared with the local player slot
    unsigned char m_pad27d0[0x04];      // +0x27d0
    unsigned int m_lastSent27d4[14];    // +0x27d4, when each session last got a state
    int m_lostSessions280c;             // +0x280c, bit per player slot
    int m_value2810;                    // +0x2810
    float m_value2814;                  // +0x2814, vf19 sets 1.0f
    unsigned char m_pad2818[0x18];      // +0x2818
    float m_value2830;                  // +0x2830, vf19 sets 1.0f
    int m_value2834;                    // +0x2834
    int m_value2838;                    // +0x2838
    unsigned char m_pad283c[0x04];      // +0x283c
    MobList2840 m_list2840;             // +0x2840 (0x10B)
    union {
        int m_bases2850[6];             // number of the last state each session has
        struct {
    void* m_unk2850;                    // +0x2850
    void* m_unk2858;                    // +0x2858
    void* m_unk2860;                    // +0x2860
        };
    };
    unsigned char m_pad2868[0x04];      // +0x2868
    float m_value286c;                  // +0x286c, SetupState sets 10.0f
    unsigned char m_pad2870[0x08];      // +0x2870
    int m_value2878;                    // +0x2878, DelayState is allowed
    int m_forcedState287c;              // +0x287c, -1 for none (GUESS: name)
    int m_value2880;                    // +0x2880, 1 while action 0xcc delays a state
    int m_value2884;                    // +0x2884
    int m_value2888;                    // +0x2888
    int m_values288c[14];               // +0x288c
    int m_value28c4;                    // +0x28c4
    int m_value28c8;                    // +0x28c8
    unsigned char m_pad28cc[0x04];      // +0x28cc
    MobSub13B0 m_arr28d0[3];            // +0x28d0..+0x63e0 (0x3b10B)
    int m_value63e0;                    // +0x63e0
    int m_value63e4;                    // +0x63e4
    float m_value63e8;                  // +0x63e8, seconds
    unsigned char m_pad63ec[0x04];      // +0x63ec
    MobSub63F0 m_sub63f0;               // +0x63f0 (0x2cB)
    float m_phys_value641c;             // +0x641c
    unsigned char m_pad6420[0x10];      // +0x6420
    MobSub6430 m_sub6430;               // +0x6430 (0x248B)
    MobList6678 m_list6678;             // +0x6678 (0x10B)
    unsigned char m_pad6688[0x04];      // +0x6688
    int m_value668c;                    // +0x668c
    int m_value6690;                    // +0x6690
    int GetValue6690() const { return m_value6690; }
    float m_value6694;                  // +0x6694
    unsigned char m_pad6698[0x04];      // +0x6698
    int m_stageReturning669c;           // +0x669c, on the way back to the stage (GUESS: names)
    float m_stageReturnTime66a0;        // +0x66a0
    float m_stageReturnTotal66a4;       // +0x66a4
    int m_value66a8;                    // +0x66a8, cleared by vf61
    unsigned char m_pad66ac[0x24];      // +0x66ac
    int m_value66d0;                    // +0x66d0
    int m_value66d4;                    // +0x66d4, effect 0x29 is wanted (GUESS)
    int m_effect29On66d8;               // +0x66d8, set while SetEffect29 has effect 0x29 playing
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
