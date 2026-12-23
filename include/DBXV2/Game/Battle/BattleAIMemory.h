#pragma once
#include "Eva/EmMath.h"
#include "XG/Heap.h"

namespace XG {
class MapObject;
namespace Game {
namespace Battle {

class Mob;
struct AiQuestObject;
struct BattleAIOrder;

// 16.16 fixed point, passed through memory (GUESS: name).
struct Fix16 {
    Fix16() {}
    Fix16(const Fix16& other) : value(other.value) {}
    static Fix16 FromRaw(int v) { Fix16 f; f.value = v; return f; }
    static Fix16 FromInt(int i) { return FromRaw(i << 16); }
    Fix16& operator+=(const Fix16& other) { value += other.value; return *this; }
    Fix16 operator+(const Fix16& other) const { return FromRaw(value + other.value); }
    float ToFloat() const {
        int v = value;
        return static_cast<float>(v & 0xffff) / 65536.0f + static_cast<float>(v >> 16);
    }

    int value;
};

// A container of the AI's memory that frees its head node (GUESS: a tree or list).
struct BattleAIContainer {
    ~BattleAIContainer() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // 0x140074020

    void* m_head;
    unsigned __int64 m_size;
};
struct BattleAIContainer2 {
    ~BattleAIContainer2() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // 0x140073f90

    void* m_head;
    unsigned __int64 m_size;
};
struct BattleAIQueue {
    ~BattleAIQueue();  // 0x140070700
    int Has(short number) const {
        for (const short* it = m_begin00; it != m_end08; ++it) {
            if (*it == number) return 1;
        }
        return 0;
    }
    int Lacks(short number) const {
        for (const short* it = m_begin00; it != m_end08; ++it) {
            if (*it == number) return 0;
        }
        return 1;
    }

    short* m_begin00;  // a list of numbers that conditions look for
    short* m_end08;
    void* m_unk10;
    int m_unk18;
    int m_unk1c;
    AiQuestObject* m_object20;  // of a quest, not to be chosen again
    float m_time28;             // for the thing that it fetches
    short m_count2c;
    int m_stopped30;
    int m_unk34;  // 1 while a charged blow is held
    int m_unk38;  // 1 while an attack is held to be charged (GUESS)
    int m_unk3c;
    int m_unk40;
    unsigned char m_unk44[0xc];
    int m_unk50;
    unsigned char m_unk54[0x4];
};

// Only the member that AIBehaviorCommonCombo reads.
struct BattleAIUnk7ce90 {
    unsigned char m_unk00[0x14];
    int m_unk14;
};

// What the AI knows and wants. Only the parts that BattleAI touches are named;
// GUESS: all names.
struct BattleAIMemory {
    BattleAIMemory();  // 0x14007c740

    BattleAIUnk7ce90* Func7CE90();   // 0x14007ce90, a shared body
    void Func7CB50(int arg);         // 0x14007cb50
    int Func7CF40();                 // 0x14007cf40
    int Func7CF60();                 // 0x14007cf60
    int Func7CF80();                 // 0x14007cf80
    int Func7D030(int arg);          // 0x14007d030
    int Func7D040();                 // 0x14007d040
    float Func7CEA0(int key);        // 0x14007cea0, a value by number, not reviewed
    int Func7D140();                 // 0x14007d140
    void Func7D460(int arg);         // 0x14007d460
    void FinishOrder();              // 0x14007d470
    void Func7D580();                // 0x14007d580
    void Func7D640();                // 0x14007d640
    void Func7D6A0(unsigned int buttons, float arg2, float arg3);  // 0x14007d6a0
    void Func7D6E0(int arg);         // 0x14007d6e0
    void Func7D6F0(const BattleAIOrder* order);  // 0x14007d6f0
    void Func7D710(int kind);        // 0x14007d710
    void Func7D730(int bit, int on);  // 0x14007d730
    void NoteButtons(unsigned int buttons);  // 0x14007d750
    void Func7D810(int arg);         // 0x14007d810
    void Func7D830(Fix16 seconds);   // 0x14007d830
    void Func7DB80();                // 0x14007db80

    Eva::EmVector m_unk00[3];
    BattleAIContainer m_container30;  // +0x30
    Mob* m_owner;                     // +0x40, the fighter itself
    Mob* m_target48;                  // +0x48
    int m_mode;                       // +0x50
    int m_action;                     // +0x54, -1 for none, at most 18
    int m_order;                      // +0x58, what to do
    unsigned char m_unk5c[0x4];
    Fix16 m_time60;                   // +0x60
    Fix16 m_time64;                   // +0x64
    int m_unk68;                      // +0x68
    unsigned int m_unk6c;             // +0x6c, how far the target is (GUESS), 0 to 4
    Eva::EmVector m_position70;       // +0x70, where to go
    Eva::EmVector m_target_way;       // +0x80, from the fighter to its target
    int m_range90;                    // +0x90, the same for m_target48
    unsigned char m_unk94[0x34];
    int m_unkc8;                      // +0xc8, set after a direction and a button were pressed together
    unsigned char m_unkcc[0x4];
    int m_unkd0;                      // +0xd0
    MapObject* m_gated8;              // +0xd8, the gate to go through
    unsigned int m_flags_e0;          // +0xe0, Func7D730 sets them; 4 while a goal is set
    // The arguments of the order.
    int m_arg_int0;                   // +0xe4
    int m_arg_int1;                   // +0xe8
    float m_arg_float0;               // +0xec
    float m_arg_float1;               // +0xf0
    float m_arg_float2;               // +0xf4
    unsigned char m_unkf8[0xc];
    Fix16 m_elapsed;                  // +0x104, time since the order began
    unsigned char m_unk108[0x4];
    Fix16 m_time10c;                  // +0x10c, compared by the conditions 35 and 36
    Fix16 m_times110[4];              // +0x110, compared by the conditions 37 to 44
    unsigned char m_unk120[0x10];
    int m_unk130[7];                  // +0x130, by dragon ball, cleared when m_free_ball14c is set
    int m_free_ball14c[7];            // +0x14c, 1 for a dragon ball that lies in the battle (GUESS)
    unsigned char m_unk168[0x8];
    Eva::EmVector m_point170;         // +0x170, the map object to go to
    int m_has_point180;               // +0x180
    int m_special184;                 // +0x184, what AIBehaviorSpecial does, see its Step
    int m_unk188;                     // +0x188
    unsigned char m_unk18c[0x4];
    float m_unk190;                   // +0x190
    float m_unk194;                   // +0x194
    unsigned char m_unk198[0x8];
    int m_unk1a0;                     // +0x1a0
    int m_unk1a4;                     // +0x1a4
    int m_unk1a8;                     // +0x1a8
    unsigned char m_unk1ac[0x14];
    int m_unk1c0;                     // +0x1c0
    int m_unk1c4;                     // +0x1c4
    int m_unk1c8;                     // +0x1c8
    int m_unk1cc;                     // +0x1cc
    short m_unk1d0;                   // +0x1d0
    short m_unk1d2;                   // +0x1d2
    unsigned char m_unk1d4[0x4];
    BattleAIQueue m_queue1d8;         // +0x1d8
    BattleAIContainer2 m_container230;  // +0x230
};
static_assert(sizeof(BattleAIMemory) == 0x240, "element size");

// Helpers of the behaviors, not written yet.
void* Func861C0(BattleAIMemory& memory, int arg);  // 0x1400861c0
int Func86680();                                   // 0x140086680
int Func867C0(Mob* mob);                           // 0x1400867c0

}  // namespace Battle
}  // namespace Game
}  // namespace XG
