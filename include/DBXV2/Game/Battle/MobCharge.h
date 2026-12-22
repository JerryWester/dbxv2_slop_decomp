#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

// The part of an action that repeats while its button is held, such as a charged shot: Mob +0x9f0.
// A charge entry of the BAC file fills in the frames. The longer the charge, the further the action
// that follows is from the current one. RTTI XG::Game::Battle::MobCharge (vtable 0x140f6db80).
class MobCharge {
public:
    enum Flags {
        kActive = 1,
        kAutomatic = 2,  // does not need the button (GUESS)
    };

    explicit MobCharge(Mob* mob);        // 0x1401057a0
    virtual ~MobCharge() {}              // deleting 0x1401057e0
    virtual void Update(int ticks);      // 0x140105950, 16.16 frames
    virtual void Finish(int completed);  // 0x140105d30, goes on with the action
    void Reset();                        // 0x140105820
    int Step(int ticks);                 // 0x140105a40, 1 when it is fully charged
    void Start();                        // 0x140105eb0
    static void operator delete(void* p) { XG::HeapFree(p); }

    unsigned char HasFlag(unsigned int flag) const { return static_cast<unsigned char>(m_flags10 & flag); }
    __forceinline void Clear() {
        m_flags10 = 0;
        m_rate14 = 1.0f;
        m_start18 = 0;
        m_end1c = 0;
        m_length20 = 0;
        m_time24 = 0;
        m_share28 = 0.0f;
        m_bone2c = -1;
        m_isEffectDue30 = 0;
    }

    Mob* m_mob08;
    unsigned int m_flags10;  // Flags
    float m_rate14;       // GUESS: name, not read here
    int m_start18;        // 16.16 frames of the action between which it repeats
    int m_end1c;
    int m_length20;       // 16.16 frames until it is fully charged
    int m_time24;         // 16.16 frames it has been charged for
    float m_share28;      // m_time24 / m_length20
    int m_bone2c;         // where the effect is shown, -1 for the fighter itself
    int m_isEffectDue30;  // the effect of a charge was not shown yet

protected:
    __forceinline MobCharge(Mob* mob, int) : m_mob08(mob) { Clear(); }  // for the derived class
};
static_assert(sizeof(MobCharge) == 0x38, "MobCharge size");

// The same for a charge that ends in another command: Mob +0x9f8.
// RTTI XG::Game::Battle::MobCancelCharge (vtable 0x140f6dba0).
class MobCancelCharge : public MobCharge {
public:
    explicit MobCancelCharge(Mob* mob);          // 0x140105760
    virtual void Update(int ticks) override;      // 0x140105840
    virtual void Finish(int completed) override;  // 0x140105bf0, picks the command
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
