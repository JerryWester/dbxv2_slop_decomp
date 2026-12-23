#pragma once
#include "Job/Helper.h"

namespace XG { namespace Game { namespace Common {
class IChara;
struct CharaUnk30;
struct DemoActorOwnedView;

// Demo actor; RTTI proves Job::Helper at +8, table 0x140fa4060.
// Player's factory allocates the complete 0xc0 bytes. Loading and jobs
// beyond this lifecycle slice remain external and unread.
class CmnDemoActor : public Job::Helper {
public:
    explicit CmnDemoActor(int slot);                 // 0x1402b2c00
    virtual ~CmnDemoActor() { sub_1402b3170(); }      // ??_G 0x1402b2cd0
    void sub_1402b3170();                            // release
    // C721: observed (entry, float) arguments, body unread. The current
    // factory only forwards; its return contract has not been recovered.
    void sub_1402b2f10(int entry, float value);

private:
    int m_slot20;
    IChara* m_chara28;
    CharaUnk30* m_resource30;
    int m_unknown38;
    int m_unknown3c;
    void* m_unknown40;
    int m_ownership48;                              // 1: borrowed chara/resource
    void* m_unknown50;
    int m_unknown58;
    int m_avatar5c;
    void* m_unknown60;
    DemoActorOwnedView* m_owned68[10];
    void* m_unknownb8;
};
static_assert(sizeof(CmnDemoActor) == 0xc0, "factory allocation");
} } }
