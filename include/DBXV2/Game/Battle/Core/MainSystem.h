#pragma once
#include <cstddef>
#include <map>
#include <string.h>
#include <utility>
#include <vector>
#include "Eva/EmMath.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"

struct HitCheckBattleState;
struct HitCheckStage;

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Job {
class Helper;
struct HandlePrefix;
}
namespace Game {
namespace Common {
class GrassActionResourceLoader;
class IJobSectionCallback;
class SceneResourceManager;
}
namespace Sound {
class Handle;
}
namespace Battle {
class Mob;
struct CombiAnnounceNotification;
struct CombiDisconnectSnapshot;
struct CombiCombinationBody;
struct BcmEntry;
struct MobGrabPlan;
class MobCharacterFiles;
struct MobHitEntry;
class EventFriendShipResource;
class QTEControl;
namespace Core {

struct MainSystemList08 {
    ~MainSystemList08();  // sub_140046b10 (0x10B)
    void Clear();         // sub_140153b80
    unsigned char m_data[0x10];
};

class MainSystemListenerBase {
public:
    ~MainSystemListenerBase() { m_list.Clear(); }
    MainSystemList08 m_list;  // +0x00 (MainSystem +0x08)
};

struct MainSystemOwned28 {
    ~MainSystemOwned28();  // sub_140152a00
};

struct MainSystemSub58 {
    ~MainSystemSub58();  // sub_14001f580
    int Func0431E0();  // observed caller ABI,0x1400431e0
    float sub_14017aad0();
    void sub_14017ab00(float value);
    void sub_14017ab10(float value);
    unsigned char m_data[0x08];
};

struct MainSystemSub37B8 {
    ~MainSystemSub37B8();  // sub_140170a10
    unsigned char m_data[0x08];
};

struct MainSystemSlot3978 {
    ~MainSystemSlot3978();  // sub_1400edaa0 (0x10B)
    unsigned __int64 m_data[2];
};

struct MainSystemSub3BD8 {
    ~MainSystemSub3BD8();  // sub_1402db6a0
    unsigned char m_data[0x08];
};

struct MainSystemSub4B40 {
    ~MainSystemSub4B40();  // sub_1400bfc10
    void sub_140174710();
    unsigned char m_data[0x08];
};

struct MainSystemSub4C80 {
    ~MainSystemSub4C80();  // sub_14017abf0
    int sub_14017ac10();
    void sub_14017b370();
    unsigned char m_data[0x08];
};

struct MainSystemSub4D78 {
    ~MainSystemSub4D78();  // sub_14014fb40
    void sub_14014fdc0();
    int sub_14014fb80(int player);               // waits for a grab (GUESS)
    void sub_14014fce0(const MobGrabPlan* plan);  // starts the grab
    void sub_14014ffc0(const MobGrabPlan* plan, int player);  // asks for it
    unsigned char m_data[0x08];
};

struct MainSystemSub4DC8 {
    ~MainSystemSub4DC8();  // sub_14014bb60
    void Reset();  // 0x14014d720
    void Func14C130(const CombiAnnounceNotification* data);  // observed caller ABI
    int Func14C7C0(int value, CombiDisconnectSnapshot* snapshot, int player);
    void Func14CD10(const CombiDisconnectSnapshot* snapshot, CombiCombinationBody* body);
    // Observed NeSystemCombination caller ABIs; meanings unknown.
    int Func14C9F0(CombiDisconnectSnapshot* snapshot, int player);
    void Func14CEF0(const CombiCombinationBody* body, CombiDisconnectSnapshot* snapshot);
    void Func14D480(CombiDisconnectSnapshot* snapshot);
    int sub_14014d140(Mob* mob);
    int sub_14014d1a0(Mob* mob, Mob* attacker);
    void sub_14014e840(int index, const CombiDisconnectSnapshot* snapshot, int player);
    void sub_14014e980(int index, const CombiDisconnectSnapshot* snapshot, int player);
    int sub_14014edf0(CombiDisconnectSnapshot* out, const CombiDisconnectSnapshot* running, Mob* mob, Mob* attacker, const MobHitEntry* entry);
    int sub_14014f2c0(CombiDisconnectSnapshot* out, Mob* mob, Mob* attacker, const BcmEntry* command, int slot, const MobHitEntry* entry,
                      int breaks);
    unsigned char m_data[0x08];
};

struct MainSystemSubCBA0 {
    ~MainSystemSubCBA0();  // sub_1400edbd0
    unsigned char m_data[0x08];
};

struct MainSystemSubCBD8 {
    ~MainSystemSubCBD8();  // sub_140171450
    unsigned char m_data[0x08];
};

struct MainSystemSubD5E0 {
    ~MainSystemSubD5E0();  // sub_1401a09d0
    void sub_1401a1cc0();
    void sub_1401a1f10(const void* session);
    void sub_1401a2d20();
    void sub_1401a2e50(float dt);
    unsigned char m_data[0x08];
};

struct MainSystemSubF3B8 {
    ~MainSystemSubF3B8();  // sub_14019e500
    unsigned char m_data[0x08];
};

class MainSystem;
struct IMainSystemStage;
struct MainSystemHud;
struct MainSystemInput;
struct MainSystemPause;
struct MainSystemPortraits;
struct MainSystemCharaImage;
struct MainSystemResultManager;
struct MainSystemSub3BB0;
struct MainSystemSub4A60;
struct MainSystemSub4AC0;
struct MainSystemSubD538;
struct MainSystemSubD540;
struct MainSystemSubD548;
struct MainSystemSubD550;
struct MainSystemControl;
struct MainSystemMobFiles;
struct MainSystemMobParam;

struct MainSystemSub4EF0 {
    void sub_14016e320();
    void sub_14016e750(int side, float time);
    int IsUsed(int side);                    // 0x14016e6c0
    void sub_14016e7e0(int arg, Mob* mob);  // 0x14016e7e0
    unsigned char m_data[0x08];
};

// The jobs of the battle: what each fighter does in a frame, how it is drawn, and how the rest is drawn.
struct MainSystemJobs {
    Job::HandlePrefix* m_players000[14][32];   // the second half draws
    Job::HandlePrefix* m_commone00[8];
};
static_assert(sizeof(MainSystemJobs) == 0xe40, "MainSystemJobs size");

// Things that are deleted at the end of the frame.
template <class T>
struct MainSystemLeft {
    ~MainSystemLeft() {
        if (m_data00) XG::HeapFree(m_data00);
    }
    void Grow(unsigned int capacity) {
        T** data = new (nullptr, capacity, nullptr) T*[capacity];
        m_capacity08 = capacity;
        m_count0c = m_count0c < capacity ? m_count0c : capacity;
        memcpy(data, m_data00, m_count0c * sizeof(T*));
        XG::HeapFree(m_data00);
        m_data00 = data;
    }
    void Add(T* const& object) {
        T* const value = object;
        if (m_count0c == m_capacity08) Grow(m_capacity08 * 2);
        m_data00[m_count0c] = value;
        ++m_count0c;
    }
    T** m_data00;
    unsigned int m_capacity08;
    unsigned int m_count0c;
};

// Where a fighter who takes the place of another looks. GUESS: names.
struct MainSystemReplace {
    Mob* m_mob00;
    void* m_body08;            // the place is relative to this one
    int m_index10;
    int m_kind14;
    int m_locator18;
    unsigned char m_pad1c[4];
    Eva::EmVector m_pos20;
    float m_pitch30;
    unsigned char m_pad34[0x0c];
};
static_assert(sizeof(MainSystemReplace) == 0x40, "MainSystemReplace size");

// What a player brings into the battle.
struct MainSystemPlayer {
    void Clear();              // 0x140092430

    int m_chara00;             // -1: nobody
    int m_costume04;
    int m_value08;
    int m_value0c;
    int m_partSet10;           // -1: none
    int m_control14;           // who controls it: 1 this machine, 3 another one (GUESS)
    int m_side18;
    unsigned char m_flags1c;   // bit 0: no file to load (GUESS)
    unsigned char m_pad1d[0x03];
    int m_level20;
    // Attribute points of a created fighter (GUESS: names from the stats they raise).
    short m_healthPoints24;
    short m_kiPoints26;
    short m_basicPoints28;
    short m_strikePoints2a;
    short m_kiBlastPoints2c;
    short m_staminaPoints2e;
    int m_bodyPartSet30;       // picks the base values with chara and costume
    union {
        short m_skills34[9];   // by skill slot
        struct {
            short m_pad34[8];
            short m_skillSet44;
        };
    };
    unsigned char m_pad46[0x12];
    int m_values58[9];
    int m_values7c[9];
    int m_valuesa0[5];
    int m_valueb4;            // super soul, -1: from the files (GUESS)
    int m_valueb8;
    unsigned char m_padbc[0x04];
    int m_valuec0;
    int m_customSpecc4;       // row of the CharaCustomSpec, negative for none
    int m_valuec8;
    int m_skincc;
    unsigned char m_padd0[0x1c];
    int m_valueec;             // given to the files while time can stand still
    int m_valuef0;
    unsigned char m_padf4[0x04];
    int m_valuesf8[2][14];
    int m_values168[2][14];
    short m_preset1d8;
    unsigned char m_pad1da[0x16];
};
static_assert(sizeof(MainSystemPlayer) == 0x1f0, "MainSystemPlayer size");

// How the battle is set up. GUESS: names.
struct MainSystemForm {
    void Clear() {
        m_chara00 = -1;
        m_costume04 = -1;
        m_skills08 = -1;
        m_value0c = 0;
        m_value10 = 0;
        m_each14 = 0;
    }

    int m_chara00;             // -1: none
    int m_costume04;
    int m_skills08;            // set of skills (GUESS)
    int m_value0c;             // the skill has flag 0x20000000
    int m_value10;             // the skill has flag 0x40000000
    int m_each14;              // each form has its own parts (GUESS)
};
struct MainSystemSession {
    void Clear();             // 0x140092370
    int GetLocalIndex();      // 0x140092050
    int Func092800();         // 0x140092800
    int Func0928D0();         // 0x1400928d0
    int IsPlaying();          // 0x1400928f0
    int IsTtl();              // 0x140092940
    int IsTimeStopMode();     // 0x140092950

    unsigned char m_pad00[0x04];
    int m_mode04;             // 1: versus with places on the stage (GUESS)
    float m_time08;
    int m_kind0c;
    unsigned char m_pad10[0x04];
    int m_value14;
    int m_value18;
    unsigned char m_pad1c[0x10];
    int m_split2c;            // two players on one screen
    int m_online30;
    int m_value34;
    int m_value38;
    unsigned char m_pad3c[0x04];
    int m_value40;
    int m_value44;
    int m_value48;
    int m_value4c;
    int m_value50;
    int m_noPoints54;         // attribute points do not count (GUESS)
    int m_value58;            // equipment does not count (GUESS)
    unsigned char m_pad5c[0x08];
    MainSystemPlayer m_players64[14];
    int m_local1b84;          // player of this machine (GUESS)
    unsigned char m_pad1b88[0x14];
};
static_assert(sizeof(MainSystemSession) == 0x1b9c, "MainSystemSession size");

// Object of a stage that takes part in a tag, at +0xd140 (GUESS).
struct MainSystemObject {
    virtual void vf00();
    virtual void vf01(void* owner, int arg);
    unsigned char m_pad08[0x3c0];
    void* m_owner3c8;
};
class MainSystem : public MainSystemListenerBase, public XG::Singleton<MainSystem> {
public:
    virtual ~MainSystem();
    int IsGbbMode();  // caller ABI, ICF 0x140086cb0 (also StyleBattleSystem)
    int Func155E40();                   // whether the event is a demo
    int Func156120(Mob* mob);           // whether time stands still for a fighter
    int Func156360();                   // the mode of TTL
    int Func156210(int local, int target);  // whether two can be partners
    int sub_140156480(int index, int other);  // of the same side
    int sub_140155dd0();
    std::vector<int> GetPlayerOrder();        // sub_140155060
    void UpdateMobs(Job::HandlePrefix* job);  // 0x14015db50 (GUESS: name)
    void UpdateHits();                        // 0x14015de20 (GUESS: name)
    int IsMoving(Mob* mob);

    // GUESS: all names below.
    int CountVf62();                          // 0x140154c60
    int GetValueD128();                       // 0x140154cc0
    int GetValueD12C();                       // 0x140154cd0
    int GetValueD564();                       // 0x140154ce0
    Mob* GetScreenMob(int screen);            // 0x140154cf0
    void CheckSides(int* first, int* second);  // 0x140154f10
    int FindForm(int player);                 // 0x140154f80
    int GetSide(int player);                  // 0x140155020
    int GetMode();                            // 0x140155050
    Mob* FindHolder(Mob* mob);                // 0x1401553b0
    int StartForm(int kind);                  // 0x140155400
    void Init(void* world, void* arg, const MainSystemSession* session);  // 0x140155570
    void StopBgm(int cue, int bank);          // 0x140155ce0
    int IsOnlineVersus();                     // 0x140155d50
    int GetValueC4();                         // 0x140155d90
    int IsFlag17();                           // 0x140155e60
    int IsOnline();                           // 0x140155e70
    int IsTutorial();                         // 0x140155e80
    int IsPauseLocked();                      // 0x140155ec0
    int IsMenuShown();                        // 0x140155f30
    int Func155F70();                         // 0x140155f70
    int IsSplitScreen();                      // 0x140155f80
    int IsDuel();                             // 0x140155f90
    int IsForm(int index, int player);        // 0x140156050
    int IsStopped();                          // 0x140156180
    int GetValueC0();                         // 0x140156190
    int GetValueB0();                         // 0x140156200
    int GetValueD524();                       // 0x1401562d0
    int IsPaused();                           // 0x140156310
    int GetValueD55C();                       // 0x140156340
    int IsRoomAlone();                        // 0x140156370
    int IsRoomMode();                         // 0x140156380
    int IsRoomCount(int count);               // 0x1401563c0
    int IsLocalAlly(int index);               // 0x140156450
    int GetValueB4();                         // 0x1401564f0
    int GetValueBC();                         // 0x140156500
    int Func156510();                         // 0x140156510
    int HasResult();                          // 0x140156550
    int IsVersusMode();                       // 0x140156590
    void SetReplace(int a, int b, int c);     // 0x1401565a0
    void ReleasePause();                      // 0x1401565c0
    void UpdatePause();                       // 0x140156620
    int PlayBgm(int bank, int cue, int mode);  // 0x140156880
    void StartBgm(int list, int stop, int mode);  // 0x1401569c0
    void UpdateEffects(Job::HandlePrefix* job);  // 0x140156bc0
    void UpdateStage(Job::HandlePrefix* job);    // 0x140156c30
    void ShowNotice(int a, int b, int c);     // 0x140156ca0
    void SetSession(const MainSystemSession* session);  // 0x140156cf0
    void EndMoving(Mob* mob);                 // 0x140156d30
    void StartMoving(Mob* mob, float time);   // 0x140156db0
    void AddHeldDamage(Mob* mob, float damage);  // 0x140156e50
    void RequestReplace(int index);           // 0x140156ee0
    void ClearFlag17();                       // 0x140156f90
    void ClearValueD564();                    // 0x140156fa0
    void Restart(int clearStats);             // 0x140156fb0
    void EndMobs();                           // 0x1401571d0
    void Finish(int leave);                   // 0x140157270
    void ClearCommands();                     // 0x140157490
    void ResetBattle(std::vector<void (Mob::*)()> calls);  // 0x140157500
    void ResetRound();                        // 0x140157770
    void StartLoad();                         // 0x1401578e0
    void Retry();                             // 0x140157a70
    void Reload();                            // 0x140157b50
    void SetDrawJobsActive(int active);       // 0x140157ba0
    void SetFlag17();                         // 0x140157c50
    void SetPlayerValue58(int player, int slot, int value);  // 0x140157c60
    void SetPlayerValue7C(int player, int slot, int value);  // 0x140157c90
    void SetFlag13Off(int on);                // 0x140157cc0
    void SetFlag20Off(int on);                // 0x140157ce0
    void SetFlag14Off(int on);                // 0x140157d00
    void SetValueD528(int value);             // 0x140157d20
    void SetValueD524(int value);             // 0x140157d30
    void SetValueD128(int value);             // 0x140157d40
    void SetValueD12C(int value);             // 0x140157d50
    void SetValueD564(int value);             // 0x140157d60
    void SetReady(int player);                // 0x140157d70
    void SetSide(int player, int side);       // 0x140157d90
    void ShowSkill(int side, int skill, int arg);  // 0x140157dc0
    void SetDivided(int divided);             // 0x140157f70
    void SetObject(int slot, MainSystemObject* object);  // 0x140157fc0
    void SetPlayerValueF8(int player, int kind, int other, int value);   // 0x140158040
    void SetPlayerValue168(int player, int kind, int other, int value);  // 0x140158080
    void SetValueD55C(int value);             // 0x1401580c0
    void SetValueC8(int value);               // 0x1401580d0
    void SetFlagD558Off(int on);              // 0x1401580e0
    void UpdatePads();                        // 0x1401580f0
    Mob* ShowResult();                        // 0x140158370
    void SendMobs();                          // 0x1401584e0

    void JobLoadReplace(Job::HandlePrefix* job);  // 0x140158ad0
    void JobUpdate(Job::HandlePrefix* job);         // 0x1401667b0
    void JobInit(Job::HandlePrefix* job);         // 0x140166fd0
    void ShowBattleMob(Mob* mob);             // 0x1401535c0
    void SetPad(void* inputs, int screen, int pad);  // 0x140153880
    void MuteBgm();                           // 0x140153930
    int GetAverageLevel();                    // 0x140153980
    void ClearObject(int slot);               // 0x140153ac0
    void ClearObjects();                      // 0x140153ae0
    void HideSide(int side);                  // 0x140153cd0
    void AddMob(const int* slot, int arg);    // 0x140153d60
    void CloseMenus();                        // 0x140153e00
    void RemoveMob(int index);                // 0x140153e60
    void Release();                           // 0x140154140
    int GetPlayerLevel(int player);           // 0x1401549c0
    void FadeOutBgm(int time);                // 0x140158580
    int DrawPortraits();                      // 0x1401585e0
    static void OnReset();                    // 0x140158920
    void JobStageStart(Job::HandlePrefix* job);// 0x14015aac0
    void JobStageMove(Job::HandlePrefix* job);// 0x14015ab50
    void JobStageStopped(Job::HandlePrefix* job);// 0x14015ac00
    void DeleteLeft(Job::HandlePrefix* job);  // 0x14015ad60
    void CheckPads(char other);               // 0x14015ae50
    void InitDraw();                          // 0x14015bd10
    int CanThink(Mob* mob);                   // 0x14015bf90
    int IsPadState(int pad, int connected);   // 0x14015c030
    void JobRestart(Job::HandlePrefix* job);  // 0x14015c0c0
    void AddJobs();                           // 0x14015c180
    void AddMobJobs(int index);               // 0x14015c2c0
    void AddDrawJobs();                       // 0x14015c810
    void AddUpdateJobs();                     // 0x14015ca40
    void SwapPads(int first, int second);     // 0x14015d020
    void JobStop(Job::HandlePrefix* job);     // 0x14015d420
    void JobPostRender(Job::HandlePrefix* job);// 0x14015d560
    void JobAfterControl(Job::HandlePrefix* job);// 0x14015d580
    void JobStart(Job::HandlePrefix* job);    // 0x14015d630
    void JobPreRender(Job::HandlePrefix* job);// 0x14015d710
    void JobPreRenderStage(Job::HandlePrefix* job);// 0x14015da70
    void JobThinkStart(Job::HandlePrefix* job);// 0x14015daf0
    void JobFrame(Job::HandlePrefix* job);    // 0x14015e2f0
    void UpdateGuide();                       // 0x140163430
    void JobQte(Job::HandlePrefix* job);      // 0x1401635e0
    void JobHits(Job::HandlePrefix* job);     // 0x140163650
    static void DrawScene(Eva::EmDrawContext* context);// 0x1401636c0
    void JobDrawHud(Job::HandlePrefix* job);  // 0x1401637f0
    void JobDrawHudBack(Job::HandlePrefix* job);// 0x140163af0
    void JobDrawMob(Job::HandlePrefix* job);  // 0x140163be0
    void JobDrawMob2(Job::HandlePrefix* job); // 0x140163cc0
    void JobDrawMob1(Job::HandlePrefix* job); // 0x140163d50
    void JobDrawMob7(Job::HandlePrefix* job); // 0x140163de0
    void JobDrawMob20(Job::HandlePrefix* job);// 0x140163e70
    void JobDrawMob22(Job::HandlePrefix* job);// 0x140163f00
    void JobDrawMob21(Job::HandlePrefix* job);// 0x140163f90
    void JobDrawMob3(Job::HandlePrefix* job); // 0x140164020
    void JobDrawPause(Job::HandlePrefix* job);// 0x1401640b0
    void JobDrawStage(Job::HandlePrefix* job);// 0x1401641e0
    static void DrawStageShadow(Eva::EmDrawContext* context);// 0x140164480
    static void DrawShadows(Eva::EmDrawContext* context);// 0x1401644a0
    static void DrawStageLate(Eva::EmDrawContext* context);// 0x140164550
    static void DrawEffects(Eva::EmDrawContext* context);// 0x1401645f0
    static void DrawStageLast(Eva::EmDrawContext* context);// 0x140164650
    void ForgetMobs();                        // 0x1401646c0
    void JobThinkEnd(Job::HandlePrefix* job); // 0x140165280
    void UpdateWatching();                    // 0x1401652e0
    void JobEvent(Job::HandlePrefix* job);    // 0x1401656f0
    void JobCamera(Job::HandlePrefix* job);   // 0x140165730
    void JobMove(Job::HandlePrefix* job);     // 0x140165a30
    void JobAfterPose(Job::HandlePrefix* job);// 0x140165b70
    void JobPose(Job::HandlePrefix* job);     // 0x140165bd0
    void JobGrabs(Job::HandlePrefix* job);    // 0x140165c40
    void JobAfterMove(Job::HandlePrefix* job);// 0x140165d10
    void JobControl(Job::HandlePrefix* job);  // 0x140165d80
    void JobStats(Job::HandlePrefix* job);    // 0x140165e20
    void JobHud(Job::HandlePrefix* job);      // 0x140165e40
    void JobDb(Job::HandlePrefix* job);       // 0x140166020
    void JobInput(Job::HandlePrefix* job);   // 0x140166060
    void JobScene(Job::HandlePrefix* job);    // 0x140166530
    void JobStageOpen(Job::HandlePrefix* job);// 0x1401666c0
    void JobStageFrame(Job::HandlePrefix* job);// 0x140166720
    void JobEnd(Job::HandlePrefix* job);      // 0x140166f10
    void JobSync(Job::HandlePrefix* job);     // 0x140167630
    void JobSyncWait(Job::HandlePrefix* job); // 0x140167700
    void JobSyncEnd(Job::HandlePrefix* job);  // 0x140167870
    void JobSyncFail(Job::HandlePrefix* job); // 0x140167b70
    void JobInitWait(Job::HandlePrefix* job); // 0x140167f40
    int LoadPlayer(int index, const MainSystemPlayer* player);  // 0x140169d10
    void ChangeBody(int from, int to);        // 0x140158de0
    void Job167990(Job::HandlePrefix* job);   // 0x140167990
    void Job167CE0(Job::HandlePrefix* job);   // 0x140167ce0
    void Job1680F0(Job::HandlePrefix* job);   // 0x1401680f0
    void JobLoadPlayer(Job::HandlePrefix* job);  // 0x14016d900
    void StartBattle();                       // 0x14015b110
    void OnBattleCreateChar(const MainSystemMobParam* param, int arg);  // 0x140159cf0
    void Job1685B0(Job::HandlePrefix* job);   // 0x1401685b0
    void Job1689A0(Job::HandlePrefix* job);   // 0x1401689a0
    MobCharacterFiles* GetFiles(unsigned int index, int kind);
    void CreateMob(const MainSystemMobParam& param);
    void GetFightingPlayers(int& left, int& right);
    void KeepSkins();
    int LeaveLoading();                       // 0x14016be90
    void LoadFiles(int index, const MainSystemPlayer* player);  // 0x14016c060
    void ForgetFiles(int index, int kind);    // 0x14016bcf0
    void LoadForms(int index, MainSystemPlayer* player);  // 0x14016c5f0
    void Job167AA0(Job::HandlePrefix* job);   // 0x140167aa0
    void Job168400(Job::HandlePrefix* job);   // 0x140168400
    void Job1693F0(Job::HandlePrefix* job);   // 0x1401693f0
    void Job16BEE0(Job::HandlePrefix* job);   // 0x14016bee0
    int IsLoaded(int index);                  // 0x140169cf0
    // The jobs that change the stage, in their order (Core/StageChange.cpp).
    void JobStageBegin(Job::HandlePrefix* job);    // 0x14016b5f0
    void JobStageWait(Job::HandlePrefix* job);     // 0x14016b510
    void JobStageRelease(Job::HandlePrefix* job);  // 0x14016a340
    void JobStageSelect(Job::HandlePrefix* job);   // 0x14016a9c0
    void JobStageRequest(Job::HandlePrefix* job);  // 0x14016b720
    void JobStageLoad(Job::HandlePrefix* job);     // 0x14016b8c0
    void JobStageCreate(Job::HandlePrefix* job);   // 0x14016b0f0
    void JobStageSend(Job::HandlePrefix* job);     // 0x14016a770
    void JobStageSync(Job::HandlePrefix* job);     // 0x14016a880
    void JobStageQuest(Job::HandlePrefix* job);    // 0x14016abb0
    void JobStageMobs(Job::HandlePrefix* job);     // 0x14016acd0
    void JobStageFade(Job::HandlePrefix* job);     // 0x14016adf0
    void JobStageSetUp(Job::HandlePrefix* job);    // 0x14016aa90
    void JobStageEnd(Job::HandlePrefix* job);      // 0x14016af70
    void Job16CFA0(Job::HandlePrefix* job);        // 0x14016cfa0, runs while the stage changes
    void Job16CFD0(Job::HandlePrefix* job);        // 0x14016cfd0, runs while the stage changes
    void sub_14016bc90();
    int IsEveryoneLoaded() {
        for (int i = 0; i < 14; ++i) {
            if (GetLoading(i) != 2) return 0;
        }
        return 1;
    }
    int GetLoading(unsigned __int64 index) { return index <= 13 ? m_loading6ec4[index] : 0; }
    void ShowEveryone();
    Mob* GetPauseMob();                       // 0x14015d0c0
    void EndSsp();                        // 0x140164830
    int IsPauseBlocked();                     // 0x1401650a0
    Job::Helper* GetJobs() { return reinterpret_cast<Job::Helper*>(reinterpret_cast<unsigned char*>(this) + 8); }
    int GetLocalKind();
    int IsWatching();
    int GetSideInline(unsigned int player);
    void ReleaseBgmHandle();
    void ResetFloor();
    void CheckSidesInline(int* first, int* second);
    void WatchOnly(int index);
    int GetAverageLevelInline();
    int IsSameSide(int index, int other);
    void ClearObjectInline(int slot);
    int IsRunning();
    Mob* GetLocalMobInline() { return m_players3a58[m_session7c.GetLocalIndex()]; }
    int GetLocalKindInline();
    Mob* GetMob(int index) {
        if (static_cast<unsigned int>(index) >= 14) return nullptr;
        return m_players3a58[index];
    }
    Mob* GetLocalMob() { return GetMob(m_session7c.GetLocalIndex()); }
    // Moves of the enemies and the damage that waits for the next frame.
    void ClearHeldDamage() { memset(m_heldDamage4b08, 0, sizeof(m_heldDamage4b08)); }
    void* GetLocalContext7C() { return reinterpret_cast<unsigned char*>(this) + 0x7c; }

    // Bounded lookup observed in network-event callers; name is descriptive.
    Mob* GetPlayer(unsigned int index) {
        return index < 14 ? m_players3a58[index] : nullptr;
    }
    Mob* GetPlayer(char index) {
        return static_cast<unsigned char>(index) < 14 ? m_players3a58[index] : nullptr;
    }
    Mob* GetPlayer(unsigned char index) {
        return index < 14 ? m_players3a58[index] : nullptr;
    }

    unsigned char m_pad18[0x08];       // +0x18..+0x1f
    int m_ready20;                     // +0x20
    union {
        unsigned int m_flags24;        // +0x24
        struct {
            unsigned int m_stopped0 : 1;
            unsigned int m_restart1 : 1;
            unsigned int m_pad2 : 4;
            unsigned int m_running6 : 1;
            unsigned int m_pad7 : 6;
            unsigned int m_bit13 : 1;
            unsigned int m_pad14 : 18;
        } m_bits24;
    };
    MainSystemOwned28* m_owned28;      // +0x28
    XG::Monitor m_monitor;             // +0x30..+0x57
    MainSystemSub58 m_sub58;           // +0x58
    unsigned char m_pad60[0x1c];       // +0x60..+0x7b
    MainSystemSession m_session7c;     // +0x7c
    MainSystemSession m_first1c18;     // +0x1c18, the setup the battle began with
    unsigned char m_pad37b4[0x04];     // +0x37b4
    MainSystemSub37B8 m_sub37b8;       // +0x37b8
    unsigned char m_pad37c0[0x1b8];    // +0x37c0..+0x3977
    MainSystemSlot3978 m_slots[14];    // +0x3978..+0x3a57
    Mob* m_players3a58[14];           // +0x3a58..+0x3ac7, borrowed player table
    Mob* m_watched3ac8;                // +0x3ac8
    MainSystemInput* m_inputs3ad0[14];  // +0x3ad0
    MainSystemControl* m_controls3b40[14];  // +0x3b40, the computer players (GUESS)
    MainSystemSub3BB0* m_object3bb0;                // +0x3bb0
    const void* m_files3bb8[4];        // +0x3bb8, checked files of the table below
    MainSystemSub3BD8 m_sub3bd8;       // +0x3bd8
    unsigned char m_pad3be0[0x18];     // +0x3be0..+0x3bf7
    MainSystemJobs m_jobs3bf8;         // +0x3bf8
    MainSystemLeft<Mob> m_left4a38;    // +0x4a38
    MainSystemLeft<MainSystemMobFiles> m_leftFiles4a48;  // +0x4a48
    MainSystemHud* m_hud4a58;          // +0x4a58
    MainSystemSub4A60* m_object4a60;   // +0x4a60
    ::HitCheckStage* m_stage4a68;      // +0x4a68
    void* m_db4a70;                   // borrowed, unidentified DB action service
    unsigned char m_pad4a78[0x08];     // +0x4a78
    ::HitCheckBattleState* m_state4a80;  // +0x4a80
    MainSystemResultManager* m_result4a88;       // +0x4a88
    MainSystemPause* m_pause4a90;      // +0x4a90
    Common::SceneResourceManager* m_resources4a98;  // +0x4a98
    unsigned int m_envSlot4aa0;        // +0x4aa0
    unsigned char m_pad4aa4[0x04];     // +0x4aa4
    Common::GrassActionResourceLoader* m_grass4aa8;  // +0x4aa8
    MainSystemCharaImage* m_charaImage4ab0;  // +0x4ab0
    MainSystemPortraits* m_portraits4ab8;  // +0x4ab8
    MainSystemSub4AC0* m_object4ac0;   // +0x4ac0
    int m_camera4ac8;                  // +0x4ac8, camera the battle began with (GUESS)
    int m_pauseWanted4acc;             // +0x4acc
    int m_bgmBank4ad0;                 // +0x4ad0
    int m_bgmCue4ad4;                  // +0x4ad4
    int m_nextBank4ad8;                // +0x4ad8
    int m_nextCue4adc;                 // +0x4adc
    float m_bgmVolume4ae0;             // +0x4ae0
    unsigned char m_pad4ae4[0x04];     // +0x4ae4
    Sound::Handle* m_bgm4ae8;          // +0x4ae8
    float m_movingTime4af0;            // +0x4af0
    unsigned char m_pad4af4[0x04];     // +0x4af4
    Mob* m_moving4af8;                 // +0x4af8, moves while the others stand still (GUESS: name)
    union {                            // +0x4b00
        unsigned __int64 m_movingMask4b00;
        struct {
            unsigned int m_moving4b00;     // the same by player slot
            int m_value4b04;
        };
    };
    float m_heldDamage4b08[14];        // +0x4b08, damage done to each fighter during the last frame (GUESS: name)
    MainSystemSub4B40 m_sub4b40;       // +0x4b40
    unsigned char m_pad4b48[0x138];    // +0x4b48..+0x4c7f
    MainSystemSub4C80 m_sub4c80;       // +0x4c80
    unsigned char m_pad4c88[0xf0];     // +0x4c88..+0x4d77
    MainSystemSub4D78 m_sub4d78;       // +0x4d78
    unsigned char m_pad4d80[0x48];     // +0x4d80..+0x4dc7
    MainSystemSub4DC8 m_sub4dc8;       // +0x4dc8
    unsigned char m_pad4dd0[0x120];    // +0x4dd0..+0x4eef
    MainSystemSub4EF0 m_sub4ef0;       // +0x4ef0
    unsigned char m_pad4ef8[0x4c];     // +0x4ef8..+0x4f43
    int m_loadIndices4f44[14];         // +0x4f44, given to the jobs that load the fighters
    MainSystemForm m_forms4f7c[14][3];  // +0x4f7c, what the awoken skill turns a fighter into
    int m_loadOwners536c[14];          // +0x536c (GUESS: name)
    MainSystemPlayer m_loadPlayers53a4[14];  // +0x53a4, fighters that are being loaded
    int m_loading6ec4[14];             // +0x6ec4, 1 once it began
    unsigned char m_pad6efc[0x04];     // +0x6efc
    void* m_world6f00;                 // +0x6f00
    void* m_arg6f08;                   // +0x6f08
    Common::IJobSectionCallback* m_callback6f10;  // +0x6f10
    Common::IJobSectionCallback* m_callback6f18;  // +0x6f18
    int m_stage6f20;                  // +0x6f20, corroborated by StyleBattleSystem
    unsigned char m_pad6f24[0x04];    // +0x6f24
    int m_value6f28;                  // +0x6f28
    int m_loading6f2c;                // +0x6f2c
    int m_changeKind6f30;             // +0x6f30, why the stage changes; 4: through a gate
    unsigned char m_pad6f34[0x04];    // +0x6f34
    MainSystemSub58 m_sub6f38;         // +0x6f38
    unsigned char m_pad6f40[0x5c60];   // +0x6f40..+0xcb9f
    MainSystemSubCBA0 m_subcba0;       // +0xcba0
    unsigned char m_padcba8[0x10];     // +0xcba8..+0xcbb7
    unsigned __int64 m_changeTimecbb8;       // +0xcbb8, how long the stage change took
    Job::HandlePrefix* m_changeJobcbc0;      // +0xcbc0
    Job::HandlePrefix* m_changeJobcbc8;      // +0xcbc8
    int m_watchModecbd0;               // +0xcbd0, for someone who only watches
    unsigned int m_watchFramescbd4;    // +0xcbd4
    MainSystemSubCBD8 m_subcbd8;       // +0xcbd8
    unsigned char m_padcbe0[0x538];    // +0xcbe0..+0xd117
    std::map<std::pair<int, int>, unsigned int> m_mapd118;  // +0xd118..+0xd127, frames since the attacks of two fighters met
    int m_valued128;                   // +0xd128
    int m_valued12c;                   // +0xd12c, player shown in the result
    int m_valued130;                   // +0xd130
    unsigned char m_padd134[0x04];     // +0xd134
    void* m_valued138;                 // +0xd138
    MainSystemObject* m_objectsd140[8];  // +0xd140
    Mob* m_pauseMobd180;               // +0xd180, whose player paused
    int m_pauseScreend188;             // +0xd188
    unsigned char m_padd18c[0x04];     // +0xd18c
    MainSystemReplace m_replacesd190[14];  // +0xd190
    int m_replacingd510;               // +0xd510
    int m_requestd514[4];              // +0xd514
    int m_valued524;                   // +0xd524
    int m_valued528;                   // +0xd528
    int m_valuesd52c[3];               // +0xd52c
    MainSystemSubD538* m_objectd538;   // +0xd538
    MainSystemSubD540* m_objectd540;   // +0xd540
    MainSystemSubD548* m_objectd548;   // +0xd548
    MainSystemSubD550* m_objectd550;   // +0xd550
    int m_valued558;                   // +0xd558
    int m_valued55c;                   // +0xd55c
    int m_valued560;                   // +0xd560
    int m_valued564;                   // +0xd564
    int m_drawJobsd568;                // +0xd568
    int m_readyd56c[14];               // +0xd56c
    int m_kindsd5a4[14];               // +0xd5a4, shown by the HUD part at 0x1ba70 (GUESS)
    unsigned char m_padd5dc[0x04];     // +0xd5dc
    MainSystemSubD5E0 m_subd5e0;       // +0xd5e0
    unsigned char m_padd5e8[0x1dd0];   // +0xd5e8..+0xf3b7
    MainSystemSubF3B8 m_subf3b8;       // +0xf3b8
    unsigned char m_padf3c0[0x38];     // +0xf3c0..+0xf3f7
    EventFriendShipResource* m_friendshipf3f8;  // +0xf3f8
    QTEControl* m_qtef400;             // +0xf400
};
static_assert(offsetof(MainSystem, m_sub37b8) == 0x37b8, "MainSystem layout");
static_assert(offsetof(MainSystem, m_left4a38) == 0x4a38, "MainSystem layout");
static_assert(offsetof(MainSystem, m_bgm4ae8) == 0x4ae8, "MainSystem layout");
static_assert(offsetof(MainSystem, m_sub6f38) == 0x6f38, "MainSystem layout");
static_assert(offsetof(MainSystem, m_requestd514) == 0xd514, "MainSystem layout");
static_assert(offsetof(MainSystem, m_subd5e0) == 0xd5e0, "MainSystem layout");
static_assert(offsetof(MainSystem, m_qtef400) == 0xf400, "MainSystem layout");

}  // namespace Core
}  // namespace Battle
}  // namespace Game
}  // namespace XG
