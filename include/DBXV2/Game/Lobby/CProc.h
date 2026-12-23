#pragma once

namespace XG {
namespace Game {
namespace Lobby {

// RTTI XG::Game::Lobby::CProcBase, vtable 0x14108c620. Counts the frames of a
// step. Method and member names are GUESSES.
class CProcBase {
public:
    CProcBase();           // 0x1404115a0
    virtual ~CProcBase();  // 0x1404115c0, deleting 0x140411630
    virtual void vf01() = 0;

    void sub_1404115d0();       // 0x1404115d0 counts the frame, then calls slot 1
    void Reset();               // 0x140411690
    unsigned int GetCount() const;  // 0x140043140 (folded)
    void sub_1404116a0(int state);  // 0x1404116a0 sets +0x14 and clears its counter and time

protected:
    unsigned int m_prevCount;       // +0x08
    unsigned int m_count;           // +0x0c frames since the last Reset
    int m_unk10;                    // +0x10
    int m_state;                    // +0x14
    unsigned int m_prevStateCount;  // +0x18
    unsigned int m_stateCount;      // +0x1c frames in the state
    float m_stateTime;              // +0x20
    float m_delta;                  // +0x24 the last frame, added to the time on the next
};
static_assert(sizeof(CProcBase) == 0x28, "CProcBase size");

template <class T>
class CProc : public CProcBase {
public:
    typedef void (T::*ProcFunc)();

    CProc() { SetProc(nullptr); }
    virtual ~CProc() {}
    // 0x1403bc430: calls the member function pointer stored at +0x28/+0x30.
    virtual void vf01() override;

    void SetProc(ProcFunc func) {
        m_func = func;
        Reset();
    }

    ProcFunc m_func;  // +0x28 (24-byte unknown-inheritance PMF under CRTP; total 0x40)
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
