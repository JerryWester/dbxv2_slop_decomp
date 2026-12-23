#pragma once
#include "Job/Helper.h"

namespace XG { namespace Game {
namespace Demo { struct FileHeader; }
namespace Common {
class IChara;
struct CharaResourceBase;
struct CharaResourceParam;
struct DemoActorOwnedView;

// Demo actor; RTTI proves Job::Helper at +8, table 0x140fa4060.
// Player's factory allocates the complete 0xc0 bytes. The functions that choose
// and load the character (0x1402b2d20, 0x1402b2f10, 0x1402b3070, 0x1402b3320)
// remain external and unread.
class CmnDemoActor : public Job::Helper {
public:
    explicit CmnDemoActor(int slot);                 // 0x1402b2c00
    virtual ~CmnDemoActor() { sub_1402b3170(); }      // ??_G 0x1402b2cd0
    void sub_1402b3170();                            // release
    // C721: observed (entry, float) arguments, body unread. The current
    // factory only forwards; its return contract has not been recovered.
    void sub_1402b2f10(int entry, float value);
    // Called by CmnDemoPlayer; body unread.
    void sub_1402b3070(int slot, int chara, float value);
    // GUESS: the names of the methods from here on.
    IChara* GetChara();                                // 0x1402b3140, null until it is loaded
    int IsLoaded();                                    // 0x1402b3150, folded
    void SetUnknown64();                               // 0x1402b3160
    // Starts a motion at m_startFrame58; the game does not use the last argument.
    void PlayMotion(int motion, int id, float frame);  // 0x1402b3250
    void Update(float elapsed);                        // 0x1402b3280
    void sub_1401c0c00(const Demo::FileHeader* file);  // folded setter

private:
    typedef void (CmnDemoActor::*JobCallback)(Job::HandlePrefix* job);

    Job::HandlePrefix* RegisterJob(int section, JobCallback callback, void* owner);  // 0x1402b2f80
    void JobWaitLoad(Job::HandlePrefix* job);          // 0x1402b3490
    void SetMotionFiles(const CharaResourceParam* param);  // 0x1402b35e0

    int m_slot20;
    IChara* m_chara28;
    CharaResourceBase* m_resource30;
    int m_unknown38;
    int m_unknown3c;
    void* m_unknown40;
    int m_ownership48;                              // 1: borrowed chara/resource
    void* m_unknown50;
    float m_startFrame58;                            // GUESS
    int m_avatar5c;
    int m_isLoaded60;
    int m_unknown64;
    DemoActorOwnedView* m_owned68[10];
    void* m_unknownb8;
};
static_assert(sizeof(CmnDemoActor) == 0xc0, "factory allocation");
} } }
