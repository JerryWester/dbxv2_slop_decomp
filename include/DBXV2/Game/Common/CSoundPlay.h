#pragma once

namespace XG { namespace Game { namespace Common {

// Caller view only: System shutdown obtains this pointer from Singleton storage
// at 0x141568200 and calls Stop (0x1402d59d0). Layout, bases, construction and
// destruction have not been recovered; this declaration makes no size claim.
class CSoundPlay {
public:
    void Stop();  // GUESS name; receiver only
};

}}}
