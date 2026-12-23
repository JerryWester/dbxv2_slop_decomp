#pragma once

namespace XG {
namespace Game {
namespace Lobby {

class CProcBase {
public:
    CProcBase();           // 0x1404115a0
    virtual ~CProcBase();  // 0x1404115c0
    void sub_1404115d0();  // GUESS: implementation external; advances counters/timer, then calls slot 1
    void Reset();          // 0x140411690: zeroes the counters at +0x0c and +0x1c
    unsigned char m_pad08[0x20];
};

template <class T>
class CProc : public CProcBase {
public:
    typedef void (T::*ProcFunc)();

    CProc() { SetProc(nullptr); }
    virtual ~CProc() {}
    // 0x1403bc430: calls the member function pointer stored at +0x28/+0x30.
    virtual void vf01();

    void SetProc(ProcFunc func) {
        m_func = func;
        Reset();
    }

    ProcFunc m_func;  // +0x28 (24-byte unknown-inheritance PMF under CRTP; total 0x40)
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
