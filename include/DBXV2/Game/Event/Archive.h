#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Common/ScrFade.h"
#include "Game/Event/IPhase.h"
#include "Game/Menu/OggyBase.h"
#include "Job/Functor.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Menu {

class OsqSound;

// The background picture of the archive (OSQ_BG). Constructor and destructor
// names from the RTTI of its neighbours, the other names are guesses.
class OsqArchiveBack {
public:
    OsqArchiveBack();   // 0x140633320
    ~OsqArchiveBack();  // 0x140633350

    void Create();                          // 0x140633570
    int IsCreated();                        // 0x140633680
    void Release();                         // 0x140633690
    void Draw(Eva::EmDrawContext* context);  // 0x1406336f0
    void Request();                         // 0x140633720
    void Update(float delta);               // 0x1406337f0
    int IsLoaded();                         // 0x14050eee0

    void* m_unk00[7];
};

// The list of the online scenarios. GUESS: all method names.
class OnlineScenario {
public:
    enum Decision { DECISION_NONE, DECISION_START };

    OnlineScenario();   // 0x14062e5e0
    ~OnlineScenario();  // 0x14062e710

    void Request();                  // 0x140630250
    void Release();                  // 0x1406302e0
    int IsClosed();                  // 0x140630400
    void Func630420();               // 0x140630420
    void Func630440();               // 0x140630440
    void SetSound(OsqSound* sound);  // 0x140631390
    void Open(int index);            // 0x140631510
    int GetDecision();               // folded: 0x1405f2c60
    int GetSelected();               // folded: 0x1401c9940
    int IsLoaded();                  // folded: 0x1403bdbb0
    OggyBase* GetUi() { return reinterpret_cast<OggyBase*>(m_ui); }

    void* m_unk0000[10];
    unsigned char m_ui[0x47b0];  // +0x50 the movie of the list
};

// The menu of one scenario with its demos. GUESS: all method names.
class OsqArchiveMenu {
public:
    OsqArchiveMenu();   // 0x140633830
    ~OsqArchiveMenu();  // 0x140633a50

    void Draw(Eva::EmDrawContext* context);  // 0x140633dc0
    void Request();                          // 0x140633e20
    void Release();                          // 0x140633e80
    const void* GetDemo();                   // 0x140633fd0
    void Open();                             // 0x140635620
    void Update(float delta);                // 0x140635790
    int IsLoaded();                          // folded: 0x140092950
    int IsFinished();                        // folded: 0x1400b9190
    int IsDecided();                         // folded: 0x1402df4a0
    int GetDemoSetting();                    // folded: 0x1402b3150

    void* m_unk000[0x44];
};

// Sound banks and music of the archive. GUESS: all method names.
class OsqSound {
public:
    OsqSound();   // 0x14063ae60
    ~OsqSound();  // 0x14063ae80

    void SetVolume(int index);  // 0x14063af00
    void StopBgm(int time);     // 0x14063af70
    void Create();              // 0x14063af90
    int IsLoaded();             // 0x14063aff0
    void Request();             // 0x14063b040
    void Release();             // 0x14063b0a0
    int IsStopped();            // 0x14063b110
    void PlayBgm(int index);    // 0x14063b130

    void* m_unk00[4];
};

}  // namespace Menu

namespace Common {

// Runs one demo scene for a menu; owns the CmnDemoPlayer. GUESS: all names.
class DemoLauncher {
public:
    DemoLauncher();   // 0x1402b8670
    ~DemoLauncher();  // 0x1402b8790

    void Release();              // 0x1402b8820
    int IsReturned();            // 0x1402b8920
    int IsPrepared();            // 0x1402b8970
    int IsActive();              // 0x1402b8990
    int IsFadedOut();            // 0x1402b89b0
    void Play();                 // 0x1402b89e0
    void Prepare();              // 0x1402b8a70
    void SetSetting(int value);  // 0x1402b8c30
    int Start(const void* demo, float fade_out, float fade_in);  // 0x1402b8ca0
    void Finish();               // 0x1402b8e00
    void Update();               // 0x1402b8e30

    void* m_unk00[0xd];
};

}  // namespace Common

namespace Event {

// Phase of the archive in which the demos of the online scenarios can be
// watched again (vtables 0x140fd82b8 and 0x140fd82f0). GUESS: member and method
// names.
class Archive : public IPhase, public Common::Procedure::Single<Archive>, public Job::Helper {
public:
    // Event factory (referenced from the creator table at 0x140fd9140).
    static IPhase* Create(int mode);

    Archive() {
        m_finished = 0;
        m_next_phase = -1;
        m_selected = -1;
        m_unk74 = -1;
        m_title_shown = 0;
        m_fade.Reset();
    }
    virtual ~Archive();     // 0x14038a510: not written
    virtual void Start();   // 0x14038b660: uses the save system, not written
    virtual void Update();
    virtual int IsFinished();  // folded: 0x14010f430
    virtual void Finish();
    virtual int GetNextPhase();

private:
    // Remembers the draw priority of the screen fade while the phase changes it.
    struct FadePriority {
        void Reset() {
            m_changed = 0;
            m_sub_scene = 0x2b;
            m_user = 0;
        }

        void Restore() {
            if (m_changed != 0) {
                Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
                fade->SetSubScene(m_sub_scene);
                fade->SetPriorityUser(m_user);
                Reset();
            }
        }

        int m_changed;
        int m_sub_scene;
        int m_user;
    };

    void DrawJob(Job::HandlePrefix* job);  // 0x14038a950

    void StateSelect();        // 0x14038ab30
    void StateReturn();        // 0x14038ac40
    void StateStartDemo();     // 0x14038ad00
    void StateRestart();       // 0x14038aef0
    void StateDemoMenu();      // 0x14038af90
    void StatePlay();          // 0x14038b050
    void StateFadeIn();        // 0x14038b0d0
    void StateLeave();         // 0x14038b1a0
    void StateFadeOut();       // 0x14038b2c0
    void StateLoad();          // 0x14038b330
    void StateStartQuest();    // 0x14038b440: uses the save system, not written
    void StateEnd();           // folded: 0x14020ef00

    int m_finished;                    // +0x0068
    int m_next_phase;                  // +0x006c -1: not decided
    int m_selected;                    // +0x0070 the scenario that was started
    int m_unk74;                       // +0x0074
    Menu::OsqArchiveBack m_back;       // +0x0078
    Menu::OnlineScenario m_scenario;   // +0x00b0
    Menu::OsqArchiveMenu m_menu;       // +0x48b0
    Menu::OsqSound m_sound;            // +0x4ad0
    int m_title_shown;                 // +0x4af0
    Common::DemoLauncher m_demo;       // +0x4af8
    FadePriority m_fade;               // +0x4b60
};
static_assert(sizeof(Archive) == 0x4b70, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
