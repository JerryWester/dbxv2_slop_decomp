#pragma once
#include "Eva/EmRandom.h"
#include "Game/Lobby/CharaPet.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}  // namespace Eva
namespace Game {
namespace Battle {

class MobBase {
public:
    virtual ~MobBase() {}

protected:
    XG::Monitor m_monitor;  // +0x008 (0x28B)
};

struct MobVfxA00 {
    void Func102950();  // sub_140102950
    void Func102810();  // sub_140102810
    unsigned char m_pad00[0x0c];
    int m_value0c;  // +0x0c; vf23 skips the two calls while negative
};

class MobVfxOwner : public Vfx::IVfxOwner {
public:
    virtual ~MobVfxOwner() {}
    unsigned char m_pad08[0x18];
    MobVfxA00* m_obj20;  // +0x20 (Mob +0xa00)
    unsigned char m_pad28[0x08];  // total 0x30
};

class Mob;
struct MobSubA10 {
    ~MobSubA10();                    // 0x14001f580
    void Forget(Mob* mob);           // sub_14010d950 (GUESS: name)
    unsigned char m_data[0x100];
};
struct MobSubB10 {
    ~MobSubB10();                    // sub_1401062f0
    void Forget(Mob* mob);           // sub_1401095c0 (GUESS: name)
    Mob* Func107470();               // sub_140107470
    unsigned char m_data[0x4a0];
};
// Object at Mob +0x1198, or the default instance dat_141487b38 when null.
class MobRelation {
public:
    virtual void vf00();
    virtual void Forget(Mob* self, Mob* mob);  // slot 1 (GUESS: name)
};
struct MobObj11B8 {
    void Func2A08C0();  // sub_1402a08c0
};
struct MobObj11C0 {
    void Reset();  // sub_140114f80 (GUESS: name)
};
// Object at MobBadStatus +0x1f0 (Mob +0x11a0); only slot 1 is called.
class MobStatusHook {
public:
    virtual void vf00();
    virtual void vf01();
};

struct MobBadStatus {
    ~MobBadStatus();          // 0x140104370
    void AddTime(unsigned int* time);  // sub_140105080 (GUESS: name)
    unsigned char m_pad000[0x1e8];
    MobRelation* m_relation1e8;  // +0x1e8 (Mob +0x1198)
    MobStatusHook* m_hook1f0;    // +0x1f0 (Mob +0x11a0)
    unsigned char m_pad1f8[0x10];
    MobObj11B8* m_obj208;        // +0x208 (Mob +0x11b8)
    MobObj11C0* m_obj210;        // +0x210 (Mob +0x11c0)
    unsigned char m_pad218[0x08];
};
// Record returned by MobSub11D0::FindAwokenSkill (only +0x36 is read).
struct MobAwokenSkill {
    unsigned char m_pad00[0x36];
    short m_level36;  // +0x36 (vf28/vf29 treat 1 and 10 alike)
};
struct MobSub11D0 {
    ~MobSub11D0();  // sub_1400edbe0
    MobAwokenSkill* FindAwokenSkill();  // nt_awoken_skills_1400EEA10 (GUESS: name)
    void Forget(unsigned short index);  // sub_1400ef500 (GUESS: name)
    unsigned char m_pad000[0xb8];
    int m_level0b8;   // +0x0b8 (Mob +0x1288), compared with the level thresholds
    unsigned char m_pad0bc[0x334];
    int m_state3f0;   // +0x3f0 (Mob +0x15c0); 0x12 and 0x33 enable the awoken rates
    unsigned char m_pad3f4[0x2c4];
};
// Object pointed to by Mob +0x9d8; vf23 calls these resets in order.
struct MobObj9D8 {
    void Func17440();  // sub_140117440
    void Func17480();  // sub_140117480
    void Func17710();  // sub_140117710
    void Func17540();  // sub_140117540
    void Func176C0();  // sub_1401176c0
    void Func17610();  // sub_140117610
    void Func17380();  // sub_140117380
};
struct MobSub1CF0 {
    void Reset();  // sub_14010b300 (GUESS: name)
    unsigned char m_data[0x14];
};
struct MobSub1D04 {
    void Reset();  // sub_14010b2f0 (GUESS: name)
    unsigned char m_data[0x24];
};
// Stat block at Mob +0x0b0 (0x340 bytes; vf24 copies it whole). The rate
// getters take the mob index (+0x44).
struct MobStatsB0 {
    int HasPartner();            // sub_140118440: m_partner300 >= 0 (GUESS: name)
    class Mob* GetPartner();     // sub_1401183c0: battle system mob m_partner300 (GUESS: name)
    float Func17E80(int index);  // sub_140117e80 (vf28)
    float Func18010(int index);  // sub_140118010 (vf29)
    float Func181B0(int index);  // sub_1401181b0 (vf28/vf29, other awoken levels)
    float Func18350(int index);  // sub_140118350 (vf28/vf29, awoken level 1 or 10)
    unsigned int m_flags00;  // +0x000 (Mob +0x0b0); bit 4 checked by vf23
    unsigned char m_pad04[0x74];
    int m_base78;     // +0x078 (Mob +0x128) vf28 base value
    int m_base7c;     // +0x07c (Mob +0x12c) vf29 base value
    int m_awoken80;   // +0x080 (Mob +0x130)
    int m_awoken84;   // +0x084 (Mob +0x134) awoken level 1 or 10
    unsigned char m_pad088[0x34];
    float m_hp0bc;    // +0x0bc (Mob +0x16c), reduced by vf79 (GUESS: health)
    unsigned char m_pad0c0[0x240];
    int m_partner300; // +0x300 (Mob +0x3b0) partner mob index, -1 for none
    unsigned char m_pad304[0x3c];
};
struct MobSub602E0 { ~MobSub602E0(); unsigned char m_data[0x18]; };  // sub_1400602e0
struct MobVec18 { ~MobVec18(); unsigned char m_data[0x18]; };        // 0x14003e8b0
// Vector of {id, mob} links (sub_14006f480 destroys it).
struct MobLink {
    int m_id;
    Mob* m_mob;
};
struct MobSub6F480 {
    ~MobSub6F480();  // sub_14006f480
    MobLink* m_begin;
    MobLink* m_end;
    unsigned char m_pad10[0x10];
};
struct MobSub1FD0 {
    ~MobSub1FD0();  // sub_1400bffc0
    void Forget(Mob* mob);  // sub_14010f900 (GUESS: name)
    void Func10F740();      // sub_14010f740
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
        int m_lo;
        int m_hi;
        int m_id;
    };
    unsigned char m_pad000[0x50];
    Mob* m_target050;   // +0x050 (Mob +0x2020), read by vf43 while +0x164 is 0 or 1
    unsigned char m_pad058[0x10c];
    int m_target_mode164;  // +0x164 (Mob +0x2134)
    unsigned char m_pad168[0xc8];
    int m_value230;     // +0x230 (Mob +0x2200)
    int m_id234;        // +0x234 (Mob +0x2204)
    void* m_ptr238;     // +0x238 (Mob +0x2208)
    Slot m_slots240[14];  // +0x240..+0x2e8 (Mob +0x2210)
    int m_slot_count2e8;  // +0x2e8 (Mob +0x22b8)
    int m_id2ec;        // +0x2ec (Mob +0x22bc)
    int m_id2f0;        // +0x2f0 (Mob +0x22c0)
    int m_value2f4;     // +0x2f4 (Mob +0x22c4)
    float m_guard2f8;   // +0x2f8 (Mob +0x22c8); with +0x2fc, both positive blocks damage
    float m_guard2fc;   // +0x2fc (Mob +0x22cc)
    int m_track300;     // +0x300 (Mob +0x22d0); 1 accumulates damage into +0x304
    float m_damage304;  // +0x304 (Mob +0x22d4)
    int m_value308;     // +0x308 (Mob +0x22d8)
    int m_id30c;        // +0x30c (Mob +0x22dc)
    unsigned char m_pad310[0x20];
    int m_event_id330;  // +0x330 (Mob +0x2300), passed to QmlIdToEventCast
    int m_value334;     // +0x334 (Mob +0x2304); vf43 picks the gate test by it
    unsigned char m_pad338[0x20];
};
struct MobSub577F0 {
    ~MobSub577F0();  // 0x1400577f0
    unsigned char m_pad00[0x24];
    float m_scale24;  // +0x24 (Mob +0x234c), final factor of vf28/vf29
    unsigned char m_pad28[0x08];
};
struct MobSubC0050 {
    ~MobSubC0050();         // loc_1400c0050
    void Forget(Mob* mob);  // sub_14011e110 (GUESS: name)
    unsigned char m_data[0x20];
};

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
    unsigned char m_pad0dc[0x88];
    unsigned char m_flag164;    // +0x164 (Mob +0x6594), cleared by vf03 for itself
    unsigned char m_pad165[0xe3];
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
    virtual int vf79(float damage);  // 0x1400c9910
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
    virtual void vf92();
    virtual void vf93();
    virtual void vf94();
    virtual void vf95();
    virtual void vf96();
    virtual void vf97();
    virtual void vf98();
    virtual void vf99();
    virtual void vf100();
    virtual void vf101();
    virtual void vf102();
    virtual void vf103();
    virtual void vf104();
    virtual void vf105();
    virtual void vf106();
    virtual void vf107();
    virtual int vf108(void* view, float scale, int arg3, int arg4);  // slot 108, used by Mob::vf43
    virtual void vf109();
    virtual void vf110();
    virtual void vf111();
    virtual void vf112();
    virtual void vf113();
    virtual void vf114();
    virtual void vf115();
    virtual void vf116();
    virtual void vf117();
    virtual void vf118();
    virtual void vf119();
    virtual void vf120();
    virtual void vf121();
    virtual void vf122();
    virtual void vf123();
    virtual void vf124();
    virtual void vf125();
    virtual void vf126();
    virtual void vf127();
    virtual void vf128();
    virtual void vf129();
    virtual void vf130();
    virtual void vf131();
    virtual void vf132();
    virtual void vf133();
    virtual void vf134();
    virtual void vf135();
    virtual void vf136();
    virtual void vf137();
    virtual void vf138();
    virtual void vf139();
    virtual void vf140();
    virtual void vf141();
    virtual void vf142();
    virtual void vf143();
    virtual void vf144();
    virtual void vf145();
    virtual void Func146(float value, int arg);  // slot 146; vf50 passes 0.0f, 1
    virtual void vf147();
    virtual void vf148();
    virtual void vf149();
    virtual void vf150();
    virtual void vf151();
    virtual void vf152();
    virtual void vf153();
    virtual void vf154();
    virtual void vf155();
    virtual void vf156();
    virtual void vf157();
    virtual void vf158();
    virtual void vf159();
    virtual void vf160();
    virtual void vf161();
    virtual void vf162();
    virtual void vf163();
    virtual void vf164();
    virtual void vf165();
    virtual void vf166();
    virtual void vf167();
    virtual void vf168();
    virtual void vf169();
    virtual void vf170();
    virtual void vf171();
    virtual void vf172();
    virtual void Func173(int arg);  // slot 173; vf24 passes -1
};

// Object at Mob +0x4e0, owned and deleted through its virtual destructor.
// Physics character owned at Mob +0x4e0 (0x120 bytes).
class PhysVarChar {
public:
    PhysVarChar(void* world, class Mob* owner);  // 0x140141040
    virtual ~PhysVarChar();
    virtual void vf01();
    virtual void Activate();  // slot 2 (GUESS: name)
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void Deactivate();  // slot 8 (GUESS: name)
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
    void Func1F63B0();     // sub_1401f63b0
    int m_value18;  // +0x18
};

class Mob : public MobBase {
public:
    virtual ~Mob();
    // Mob vtable 0x140f6c078 has 85 slots; unrecovered slots are placeholders.
    virtual void vf01();
    virtual void vf02();
    virtual void vf03(Mob* mob);  // 0x1400d5b10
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
    virtual void vf23();  // 0x1400d63b0
    virtual void vf24();  // 0x1400d6980
    virtual void vf25();  // 0x1400d5ef0
    virtual void vf26();
    virtual void vf27();  // 0x1400d5650
    virtual float vf28();  // 0x1400c7fe0
    virtual float vf29();  // 0x1400c8130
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
    virtual int vf74(const void* pos, int frame, int arg3, int arg4);  // 0x1400c8bf0
    virtual void vf75();
    virtual void vf76();
    virtual int vf77(int index);
    virtual void vf78();
    virtual int vf79(float damage);  // 0x1400c9910
    virtual void vf80();
    virtual int vf81();  // 0x1400e08a0
    virtual void vf82();
    virtual void vf83(int enable, void* arg2, void* arg3, void* arg4, unsigned char* out5,
                      short* out6, short* out7);  // 0x1400e10d0
    virtual void vf84(int enable, void* arg2, void* arg3, void* arg4, void* arg5, void* arg6,
                      void* arg7, int* out8, int* out9);  // 0x1400e1100

private:
    int GetBattleMode();  // sub_1400c9340 (GUESS: name)
    int Func0BC3F0();     // sub_1400bc3f0 (reads +0x676c)
    void Func0C4570(int id);  // nt_awoken_skills_1400C4570
    int Func0C8770();         // sub_1400c8770 (awoken skill +0x08, or -1)
    int Func0C87A0();         // sub_1400c87a0 (level class; vf28/vf29 inline the same lookup)
    // Inlined into vf77 and vf79 (GUESS: name).
    int IsGuarded() {
        if (m_mode40 == 2) {
            return Func0BC3F0();
        }
        if (m_sub1fd0.m_guard2f8 <= 0.0f || m_sub1fd0.m_guard2fc <= 0.0f) {
            return 0;
        }
        return 1;
    }
    void Func121040();    // sub_140121040
    void Func0D9E10();    // sub_1400d9e10

    unsigned char m_pad0030[0x10];      // +0x0030
    int m_mode40;                       // +0x0040
    int m_index44;                      // +0x0044
    unsigned char m_pad0048[0x0c];      // +0x0048
    unsigned int m_flags54;             // +0x0054
    unsigned int m_flags58;             // +0x0058 (bit 6: vf79 damage boost)
    unsigned int m_flags5c;             // +0x005c (vf77 state requests)
    unsigned int m_flags60;             // +0x0060 (vf77 state requests)
    unsigned int m_flags64;             // +0x0064 (bit 4: vf28/vf29 apply the global rate)
    unsigned int m_flags68;             // +0x0068 (bit 0 blocks vf43)
    unsigned char m_pad006c[0x08];      // +0x006c
    unsigned int m_flags74;             // +0x0074
    unsigned int m_flags78;             // +0x0078
    unsigned char m_pad007c[0x14];      // +0x007c
    XG::Eva::EmRandom m_rand090;        // +0x0090 (0x10B)
    XG::Eva::EmRandom m_rand0a0;        // +0x00a0 (0x10B)
    MobStatsB0 m_stats0b0;              // +0x00b0 (0x340B)
    unsigned char m_pad03f0[0xe8];      // +0x03f0
    MobBody* m_body4d8;                 // +0x04d8
    PhysVarChar* m_owned4e0;            // +0x04e0
    MobState4E8* m_state4e8;            // +0x04e8
    unsigned char m_pad04f0[0x4b4];     // +0x04f0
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
    unsigned char m_pad1a50[0x08];      // +0x1a50
    MobSub6F480 m_sub1a58;              // +0x1a58 (0x20B)
    unsigned char m_pad1a78[0x274];     // +0x1a78
    int m_value1cec;                    // +0x1cec
    MobSub1CF0 m_sub1cf0;               // +0x1cf0 (0x14B)
    MobSub1D04 m_sub1d04;               // +0x1d04 (0x24B)
    MobSub602E0 m_sub1d28;              // +0x1d28 (0x18B)
    MobSub6F480 m_sub1d40;              // +0x1d40 (0x20B)
    unsigned char m_pad1d60[0x34];      // +0x1d60
    unsigned short m_kind1d94;          // +0x1d94; 6 and 0x15 make vf74 return 8
    unsigned char m_pad1d96[0x8a];      // +0x1d96
    Mob* m_link1e20[3];                 // +0x1e20..+0x1e38
    unsigned char m_pad1e38[0x1c];      // +0x1e38
    int m_count1e54[14];                // +0x1e54..+0x1e8c
    unsigned char m_pad1e8c[0x18];      // +0x1e8c
    int m_state1ea4;                    // +0x1ea4, current state that vf77 resolves against
    unsigned char m_pad1ea8[0x128];     // +0x1ea8
    MobSub1FD0 m_sub1fd0;               // +0x1fd0 (0x358B)
    MobSub577F0 m_sub2328;              // +0x2328 (0x30B)
    MobSubC0050 m_arr2358[14];          // +0x2358..+0x2518 (0x1c0B)
    MobSubC0050 m_arr2518[14];          // +0x2518..+0x26d8 (0x1c0B)
    int m_count26d8[14];                // +0x26d8..+0x2710
    unsigned char m_pad2710[0x20];      // +0x2710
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
