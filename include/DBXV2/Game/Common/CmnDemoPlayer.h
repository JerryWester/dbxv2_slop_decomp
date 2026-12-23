#pragma once
#include <string>
#include <vector>
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/SceneResourceManager.h"
#include "Job/Helper.h"
#include "XG/Singleton.h"

namespace XG { namespace Game { namespace Common {
class CmnDemoActor;
struct DemoOwnedView;
struct DemoSceneView;
struct DemoReleaseView;

// Demo playback owner; RTTI gives Singleton<CmnDemoPlayer> and Job::Helper.
// The complete 0x5e8 allocation is known. Boot/loading, draw callbacks and
// the concrete types behind the owned pointer views remain unrecovered.
class CmnDemoPlayer : public Singleton<CmnDemoPlayer>, public Job::Helper {
public:
    CmnDemoPlayer();                                              // 0x1402afda0
    virtual ~CmnDemoPlayer() { sub_1402b0440(); }                                     // ??_G 0x1402b0060
    void sub_1402b0440();                                         // release
    void sub_1402b06c0(const char* name, int arg2, int arg3);        // boot; unread
    int sub_1402b0fb0();                                          // demo-ended query
    int sub_1402b0fc0();                                          // demo-playing query
    void sub_1402b0fd0();                                         // start
    void sub_1402b1060(unsigned int slot, int entry, float value);  // factory; forwarded return contract unrecovered
    void sub_1402b1180();                                         // stop
    int sub_1401d0e60();                                          // loaded; folded, unread
    int GetState() const { return m_state554; }

private:
    typedef void (CmnDemoPlayer::*JobCallback)(Job::HandlePrefix*);
    Job::HandlePrefix* RegisterJob(int section, JobCallback callback, void* owner); // 0x1402b0130
    void sub_1402b2a00(Job::HandlePrefix* job);                     // callback identity only; unread

    CmnDemoActor* m_actors20[32];             // owned; factory proves the concrete Actor allocation
    DemoOwnedView* m_owned120;
    Battle::CharacterFileTable m_files128;    // constructed for two files
    SceneResourceManager m_resources148;
    int m_loaded550;
    int m_state554;
    void* m_unknown558;
    int m_unknown560;
    int m_unknown564;
    int m_unknown568;
    int m_unknown56c;
    int m_unknown570;
    DemoSceneView* m_scene578;
    std::string m_name580;
    Job::HandlePrefix* m_job5a0;
    void* m_unknown5a8;
    void* m_unknown5b0;
    void* m_unknown5b8;
    void* m_unknown5c0;
    DemoReleaseView* m_release5c8;
    std::vector<DemoOwnedView*>* m_owned5d0;
    DemoOwnedView* m_owned5d8;
    unsigned int m_flags5e0;
};
static_assert(sizeof(CmnDemoPlayer) == 0x5e8, "allocation size");
} } }
