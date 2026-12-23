#pragma once
#include "Job/Helper.h"
#include "XG/Singleton.h"

namespace XG { namespace Game { namespace Common {
// Plays a demo scene. RTTI names Singleton<CmnDemoPlayer> and Job::Helper as
// the parents; vtable 0x140fa3f70. Only what the menus use; the bodies are
// unread and the comments describe the use by the callers.
class CmnDemoPlayer : public Singleton<CmnDemoPlayer>, public Job::Helper {
public:
    CmnDemoPlayer();                                              // 0x1402afda0
    virtual ~CmnDemoPlayer();                                     // ??_G 0x1402b0060
    void sub_1402b0440();                                         // after the end, before the object is deleted
    void sub_1402b06c0(const char* name, int arg2, int arg3);     // first call, with the name of the demo
    int sub_1402b0fb0();                                          // GUESS: whether the demo has ended
    int sub_1402b0fc0();                                          // GUESS: whether the demo is playing
    void sub_1402b0fd0();                                         // GUESS: starts to play
    int sub_1401d0e60();                                          // GUESS: whether the demo is loaded; folded

private:
    unsigned char m_unknown20[0x5e8 - 0x20];
};
static_assert(sizeof(CmnDemoPlayer) == 0x5e8, "allocation size");
} } }
