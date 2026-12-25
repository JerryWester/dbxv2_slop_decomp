#pragma once
#include <string>
#include <vector>
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/SceneResourceManager.h"
#include "Job/Helper.h"
#include "XG/Singleton.h"

namespace XG {
class SingletonObjList;
namespace Eva {
class EmCamera;
class EmDrawContext;
}
namespace Game {
namespace Demo {
struct FileHeader;
}
namespace Menu {
class LoadNormal;
}
namespace Common {
class CmnDemoActor;
class CmnDemoRender;
class GrassActionResourceLoader;
class IChara;

// Demo playback owner; RTTI gives Singleton<CmnDemoPlayer> and Job::Helper.
// It loads a cutscene file with its stage, characters and effects in three
// steps, each a job of its own, then hands the drawing of the scene to the
// callbacks below. GUESS: all names besides the class.
class CmnDemoPlayer : public Singleton<CmnDemoPlayer>, public Job::Helper {
public:
    CmnDemoPlayer();                                              // 0x1402afda0
    virtual ~CmnDemoPlayer() { sub_1402b0440(); }                                     // ??_G 0x1402b0060
    void sub_1402b0440();                                         // release
    enum LoadFlag {
        LOAD_CAMERA = 2,        // draws with a camera of its own after the end
        LOAD_SCREEN_1 = 4,      // shows a loading screen of the kind 1
        LOAD_EFFECTS = 8,       // waits for the common effects
        LOAD_SCREEN_2 = 0x10,   // or of the kind 2
    };
    // Starts to load data/demo/<name>.dem.
    void sub_1402b06c0(const char* name, int stage, int flags);
    int sub_1402b0fb0();                                          // demo-ended query
    int sub_1402b0fc0();                                          // demo-playing query
    void sub_1402b0fd0();                                         // start
    void sub_1402b1060(unsigned int slot, int entry, float value);  // factory; forwarded return contract unrecovered
    void sub_1402b1100(int value);                                // not read
    void sub_1402b1180();                                         // stop
    void sub_1402b1540(float elapsed);                            // update
    int sub_1401d0e60();                                          // loaded; folded, unread
    int GetState() const { return m_state554; }

private:
    typedef void (CmnDemoPlayer::*JobCallback)(Job::HandlePrefix*);
    Job::HandlePrefix* RegisterJob(int section, JobCallback callback, void* owner); // 0x1402b0130
    enum OwnedFlag {  // what sub_1402b0440 has to release
        OWNED_SCREEN_EFFECTS = 2,
        OWNED_SCENE_CTRL = 4,
        OWNED_EFFECTS = 8,
        OWNED_CAMERA = 0x10,
        OWNED_SOUND = 0x20,
    };
    enum { ACTOR_NUM = 32 };

    void JobDrawCharas(Job::HandlePrefix* job);     // 0x1402b0220
    void JobDrawStage(Job::HandlePrefix* job);      // 0x1402b0320
    void JobDrawStageLate(Job::HandlePrefix* job);  // 0x1402b1110
    void JobUpdateAfter(Job::HandlePrefix* job);    // 0x1402b1580 once the cutscene is over
    void JobLoadStage(Job::HandlePrefix* job);      // 0x1402b1700
    void JobLoadCharas(Job::HandlePrefix* job);     // 0x1402b1b00
    void JobSetup(Job::HandlePrefix* job);          // 0x1402b1fb0
    void JobWaitMovie(Job::HandlePrefix* job);      // 0x1402b2220
    void sub_1402b2a00(Job::HandlePrefix* job);     // the update while the cutscene plays

    static void SetupShadow(int arg);                            // 0x1402b0110
    static void DrawSubScene0(Eva::EmDrawContext* context);      // 0x1402b1420
    static void DrawSubScene1(Eva::EmDrawContext* context);      // 0x1402b1260
    static void DrawSubScene2(Eva::EmDrawContext* context);      // 0x1402b12d0
    static void DrawSubScene5(Eva::EmDrawContext* context);      // 0x1402b1370 edges of the characters
    static void DrawSubScene6(Eva::EmDrawContext* context);      // 0x1402b1400
    static void DrawSubScene7(Eva::EmDrawContext* context);      // 0x1402b1310
    static void DrawSubScene8(Eva::EmDrawContext* context);      // 0x1402b14c0
    static void DrawSubScene10(Eva::EmDrawContext* context);     // 0x1402b14a0
    static void DrawSubScene11(Eva::EmDrawContext* context);     // 0x1402b1520
    static void DrawSubScene13(Eva::EmDrawContext* context);     // 0x1402b11d0

    void DrawCharas(Eva::EmDrawContext* context);       // 0x1402b22c0
    int IsActorsReady();                                // 0x1402b2320
    void CopyPose(IChara* from, IChara* to);            // 0x1402b2370
    void DeleteLoadScreen();                            // 0x1402b2440
    void TakeOverDrawing();                             // 0x1402b2490
    int HasOwnScene();                                  // 0x1402b2880 the file brings all it shows
    void UpdateLoadScreen();                            // 0x1402b2990

    CmnDemoActor* m_actors20[ACTOR_NUM];      // owned
    CmnDemoRender* m_render120;
    Battle::CharacterFileTable m_files128;    // constructed for two files
    SceneResourceManager m_resources148;
    int m_loaded550;
    int m_state554;
    int m_flags558;                           // LoadFlag
    int m_stage55c;
    int m_player560;                          // number of the actor that shows the player's character
    int m_player564;                          // of the second one
    int m_partner568;                         // of the one that shows m_partnerId570
    int m_partner56c;                         // of the one that shows its other half (0x11 and 0x2d)
    int m_partnerId570;
    Menu::LoadNormal* m_load578;
    std::string m_name580;
    Job::HandlePrefix* m_job5a0;
    Job::HandlePrefix* m_drawCharasJob5a8;
    Job::HandlePrefix* m_drawStageLateJob5b0;
    Job::HandlePrefix* m_drawStageJob5b8;
    Demo::FileHeader* m_file5c0;
    Eva::EmCamera* m_camera5c8;
    SingletonObjList* m_singletons5d0;
    GrassActionResourceLoader* m_grass5d8;
    unsigned int m_flags5e0;                  // OwnedFlag
};
static_assert(sizeof(CmnDemoPlayer) == 0x5e8, "allocation size");
} } }
