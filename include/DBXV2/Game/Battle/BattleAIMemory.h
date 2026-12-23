#pragma once
#include "Eva/EmMath.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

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

    unsigned char m_unk00[0x18];
    int m_unk18;
    unsigned char m_unk1c[0x18];
    int m_unk34;  // 1 while a charged blow is held
    unsigned char m_unk38[0x18];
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
    int Func7CF40();                 // 0x14007cf40
    int Func7CF60();                 // 0x14007cf60
    int Func7D030(int arg);          // 0x14007d030
    void Func7D460(int arg);         // 0x14007d460
    void FinishOrder();              // 0x14007d470
    void Func7D580();                // 0x14007d580
    void Func7D640();                // 0x14007d640
    void Func7D6E0(int arg);         // 0x14007d6e0
    void Func7D710(int kind);        // 0x14007d710
    void Func7D730(int bit, int on);  // 0x14007d730
    void NoteButtons(unsigned int buttons);  // 0x14007d750
    void Func7D810(int arg);         // 0x14007d810

    Eva::EmVector m_unk00[3];
    BattleAIContainer m_container30;  // +0x30
    Mob* m_owner;                     // +0x40, the fighter itself
    unsigned char m_unk48[0x8];
    int m_mode;                       // +0x50
    int m_action;                     // +0x54, -1 for none, at most 18
    int m_order;                      // +0x58, what to do
    unsigned char m_unk5c[0x4];
    Fix16 m_time60;                   // +0x60
    Fix16 m_time64;                   // +0x64
    unsigned char m_unk68[0x4];
    unsigned int m_unk6c;             // +0x6c, a combo only runs up to 4
    unsigned char m_unk70[0x10];
    Eva::EmVector m_target_way;       // +0x80, from the fighter to its target
    unsigned char m_unk90[0x38];
    int m_unkc8;                      // +0xc8, set after a direction and a button were pressed together
    unsigned char m_unkcc[0x4];
    int m_unkd0;                      // +0xd0
    unsigned char m_unkd4[0x10];
    // The arguments of the order.
    int m_arg_int0;                   // +0xe4
    int m_arg_int1;                   // +0xe8
    float m_arg_float0;               // +0xec
    float m_arg_float1;               // +0xf0
    float m_arg_float2;               // +0xf4
    unsigned char m_unkf8[0xc];
    Fix16 m_elapsed;                  // +0x104, time since the order began
    unsigned char m_unk108[0x98];
    int m_unk1a0;                     // +0x1a0
    unsigned char m_unk1a4[0x34];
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
