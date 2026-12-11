#pragma once
#include "Job/Helper.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI 0x140f8a8b8: NetworkErrorManager with the nonpolymorphic Job::Helper
// base at +0x08 and Singleton<NetworkErrorManager> at +0x00 (Helper is listed
// first, so it is declared first). The vtable has only the deleting
// destructor; the constructor is called from 0x140151320. Size 0x68 (GUESS:
// rounded up from the last observed store at +0x60).
class NetworkErrorManager : public Job::Helper, public Singleton<NetworkErrorManager> {
public:
    NetworkErrorManager();

    int IsDisconnected();       // 0x1401fcc20
    int IsSessionClosed();      // 0x1401fcca0
    void Start();               // 0x1401fcfd0
    void Stop();                // 0x1401fd0e0

private:
    void Setup();                          // 0x1401fcae0, state 1
    int GetUserIdAt(unsigned int index);   // 0x1401fcb80
    void Check();                          // 0x1401fcce0, state 2
    void Update(Job::HandlePrefix* job);   // 0x1401fd0f0, job callback

    int m_state20;      // +0x20: 1 setup, 2 check, 3 disconnected, 4 done
    // +0x24..+0x58: GUESS per-slot error flags, set from bits 0..13 of the
    // network manager's +0x64 mask in Setup.
    int m_flags24[14];
    int m_result5c;     // +0x5c: service slot 11 result when disconnected (initially 7)
    int m_done60;       // +0x60: set once the disconnect was reported
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
