#pragma once
#include "Eva/EmRandom.h"
#include "Game/Lobby/CharaPet.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Battle {

class MobBase {
public:
    virtual ~MobBase() {}

protected:
    XG::Monitor m_monitor;  // +0x008 (0x28B)
};

class MobVfxOwner : public Vfx::IVfxOwner {
public:
    virtual ~MobVfxOwner() {}
    unsigned char m_pad08[0x28];  // total 0x30
};

struct MobSubA10 { ~MobSubA10(); unsigned char m_data[0x100]; };     // 0x14001f580
struct MobSubB10 { ~MobSubB10(); unsigned char m_data[0x4a0]; };     // sub_1401062f0
// Object at MobBadStatus +0x1f0 (Mob +0x11a0); only slot 1 is called.
class MobStatusHook {
public:
    virtual void vf00();
    virtual void vf01();
};

struct MobBadStatus {
    ~MobBadStatus();          // 0x140104370
    void AddTime(unsigned int* time);  // sub_140105080 (GUESS: name)
    unsigned char m_pad000[0x1f0];
    MobStatusHook* m_hook1f0;  // +0x1f0 (Mob +0x11a0)
    unsigned char m_pad1f8[0x28];
};
struct MobSub11D0 { ~MobSub11D0(); unsigned char m_data[0x6b8]; };   // sub_1400edbe0
struct MobSub602E0 { ~MobSub602E0(); unsigned char m_data[0x18]; };  // sub_1400602e0
struct MobVec18 { ~MobVec18(); unsigned char m_data[0x18]; };        // 0x14003e8b0
struct MobSub6F480 { ~MobSub6F480(); unsigned char m_data[0x20]; };  // sub_14006f480
struct MobSub1FD0 {
    ~MobSub1FD0();  // sub_1400bffc0
    unsigned char m_pad000[0x330];
    int m_event_id330;  // +0x330 (Mob +0x2300), passed to QmlIdToEventCast
    unsigned char m_pad334[0x24];
};
struct MobSub577F0 { ~MobSub577F0(); unsigned char m_data[0x30]; };  // 0x1400577f0
struct MobSubC0050 { ~MobSubC0050(); unsigned char m_data[0x20]; };  // loc_1400c0050

struct MobList2840 {
    ~MobList2840() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // sub_1400e1050
    void* m_head;
    unsigned __int64 m_size;
};

struct MobSub13B0 { ~MobSub13B0(); unsigned char m_data[0x13b0]; };  // 0x14001f580
struct MobSub6430 {
    ~MobSub6430();  // sub_140274930
    unsigned char m_pad000[0xd8];
    unsigned int m_layer_mask;  // +0xd8 (Mob +0x6508), last mask applied by Mob::vf45
    unsigned char m_pad0dc[0x16c];
};

struct MobList6678 {
    ~MobList6678() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // sub_1400e1000
    void* m_head;
    unsigned __int64 m_size;
};

// Polymorphic body object at Mob +0x4d8. Only the called slots have
// recovered signatures; the rest are placeholders that keep the slot order.
class MobBody {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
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
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();
    virtual void vf26();
    virtual void vf27();
    virtual void vf28();
    virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35();
    virtual void vf36();
    virtual void vf37();
    virtual void vf38();
    virtual void vf39();
    virtual void vf40();
    virtual void vf41();
    virtual void vf42();
    virtual void vf43();
    virtual void vf44();
    virtual void vf45();
    virtual void vf46();
    virtual void vf47();
    virtual void vf48();
    virtual void vf49();
    virtual void vf50();
    virtual void vf51();
    virtual void vf52();
    virtual void vf53();
    virtual void vf54();
    virtual void vf55();
    virtual void vf56();
    virtual void vf57();
    virtual void vf58();
    virtual void vf59();
    virtual void vf60();
    virtual void vf61();
    virtual void vf62();
    virtual void vf63();
    virtual void vf64();
    virtual void vf65();
    virtual void vf66();
    virtual void vf67();
    virtual void vf68();
    virtual void vf69();
    virtual void vf70();
    virtual void vf71();
    virtual void vf72();
    virtual void vf73();
    virtual void vf74();
    virtual void vf75();
    virtual void vf76();
    virtual void vf77();
    virtual void vf78();
    virtual void vf79();
    virtual void vf80();
    virtual void vf81();
    virtual void vf82();
    virtual void vf83();
    virtual void vf84();
    virtual void vf85();
    virtual void vf86();
    virtual void vf87();
    virtual void vf88();
    virtual void vf89();
    virtual void vf90();
    virtual void SetLayerWeight(unsigned int index, float weight, unsigned int mask);  // GUESS: name
};

// Object at Mob +0x4e0, owned and deleted through its virtual destructor.
// Physics character owned at Mob +0x4e0 (0x120 bytes).
class PhysVarChar {
public:
    PhysVarChar(void* world, class Mob* owner);  // 0x140141040
    virtual ~PhysVarChar();
    virtual void vf01();
    virtual void Activate();  // slot 2 (GUESS: name)
    unsigned char m_pad08[0x80];
    int m_value88;  // +0x88
    unsigned char m_pad8c[0x94];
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

struct MobState4E8 {
    unsigned char m_pad00[0x18];
    void Reset(int mode);  // sub_1401f62a0 (GUESS: name)
    int m_value18;  // +0x18
};

class Mob : public MobBase {
public:
    virtual ~Mob();
    // Mob vtable 0x140f6c078 has 85 slots; unrecovered slots are placeholders.
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual int vf11(MobMessage* message);  // 0x1400d0100
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();  // 0x1400c7ac0
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();  // 0x1400d5ef0
    virtual void vf26();
    virtual void vf27();  // 0x1400d5650
    virtual void vf28();
    virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();  // 0x1400c6a30
    virtual void vf35();  // 0x1400c75d0
    virtual void vf36(float seconds);  // 0x1400dd330
    virtual void vf37();
    virtual void vf38();
    virtual void vf39();
    virtual void vf40();
    virtual void vf41();
    virtual void vf42();
    virtual int vf43(int arg);  // 0x1400cfbd0
    virtual void vf44();
    virtual void vf45(void* arg);  // 0x1400c7600
    virtual void vf46(void* arg);  // 0x1400c7900
    virtual void vf47(void* arg);  // 0x1400c7740
    virtual void vf48(void* arg);  // 0x1400c76f0
    virtual void vf49(void* arg);  // 0x1400c7a70
    virtual void vf50();
    virtual void vf51(void* arg);  // 0x1400c7980
    virtual void vf52(void* arg);  // 0x1400c7a20
    virtual void vf53(void* arg);  // 0x1400c79d0
    virtual int vf54();  // 0x1400c8420
    virtual void vf55();
    virtual void vf56();
    virtual void vf57();
    virtual void vf58();
    virtual void vf59();
    virtual void vf60();
    virtual void vf61();
    virtual int vf62();
    virtual void vf63();  // 0x1400cb0c0
    virtual void vf64();
    virtual void vf65();
    virtual void vf66();
    virtual void vf67();
    virtual void vf68();
    virtual void vf69();
    virtual void vf70();
    virtual void vf71();
    virtual void vf72();
    virtual void vf73();
    virtual void vf74();
    virtual void vf75();
    virtual void vf76();
    virtual int vf77(int index);
    virtual void vf78();
    virtual void vf79();
    virtual void vf80();
    virtual int vf81();  // 0x1400e08a0
    virtual void vf82();
    virtual void vf83(int enable, void* arg2, void* arg3, void* arg4, unsigned char* out5,
                      short* out6, short* out7);  // 0x1400e10d0
    virtual void vf84(int enable, void* arg2, void* arg3, void* arg4, void* arg5, void* arg6,
                      void* arg7, int* out8, int* out9);  // 0x1400e1100

private:
    int GetBattleMode();  // sub_1400c9340 (GUESS: name)
    void Func121040();    // sub_140121040
    void Func0D9E10();    // sub_1400d9e10

    unsigned char m_pad0030[0x10];      // +0x0030
    int m_mode40;                       // +0x0040
    int m_index44;                      // +0x0044
    unsigned char m_pad0048[0x0c];      // +0x0048
    unsigned int m_flags54;             // +0x0054
    unsigned char m_pad0058[0x1c];      // +0x0058
    unsigned int m_flags74;             // +0x0074
    unsigned int m_flags78;             // +0x0078
    unsigned char m_pad007c[0x14];      // +0x007c
    XG::Eva::EmRandom m_rand090;        // +0x0090 (0x10B)
    XG::Eva::EmRandom m_rand0a0;        // +0x00a0 (0x10B)
    unsigned char m_pad00b0[0x428];     // +0x00b0
    MobBody* m_body4d8;                 // +0x04d8
    PhysVarChar* m_owned4e0;            // +0x04e0
    MobState4E8* m_state4e8;            // +0x04e8
    unsigned char m_pad04f0[0x4f0];     // +0x04f0
    MobVfxOwner m_vfx9e0;               // +0x09e0 (0x30B)
    MobSubA10 m_sub_a10;                // +0x0a10 (0x100B)
    MobSubB10 m_sub_b10;                // +0x0b10 (0x4a0B)
    MobBadStatus m_bad_status;          // +0x0fb0 (0x220B)
    MobSub11D0 m_sub11d0;               // +0x11d0 (0x6b8B)
    MobSub602E0 m_sub1888;              // +0x1888 (0x18B)
    MobVec18 m_vec18a0[9];              // +0x18a0..+0x1978 (0xd8B)
    MobVec18 m_vec1978[9];              // +0x1978..+0x1a50 (0xd8B)
    unsigned char m_pad1a50[0x08];      // +0x1a50
    MobSub6F480 m_sub1a58;              // +0x1a58 (0x20B)
    unsigned char m_pad1a78[0x2b0];     // +0x1a78
    MobSub602E0 m_sub1d28;              // +0x1d28 (0x18B)
    MobSub6F480 m_sub1d40;              // +0x1d40 (0x20B)
    unsigned char m_pad1d60[0x270];     // +0x1d60
    MobSub1FD0 m_sub1fd0;               // +0x1fd0 (0x358B)
    MobSub577F0 m_sub2328;              // +0x2328 (0x30B)
    MobSubC0050 m_arr2358[14];          // +0x2358..+0x2518 (0x1c0B)
    MobSubC0050 m_arr2518[14];          // +0x2518..+0x26d8 (0x1c0B)
    unsigned char m_pad26d8[0x58];      // +0x26d8
    int m_unk2730;                      // +0x2730
    unsigned char m_pad2734[0x10c];     // +0x2734
    MobList2840 m_list2840;             // +0x2840 (0x10B)
    void* m_unk2850;                    // +0x2850
    void* m_unk2858;                    // +0x2858
    void* m_unk2860;                    // +0x2860
    unsigned char m_pad2868[0x68];      // +0x2868
    MobSub13B0 m_arr28d0[3];            // +0x28d0..+0x63e0 (0x3b10B)
    unsigned char m_pad63e0[0x3c];      // +0x63e0
    int m_phys_value641c;               // +0x641c
    unsigned char m_pad6420[0x10];      // +0x6420
    MobSub6430 m_sub6430;               // +0x6430 (0x248B)
    MobList6678 m_list6678;             // +0x6678 (0x10B)
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
