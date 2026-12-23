#include "Game/Battle/Core/MainSystem.h"
#include "Eva/EmMath.h"
#include "Game/Common/Message/TextDrawManager.h"  // before windows.h, which defines "interface"
#include "Game/Battle/BattleUtil.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/CameraSsp.h"
#include "Game/Battle/CombinationManager.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Core/BtlStats.h"
#include "Game/Battle/EventFriendShipResource.h"
#include "Game/Battle/FpfOperator.h"
#include "Game/Battle/Hit.h"
#include "Game/Battle/HitCheck.h"
#include "Game/Battle/HudCockpit.h"
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobCharacterFiles.h"
#include "Game/Battle/MobSkillSeal.h"
#include "Game/Battle/MobSound.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Battle/NeDbState.h"
#include "Game/Battle/NeSystemCamera.h"
#include "Game/Battle/NeSystemLock.h"
#include "Game/Battle/NetworkErrorManager.h"
#include "Game/Battle/QTEControl.h"
#include "Game/Battle/PhotoArtEvent.h"
#include "Game/Battle/SceneCtrl.h"
#include "Game/Battle/Shot/Manager.h"
#include "Game/Battle/StageTalkEvent.h"
#include "Game/Battle/TrainingEvent.h"
#include "Game/Common/CSoundPlay.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GrassActionResourceLoader.h"
#include "Game/Common/AvatarDataManager.h"
#include "Game/Common/Chara.h"
#include "Game/Common/AttachResource.h"
#include "Game/Common/ModelPartResource.h"
#include "Game/Common/InputMgr.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SceneResourceManager.h"
#include "Game/Common/ScrFade.h"
#include "Game/Quest/QuestPlayerInfomation.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include "Game/Sprite/System.h"
#include "Job/Functor.h"
#include "Job/Helper.h"
#include "XG/Heap.h"
#include "ao/Account.h"
#include "ao/System.h"
#include "render_pass_x64/XG/SingletonObj.h"
#include <algorithm>
#include "Afx/IFramework.h"
#include "Drv/Drv.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/PortraitManager.h"
#include "Game/Common/System/RenderSettings.h"
#include "MassPtcl/MassiveParticlesInterface.h"
#include "PostFx/PostFxInterface.h"
#include "PostFx/PostFxState.h"

// The game passes methods of a fighter together with an adjustment of the object.
// This comes after Mob.h, where Mob has one base class.
struct MobBattleSys {
    XG::Game::Battle::MobCharacterFiles* GetFormFiles(int index, int form);  // 0x1400e2f20
};

namespace XG {
namespace Game {
namespace Battle {
class __multiple_inheritance Mob;
struct CombinationBattle {
    Mob* GetLocalMob();                        // 0x14014d100
};
}  // namespace Battle
}  // namespace Game
}  // namespace XG

// Views of what the frame update reads.
struct MainSystemVfxParam {
    MainSystemVfxParam()
        : m_effectId00(0), m_owner08(nullptr), m_pos10(XG::Eva::EmMathConst::vW), m_dir20(XG::Eva::EmMathConst::vY), m_rot30(XG::Eva::EmMathConst::vW),
          m_scale40(XG::Eva::EmMathConst::vOne), m_value50(0), m_value54(0.0f), m_value58(0), m_value5c(0), m_value60(0), m_value64(-1), m_value68(0) {
        XG::Eva::EmVector zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        zero.w = 0.0f;
        m_value70 = zero;
    }
    int m_effectId00;
    void* m_owner08;
    XG::Eva::EmVector m_pos10;
    XG::Eva::EmVector m_dir20;
    XG::Eva::EmVector m_rot30;
    XG::Eva::EmVector m_scale40;
    int m_value50;
    float m_value54;
    unsigned short m_value58;
    unsigned int m_value5c;
    unsigned int m_value60;
    int m_value64;
    int m_value68;
    XG::Eva::EmVector m_value70;
};
struct MainSystemVfx {
    void nt_effects_and_vfx_140965080(const MainSystemVfxParam* param, int arg3, int arg4, int arg5, int arg6, int arg7);
};
extern MainSystemVfx* dat_141568368;
struct MainSystemPhysics {
    void sub_14026a990(int object, const void* hit);  // something of the stage is hit
};
extern MainSystemPhysics* dat_1415827e8;
// Two functions with the same code, folded into 0x1400bc8e0: one for each of the modes 1 and 2 of a fighter.
void sub_1400bc8e0(XG::Game::Battle::Mob* mob);
void sub_1400bc8e0_mode2(XG::Game::Battle::Mob* mob);
int sub_140092950(const void* session);

namespace XG {
namespace Game {
namespace Battle {
namespace Core {

extern int g_141580ca4;

// Whether time goes on for a fighter.
__forceinline int MainSystem::IsMoving(Mob* mob) {
    return m_moving4af8 == mob || (m_moving4b00 & (1u << mob->m_index44)) != 0 || (!mob->GetFpfValue() && (m_flags24 & 0x100) == 0);
}

MainSystem::~MainSystem() {
    g_141580ca4 = 0;
    m_flags24 &= ~2u;
    Release();
    if (m_owned28 != nullptr) {
        delete m_owned28;
        m_owned28 = nullptr;
    }
}

// A frame of the fighters: they move, the hits are settled, then they are drawn up for the next frame.
void MainSystem::UpdateMobs(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1) != 0) {
        return;
    }
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] != nullptr) {
            m_players3a58[i]->Func0C1BC0();
        }
    }
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] != nullptr) {
            m_players3a58[i]->vf55();
        }
    }
    ForgetMobs();
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] != nullptr && m_heldDamage4b08[i] > 0.0f) {
            m_players3a58[i]->Damage(m_heldDamage4b08[i], 0.0f, 1, 1, 0, 0);
        }
        if (m_players3a58[i] != nullptr) {
            int mode = m_players3a58[i]->m_mode40;
            if (mode == 1) {
                sub_1400bc8e0(m_players3a58[i]);
            } else if (mode == 2) {
                sub_1400bc8e0_mode2(m_players3a58[i]);
            }
        }
    }
    std::memset(m_heldDamage4b08, 0, sizeof(m_heldDamage4b08));
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] != nullptr && IsMoving(m_players3a58[i])) {
            m_players3a58[i]->vf36(Common::GetFrameDelta());
        }
    }
    UpdateHits();
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] != nullptr) {
            m_players3a58[i]->ResetSpeedScales();
        }
    }
    std::vector<int> order = GetPlayerOrder();
    for (unsigned int i = 0; i < order.size(); ++i) {
        Mob* mob = m_players3a58[order.at(i)];
        if (mob == nullptr) {
            continue;
        }
        if ((sub_140092950(GetLocalContext7C()) && mob->GetValue6560()) || IsMoving(mob)) {
            mob->vf59();
        }
    }
}

void MainSystem::UpdateHits() {
    Hit* hit = Hit::GetInstancePtr();
    HitCheck::Run();

    // The effect of two attacks that meet comes once in a few frames for each pair of fighters.
    std::map<std::pair<int, int>, unsigned int>::iterator it = m_mapd118.begin();
    std::map<std::pair<int, int>, unsigned int>::iterator end = m_mapd118.end();
    while (it != end) {
        ++it->second;
        if (it->second > 5) {
            m_mapd118.erase(it++);
        } else {
            ++it;
        }
    }
    MainSystemVfx* vfx = dat_141568368;
    int count = hit->GetResultCount(1);
    for (int i = 0; i < count; ++i) {
        const HitResultEntry* entry = &hit->GetResults(1)[i];
        if (entry->m_attackerLayer38 != HIT_LAYER_GUARD_PLAYER && entry->m_attackerLayer38 != HIT_LAYER_GUARD_ENEMY) {
            continue;
        }
        int first = entry->m_defender40->m_index44;
        int second = entry->m_attacker48->m_index44;
        if (first > second) {
            std::swap(first, second);
        }
        std::pair<int, int> key(first, second);
        std::map<std::pair<int, int>, unsigned int>::iterator met = m_mapd118.find(key);
        if (met != m_mapd118.end()) {
            continue;
        }
        m_mapd118.insert(std::make_pair(key, 0u));
        MainSystemVfxParam param;
        param.m_effectId00 = entry->m_unk8e > 900 ? 0x61 : 0x5f;  // a strong hit
        param.m_pos10 = entry->m_hitPos00;
        param.m_dir20 = entry->m_hitDir10;
        param.m_owner08 = &entry->m_attacker48->m_vfx9e0;
        vfx->nt_effects_and_vfx_140965080(&param, 0, -1, 0, -1, -1);
    }

    MainSystemPhysics* physics = dat_1415827e8;
    if (physics != nullptr) {
        int hits = hit->GetResultCount(0);
        for (int i = 0; i < hits; ++i) {
            const HitResultEntry* entry = &hit->GetResults(0)[i];
            if (entry->m_defenderLayer34 == HIT_LAYER_SHOT_ENEMY) {
                int object = static_cast<short>(entry->m_unkC2);
                if (entry->m_defender40 == nullptr && object >= 0) {
                    physics->sub_14026a990(object, entry);
                }
            }
        }
    }
    for (int i = 0; i < 14; ++i) {
        Mob* mob = GetPlayer(static_cast<unsigned int>(i));
        if (mob != nullptr) {
            mob->TryClash();
        }
    }
    for (int i = 0; i < 14; ++i) {
        Mob* mob = m_players3a58[i];
        if (mob != nullptr) {
            mob->m_clash2710 = 0;
            mob->m_clashIndex2714 = 0;
        }
    }
    hit->ClearResults();
}

// Views of the classes the battle works with. GUESS: all names.
struct MainSystemMode {
    unsigned char unk00[0x14];
    int m_mode14;  // 0: versus, 1: quest
};
extern MainSystemMode* g_14157f2b8;

struct MainSystemRoom {
    int GetMemberKind(int index);  // 0x140850620, 3: only watches
    int Func850B40(int arg);       // 0x140850b40
};
struct MainSystemSystem {
    MainSystemRoom* GetRoom();     // 0x140828ce0
};
extern MainSystemSystem* g_141568310;

struct MainSystemQuestPart {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual int vf18(int arg);
};
struct MainSystemQuestList {
    int GetCount();         // 0x1407e2eb0
    void* Get(int index);   // 0x1407e2e30
};
struct MainSystemQuestDemo {
    int Func771DD0();       // 0x140771dd0
};
class MainSystemQuest {
public:
    int IsDemoRunning();        // 0x140155da0
    void* GetListEntry(int index) {
        if (m_list960 && index >= 0 && index < m_list960->GetCount()) return m_list960->Get(index);
        return nullptr;
    }
    int Func1561A0(int arg);    // 0x1401561a0
    int IsPartKind3();          // 0x1401562e0
    int Func816F80();           // 0x140816f80
    static int Func816FF0();    // 0x140816ff0
    void Func810130();          // 0x140810130
    void Func810150();          // 0x140810150
    void Func8125C0(int slot, int arg);  // 0x1408125c0

    unsigned char unk000[0xa0];
    int m_typea0;
    unsigned char unk0a4[0xc8 - 0xa4];
    struct {
        int Is(int bit) const { return static_cast<int>(m_value >> bit) & 1; }
        unsigned __int64 m_value;
    } m_flagsc8;
    unsigned char unk0d0[0x3e4 - 0xd0];
    int m_mvp3e4;
    unsigned char unk3e8[0x468 - 0x3e8];
    const short* m_stages468;       // 16 of them, -1 for none (GUESS)
    unsigned char unk470[0x908 - 0x470];
    MainSystemQuestDemo* m_demo908;
    unsigned char unk910[0x918 - 0x910];
    struct FrameObjects* m_objects918;
    unsigned char unk920[0x930 - 0x920];
    struct FrameRoom* m_room930;
    struct FrameErode* m_erode938;
    unsigned char unk940[0x960 - 0x940];
    MainSystemQuestList* m_list960;
    unsigned char unk968[0x990 - 0x968];
    MainSystemQuestPart* m_part990;
    MainSystemQuestPart* m_part998;
    MainSystemQuestPart* m_part9a0;
    unsigned char unk9a8[0xa00 - 0x9a8];
    MainSystemQuestPart* m_partA00;
    struct FrameRules* m_rulesA08;
    struct FrameBosses* m_bossesA10;
};
extern MainSystemQuest* g_1415681b8;

struct MainSystemFormEntry {
    short m_chara00;
    short m_costume02;
    short m_preset04;
    short m_skill06;
    unsigned char unk08[8];
    unsigned char m_flags10;
    unsigned char unk11[3];
    signed char m_value14;
    signed char m_level15;
};
struct MainSystemFormFile {
    MainSystemFormEntry* Get(int index);  // 0x1402c54f0
    unsigned char unk00[6];
    short m_count06;
};
struct MainSystemSkill {
    unsigned char unk00[0x3a];
    short m_partSet3a;
    short m_count3c;
    unsigned char unk3e[2];
    short m_aura40;
    unsigned char unk42[4];
    short m_value46;
    unsigned char unk48[4];
    short m_value4c;
    unsigned char unk4e[0x0a];
    unsigned char m_flags58;
};
struct MainSystemBattleFiles {
    void* GetData(int index);  // 0x140113d60
};
extern MainSystemBattleFiles* g_141568238;
MainSystemSkill* sub_140262880(int kind, int id);
int sub_1402c5b70(int kind);
int sub_1402900c0(int chara);

struct MainSystemHud {
    void sub_1401b4240(int flags);
    void sub_1401b8430(int flags, int on);
    void sub_1401b86d0(int side, int arg, int time);
    void sub_1401b8e10(int flags, int on);
};
struct MainSystemHud19C30 {
    void sub_1401cd820();
};
struct MainSystemHud1BA70 {
    void sub_1401e0a00();
};
struct MainSystemPause {
    MainSystemPause();                         // 0x14016e970
    ~MainSystemPause();                        // 0x14016eb00
    void sub_14016ef20(float dt);
    void sub_14016f430(float dt, void* pad);
    unsigned char unk00[0x108];
};
struct MainSystemPortraits {
    MainSystemPortraits();                     // 0x140063ac0
    void sub_140064200(int index);
    void sub_140066ba0();
    void sub_140068160();
    void sub_140069820(int index, int skill);
    void sub_140069d00(int index, void* stats, void* avatar, int value);
    unsigned char unk00[0x58];
};
struct MainSystemSub4A60 {
    MainSystemSub4A60();                       // 0x1401eb000
    void sub_1401eb2d0();
    unsigned char unk00[0x18];
};
struct MainSystemSub4AC0 {
    MainSystemSub4AC0();                       // 0x140534480
    unsigned char unk00[0x180];
};
struct MainSystemSubD538 {
    MainSystemSubD538();                       // 0x1402631d0
    ~MainSystemSubD538();                      // 0x140263230
    unsigned char unk00[0x58];
};
struct MainSystemSub3BB0 {
    MainSystemSub3BB0();                       // 0x1401011e0
    void sub_1401013b0();
    unsigned char unk00[0x120];
};
struct MainSystemInput {
    void SetPad(int screen, int pad);          // 0x1401fbef0
    void SetConfig(int config, int player);    // 0x1401fbec0
    void sub_1401fb790(int a, int player, int c, void* d);
};
struct MainSystemStage {
    void sub_140267000(int arg);
    void sub_14026a020(float dt, int arg);
    void sub_14026aa20();
    void sub_14026acd0();
    int GetCount() const;                      // 0x1401131a0
    void sub_140268590(int arg);
    int sub_140269c50();
    void sub_14026b410();
    void sub_14026b420();
    void sub_14026b630(float dt);
};
struct MainSystemHit {
    void sub_140147890();
};
struct MainSystemSubCBD8View {
    void sub_140171540(float dt);
};
struct MainSystemStageB50 {
    void sub_140276cd0();
};
// Runs the missions of the fighters.
class MobMissionMng : public Singleton<MobMissionMng> {
public:
    MobMissionMng();                           // 0x140122370
    virtual ~MobMissionMng();
    static void* CreateMission();              // 0x140122450
    void SetMission(void* mission);            // 0x1401224f0
    void* m_mission08;
};
struct MainSystemEvent {
    MainSystemEvent();                         // 0x14017f670
    void sub_140181c20();
    unsigned char unk00[0x710];
};
struct MainSystemResultManager {
    MainSystemResultManager();                 // 0x140230eb0
    unsigned char unk00[0x538];
};
struct MainSystemCharaImage {
    MainSystemCharaImage();                    // 0x1402a0bd0
    unsigned char unk00[0x630];
};
struct MainSystemStats {
    void sub_140178130(int index);
    void sub_1401781f0(int index);
    void sub_1401782b0(int index, int value);
    void sub_140178370(int index);
    void sub_140178430(int index);
    void sub_1401784f0(int index);
    void sub_14017a2d0();
};
extern MainSystemStats* g_14157f0b8;
struct MainSystemEffects {
    void sub_1409639d0(int arg);
    void sub_1409642e0();
};
#define EFFECTS (reinterpret_cast<MainSystemEffects*>(dat_141568368))
struct MainSystemSkillView {
    struct Part {
        float m_time00;
        unsigned char unk04[0xec];
    };
    unsigned char unk000[0x50];
    Part m_parts050[3];
};
struct MainSystemHold {
    unsigned char unk00[0x20];
    Mob* m_mob20;
};
struct MainSystemMobView {
    unsigned char unk0000[0xa10];
    MainSystemHold m_holda10;
};
struct BattleEventView {
    int sub_1401826f0();
    unsigned char unk00[0x34];
    int m_kind34;
};
static inline int GetMobEventId(Mob* mob) { return *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(mob) + 0x2300); }
template <class T>
static inline const T& Max(const T& a, const T& b) { return a < b ? b : a; }
static inline int GetInputPad(Common::InputMgr* input, int screen) {
    return *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(input) + (screen ? 0x8e4 : 0x8d0));
}
struct MainSystemSkillService {
    void* sub_14086aa60(int kind);
};
extern MainSystemSkillService* g_141568308;
const float* sub_14085f180(void* file, int skill);
struct MainSystemNetwork {
    void* GetSystem();                         // 0x1401fd800
    void sub_1401fdfd0(int state);
};
struct MainSystemInvite {
    int GetCount() const;                      // 0x1401131a0
};
struct MainSystemOnline {
    virtual void v00();
    MainSystemInvite* GetInvite();             // 0x1400476b0
};
extern NeNetworkManager* g_14157f0b0;
struct MainSystemResetManager {
    int GetMode() const;                       // 0x1402da3a0
};
struct MainSystemAccount {
    int GetUserId() const;                     // 0x140043140
    int GetPadIndex() const;                   // 0x1400431a0
};
extern MainSystemAccount* g_1415681e0;
struct MainSystemAvatars {
    void* FindEntry(int index);                // 0x14027a330
};
extern MainSystemAvatars* g_141568240;
struct MainSystemSpec {
    void ResetOverride();                      // 0x1407e6410
};
struct MainSystemEventMob {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06(Mob* mob, MainSystemPlayer* setup);
    unsigned char unk08[0x38];
    MainSystemSpec m_spec40;
};
typedef int(__fastcall* MainSystemEventCall)(void*);
static inline int CallEvent(void* object, int slot) {
    return reinterpret_cast<MainSystemEventCall>((*reinterpret_cast<void***>(object))[slot])(object);
}
void* GetEventMob(Mob* mob);              // 0x1408147f0
void* GetEventCast(int id);               // 0x140814790
int sub_1402798f0(Mob* mob);
int IsQuestMode();                        // 0x140086cb0
int sub_140818ef0();
struct MainSystemNotices {
    void sub_140066030(int a, int b, int c);
};
MainSystemNotices* sub_140064940();
int sub_140857320(int kind, int list);
void sub_140857420(int kind, int list, int* bank, int* cue);
int sub_140857930(int screen);
int sub_140859240(int kind, int list);
extern char g_141580ca0;                  // the pads belong to the other player
extern std::vector<void*> g_141587a58;
void sub_140342aa0(void* object);

struct MainSystemOnlineServices {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual int v7();
};

// The material of the ground of a battle. GUESS: names of the members.
struct hkBaseObject {
    virtual ~hkBaseObject();                   // 0x140ab7dd0
};
struct hkReferencedObject : hkBaseObject {
    virtual ~hkReferencedObject() {}
    unsigned __int64 m_memSizeAndFlags08;
};
struct hkStringPtr {
    ~hkStringPtr();                            // 0x140ab94f0
    const char* m_text;
};
struct hknpMaterial : hkReferencedObject {
    hknpMaterial();                            // 0x140ca6ec0
    hkStringPtr m_name10;
    unsigned __int64 m_flags18;
    unsigned char m_type20;
    unsigned char unk21;
    unsigned short m_dynamicFriction22;        // half of a float
    unsigned short m_staticFriction24;
    unsigned short m_restitution26;
    unsigned __int64 unk28;
    unsigned __int64 unk30;
    unsigned __int64 unk38;
    unsigned __int64 unk40;
    unsigned __int64 unk48;
    unsigned __int64 unk50;
    unsigned __int64 unk58;
};
struct MainSystemMaterialId {
    MainSystemMaterialId() {}
    MainSystemMaterialId(const MainSystemMaterialId& other) : m_value(other.m_value) {}
    unsigned short m_value;
};
struct MainSystemWorld {
    MainSystemMaterialId AddMaterial(const char* name, const hknpMaterial& material);
};
struct MainSystemMovies {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();
    virtual void vf26();
    virtual void vf27();
    virtual void vf28();
    virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35();
    virtual void vf36(void* device);
    virtual void vf37(void* device);
};
MainSystemMovies* sub_140790710();
struct MainSystemPortraitFaces {
    void sub_14022f110();
};
extern MainSystemPortraitFaces* g_14157f978;
struct MainSystemFileTable {
    void sub_140294ab0();
};
extern MainSystemFileTable* g_141568318;
struct MainSystemSounds {
    void sub_140172870();
    void sub_1401728c0();
};
extern MainSystemSounds* g_14157fa70;

// Calls the parts of the battle that a frame updates between the jobs.
// RTTI: these two are in an unnamed namespace. They are not here, because the
// name of such a namespace depends on the folder of the repository.
class JobCallbackUpdateSys : public Common::IJobSectionCallback {
public:
    void Call() override;
};
class JobCallbackUpdatePhys : public Common::IJobSectionCallback {
public:
    void Call() override;
};

void JobCallbackUpdatePhys::Call() {
    MainSystem* battle = MainSystem::GetInstancePtr();
    if (!battle) return;
    if (!battle->sub_140155dd0() && (battle->m_flags24 & 1)) return;
    const float dt = Common::GetFrameDelta();
    if (dt > 0.0f) {
        if (battle->m_stage4a68) reinterpret_cast<MainSystemStage*>(battle->m_stage4a68)->sub_14026b630(dt);
        if (battle->m_flags24 & 0x100) return;
        MainSystemHit* hit = reinterpret_cast<MainSystemHit*>(Hit::GetInstancePtr());
        if (hit) hit->sub_140147890();
    }
}

void JobCallbackUpdateSys::Call() {
    MainSystem* battle = MainSystem::GetInstancePtr();
    if (!battle) return;
    MainSystemStage* stage = reinterpret_cast<MainSystemStage*>(battle->m_stage4a68);
    if (stage && stage->GetCount() && !stage->sub_140269c50()) {
        stage->sub_140268590(0);
        return;
    }
    if (!battle->sub_140155dd0() && (battle->m_flags24 & 1)) return;
    if (battle->m_flags24 & 0x100) return;
    const float dt = Common::GetFrameDelta();
    if (dt > 0.0f) {
        Hit* hit = Hit::GetInstancePtr();
        if (hit) {
            hit->ResolveOverlaps(dt);
            MainSystemSubCBD8View* part = reinterpret_cast<MainSystemSubCBD8View*>(reinterpret_cast<unsigned char*>(battle) + 0xcbd8);
            if (part) part->sub_140171540(dt);
        }
    }
}

__forceinline int MainSystem::GetLocalKind() {
    MainSystemRoom* room = g_141568310->GetRoom();
    return room->GetMemberKind(m_session7c.GetLocalIndex());
}

__forceinline int MainSystem::IsWatching() {
    return m_session7c.m_online30 && !m_session7c.IsPlaying() && GetLocalKind() == 3;
}

int MainSystem::CountVf62() {
    int count = 0;
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] && m_players3a58[i]->vf62()) ++count;
    }
    return count;
}

int MainSystem::GetValueD128() { return m_valued128; }
int MainSystem::GetValueD12C() { return m_valued12c; }
int MainSystem::GetValueD564() { return m_valued564; }

// Whom a screen shows: the player and an opponent, or two fighters for someone who only watches.
Mob* MainSystem::GetScreenMob(int screen) {
    if (static_cast<unsigned int>(screen) <= 1) {
        if (m_session7c.m_online30) {
            if (!m_session7c.IsPlaying() && GetLocalKind() == 3) {
                Mob* mobs[2] = {nullptr, nullptr};
                int count = 0;
                for (int i = 0; i < 14; ++i) {
                    Mob* mob = GetMob(i);
                    if (!mob || mob->IsFlag78Bit18()) continue;
                    mobs[count++] = m_players3a58[i];
                    if (count >= 2) break;
                }
                return mobs[screen];
            }
            const int local = m_session7c.GetLocalIndex();
            Mob* mobs[2] = {GetMob(local), nullptr};
            for (int i = 0; i < 14; ++i) {
                if (i == local) continue;
                Mob* mob = GetMob(i);
                if (!mob || mob == mobs[0] || mob->IsFlag78Bit18()) continue;
                mobs[1] = m_players3a58[i];
                break;
            }
            return mobs[screen];
        }
        const int local = m_session7c.GetLocalIndex();
        Mob* mobs[2] = {GetMob(local), nullptr};
        for (int i = 0; i < 14; ++i) {
            if (i == local) continue;
            Mob* mob = GetMob(i);
            if (!mob || mob == mobs[0]) continue;
            mobs[1] = m_players3a58[i];
            break;
        }
        return mobs[screen];
    }
    return nullptr;
}

// Finds the last member of each side.
void MainSystem::CheckSides(int* first, int* second) {
    if (!m_session7c.m_online30) return;
    MainSystemRoom* room = g_141568310->GetRoom();
    for (unsigned int i = 0; i < 14; ++i) {
        switch (room->GetMemberKind(i)) {
        case 1:
            *first = i;
            break;
        case 2:
            *second = i;
            break;
        }
    }
}

int MainSystem::FindForm(int player) {
    MainSystemFormFile* file = static_cast<MainSystemFormFile*>(g_141568238->GetData(9));
    if (!file) return 0;
    for (int i = 0; i < file->m_count06; ++i) {
        MainSystemFormEntry* entry = file->Get(i);
        if (!entry || !(entry->m_flags10 & 1)) continue;
        if (!IsForm(i, player)) continue;
        if (entry->m_value14 > -1) return entry->m_value14 + 1;
    }
    return 0;
}

__forceinline int MainSystem::GetSideInline(unsigned int player) {
    if (player < 14 && m_players3a58[player] && player <= 13) return m_session7c.m_players64[player].m_side18;
    return 0;
}

int MainSystem::GetSide(int player) {
    if (GetMob(player) && static_cast<unsigned int>(player) <= 13) return m_session7c.m_players64[player].m_side18;
    return 0;
}

int MainSystem::GetMode() { return g_14157f2b8->m_mode14; }

struct MainSystemShuffle {
    explicit MainSystemShuffle(Eva::EmRandom* random) : m_random(random) {}
    unsigned int operator()(unsigned int count) const { return static_cast<unsigned int>(m_random->GetFlt() * count); }
    Eva::EmRandom* m_random;
};

// The fighters in a random order that is the same for all players.
std::vector<int> MainSystem::GetPlayerOrder() {
    MonitorLock lock(m_monitor);
    int count = 0;
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i]) ++count;
    }
    std::vector<int> order(count);
    unsigned int next = 0;
    for (int i = 0; i < 14; ++i) {
        if (!m_players3a58[i]) continue;
        const int index = m_players3a58[i]->m_index44;
        order[next] = index;
        ++next;
    }
    Mob* local = GetLocalMob();
    if (local) {
        std::random_shuffle(order.begin(), order.end(), MainSystemShuffle(&local->m_rand090));
    }
    return order;
}

// The fighter who holds another.
Mob* MainSystem::FindHolder(Mob* mob) {
    for (unsigned int i = 0; i < 14; ++i) {
        Mob* other = GetMob(i);
        if (!other || other == mob) continue;
        MainSystemHold* hold = reinterpret_cast<MainSystemHold*>(reinterpret_cast<unsigned char*>(other) + 0xa10);
        if (hold && reinterpret_cast<MainSystemMobView*>(other)->m_holda10.m_mob20 == mob) return other;
    }
    return nullptr;
}

// Changes the player to a form the character has, at the end of a battle.
int MainSystem::StartForm(int kind) {
    MainSystemFormFile* file = static_cast<MainSystemFormFile*>(g_141568238->GetData(9));
    if (!file) return 0;
    const int local = m_session7c.GetLocalIndex();
    if (local < 0) return 0;
    MainSystemSkill* skill = sub_140262880(8, m_session7c.m_players64[local].m_skillSet44);
    if (!skill) return 0;
    for (int i = 0; i < file->m_count06; ++i) {
        MainSystemFormEntry* entry = file->Get(i);
        if (!entry) continue;
        if (entry->m_level15 <= -1 || entry->m_level15 >= skill->m_count3c) continue;
        if (kind == 0) {
            if (!(entry->m_flags10 & 4)) continue;
        } else if (kind == 1) {
            if (!(entry->m_flags10 & 2)) continue;
        }
        if (!IsForm(i, local)) continue;
        const int level = entry->m_level15;
        int partSet;
        int aura;
        int voice;
        if (skill->m_flags58 & 4) {
            partSet = -1;
            aura = skill->m_partSet3a + level;
            voice = level;
        } else if (skill->m_value46 >= 0) {
            partSet = -1;
            aura = skill->m_partSet3a;
            voice = level;
        } else {
            aura = skill->m_partSet3a + level;
            partSet = skill->m_aura40 + level;
            voice = 0;
        }
        m_players3a58[local]->StartForm(partSet, 1, aura, 0, voice, 0, 0.0f);
        return 1;
    }
    return 0;
}

__forceinline void MainSystem::ReleaseBgmHandle() {
    if (m_bgm4ae8) {
        Menu::sub_140363bf0(m_bgm4ae8);
        m_bgm4ae8 = nullptr;
    }
}

// Starts a battle, or starts it again with what is already there.
void MainSystem::Init(void* world, void* arg, const MainSystemSession* session) {
    if (m_ready20) return;
    m_world6f00 = world;
    m_arg6f08 = arg;
    hknpMaterial material;
    material.m_flags18 = 1;
    material.m_type20 = 0;
    material.m_dynamicFriction22 = 0x3f00;
    material.m_staticFriction24 = 0x3f00;
    material.m_restitution26 = 0;
    static_cast<MainSystemWorld*>(world)->AddMaterial("CommonChara", material);
    sub_140790710()->vf13();
    sub_140790710()->vf18();
    if (session) {
        memcpy(&m_session7c, session, sizeof(m_session7c));
        m_sub58.sub_14017ab00(m_session7c.m_time08);
        m_sub58.sub_14017ab10(0.0f);
        memcpy(&m_first1c18, &m_session7c, sizeof(m_first1c18));
    }
    if (m_flags24 & 2) {
        m_flags24 = 2;
    } else {
        m_flags24 = 0;
    }
    if (m_session7c.m_value50) m_flags24 |= 0x4000;
    if (m_session7c.Func0928D0()) m_subd5e0.sub_1401a1f10(&m_session7c);
    m_left4a38.m_count0c = 0;
    m_leftFiles4a48.m_count0c = 0;
    ClearHeldDamage();
    if (!m_callback6f10) m_callback6f10 = XG_NEW JobCallbackUpdateSys;
    if (!m_callback6f18) m_callback6f18 = XG_NEW JobCallbackUpdatePhys;
    GetJobs()->RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(2)), this,
                           &MainSystem::JobInit, nullptr);
    if (m_session7c.Func092800()) {
        if (!MobMissionMng::GetInstancePtr()) {
            SingletonObjList* singletons = reinterpret_cast<SingletonObjList*>(m_owned28);
            singletons->push_back(XG_NEW SingletonObj<MobMissionMng>(XG_NEW MobMissionMng));
        }
        MobMissionMng* missions = MobMissionMng::GetInstancePtr();
        missions->SetMission(MobMissionMng::CreateMission());
    }
    if (!(m_flags24 & 2)) {
        m_state4a80 = reinterpret_cast<HitCheckBattleState*>(XG_NEW MainSystemEvent);
        reinterpret_cast<MainSystemEvent*>(m_state4a80)->sub_140181c20();
    }
    if (!(m_flags24 & 2)) m_resources4a98 = XG_NEW Common::SceneResourceManager;
    if (!(m_flags24 & 2)) m_grass4aa8 = XG_NEW Common::GrassActionResourceLoader;
    if (!(m_flags24 & 2)) m_result4a88 = XG_NEW MainSystemResultManager;
    if (!(m_flags24 & 2)) m_charaImage4ab0 = XG_NEW MainSystemCharaImage;
    if (!(m_flags24 & 2)) m_pause4a90 = XG_NEW MainSystemPause;
    m_pauseMobd180 = nullptr;
    if (!(m_flags24 & 2) && !m_session7c.IsTimeStopMode()) m_portraits4ab8 = XG_NEW MainSystemPortraits;
    if (!(m_flags24 & 2)) m_object4ac0 = XG_NEW MainSystemSub4AC0;
    if (!(m_flags24 & 2)) EFFECTS->sub_1409642e0();
    if (!(m_flags24 & 2)) {
        m_object4a60 = XG_NEW MainSystemSub4A60;
    } else {
        m_object4a60->sub_1401eb2d0();
    }
    if (!(m_flags24 & 2)) {
        Hit::GetInstancePtr()->Init(0, static_cast<HitHavokWorld*>(m_world6f00));
    } else {
        Hit::GetInstancePtr()->ResetAll();
    }
    if (!(m_flags24 & 2)) Common::Scene::GetInstancePtr()->Initialize();
    SceneCtrl::GetInstancePtr()->Initialize();
    if (!(m_flags24 & 2)) g_14157f978->sub_14022f110();
    g_141568318->sub_140294ab0();
    if (!(m_flags24 & 2)) {
        m_object3bb0 = XG_NEW MainSystemSub3BB0;
    } else {
        m_object3bb0->sub_1401013b0();
    }
    m_valuesd52c[0] = 0;
    m_valuesd52c[1] = 0;
    m_valuesd52c[2] = 0;
    if (!(m_flags24 & 2) && g_14157f2b8->m_mode14 == 1 && g_1415681b8) {
        const int type = g_1415681b8->m_typea0;
        if (type >= 0x13 || type == 0x12 || type == 0) m_friendshipf3f8 = XG_NEW EventFriendShipResource;
    }
    if (!(m_flags24 & 2)) {
        if (m_qtef400) {
            delete m_qtef400;
            m_qtef400 = nullptr;
        }
        m_qtef400 = XG_NEW QTEControl;
    }
    if (!(m_flags24 & 2)) g_14157fa70->sub_140172870();
    g_14157fa70->sub_1401728c0();
    if (m_objectd538) {
        delete m_objectd538;
        m_objectd538 = nullptr;
    }
    m_objectd538 = XG_NEW MainSystemSubD538;
    m_pauseWanted4acc = 0;
    m_requestd514[0] = 0;
    m_requestd514[1] = 0;
    m_requestd514[2] = 0;
    m_requestd514[3] = 0;
    m_valued558 = 1;
    m_valued55c = 0;
    m_valued560 = 0;
    m_ready20 = 1;
}

// Ends the music and says what comes next.
void MainSystem::StopBgm(int cue, int bank) {
    ReleaseBgmHandle();
    Common::CSoundPlay::GetInstancePtr()->FadeOut(500);
    m_nextBank4ad8 = 1;
    m_nextCue4adc = cue;
    if (bank >= 0) m_nextBank4ad8 = bank;
}

int MainSystem::IsOnlineVersus() { return g_14157f0b0->IsConnected() && g_14157f2b8->m_mode14 == 0; }

int MainSystem::GetValueC4() { return m_session7c.m_value48; }

int MainSystemQuest::IsDemoRunning() { return m_demo908 && m_demo908->Func771DD0(); }

int MainSystem::sub_140155dd0() { return IsWatching(); }

int MainSystem::Func155E40() {
    BattleEventView* event = reinterpret_cast<BattleEventView*>(m_state4a80);
    return event && event->m_kind34 == 1;
}

int MainSystem::IsFlag17() { return (m_flags24 >> 17) & 1; }

int MainSystem::IsOnline() { return m_session7c.m_online30; }

int MainSystem::IsTutorial() {
    BattleEventView* event = reinterpret_cast<BattleEventView*>(m_state4a80);
    int result = 0;
    if (event && event->m_kind34 == 1 && event->sub_1401826f0()) result = 1;
    return result;
}

int MainSystem::IsPauseLocked() {
    if (!m_bits24.m_running6) return 1;
    if (m_bits24.m_stopped0) return 1;
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    if (fade && fade->IsDrawable()) return 1;
    if (g_1415681e0 && g_1415681e0->GetPadIndex()) return 1;
    if (g_1415681b8 && g_1415681b8->m_flagsc8.Is(2)) return 1;
    return 0;
}

int MainSystem::IsMenuShown() { return (g_1415681e0 && g_1415681e0->GetUserId()) || (IsQuestMode() && sub_140818ef0()); }

int MainSystem::Func155F70() { return m_session7c.Func0928D0(); }

int MainSystem::IsSplitScreen() { return m_session7c.m_split2c; }

int MainSystem::IsDuel() {
    if (m_session7c.m_split2c || m_session7c.m_value34 || m_session7c.m_online30 || m_session7c.m_value38) return 1;
    int count = 0;
    for (int i = 0; i < 14; ++i) {
        Mob* mob = GetMob(i);
        if (mob && sub_1402798f0(mob)) ++count;
    }
    return count == 2;
}

// Whether an entry of the file of forms is for what a player has chosen.
int MainSystem::IsForm(int index, int player) {
    if (static_cast<unsigned int>(player) > 13) return 0;
    MainSystemFormFile* file = static_cast<MainSystemFormFile*>(g_141568238->GetData(9));
    if (!file) return 0;
    MainSystemFormEntry* entry = file->Get(index);
    if (!entry) return 0;
    if (entry->m_skill06 != m_session7c.m_players64[player].m_skillSet44 - sub_1402c5b70(5)) return 0;
    if (entry->m_chara00 != m_session7c.m_players64[player].m_chara00) return 0;
    if (!sub_1402900c0(m_session7c.m_players64[player].m_chara00)) {
        if (m_session7c.m_players64[player].m_costume04 != entry->m_costume02) return 0;
        if (m_session7c.m_players64[player].m_preset1d8 != entry->m_preset04) return 0;
    }
    return 1;
}

int MainSystem::Func156120(Mob* mob) {
    if (mob) {
        if (m_moving4af8 == mob || (m_moving4b00 & (1u << mob->m_index44))) return 0;
        if (mob->GetFpfValue()) return 1;
    }
    return (m_flags24 >> 8) & 1;
}

int MainSystem::IsStopped() { return static_cast<unsigned char>(m_flags24) & 1; }

int MainSystem::GetValueC0() { return m_session7c.m_value44; }

int MainSystemQuest::Func1561A0(int arg) {
    if (!Func816F80()) return 0;
    if (m_part990) return m_part990->vf18(arg);
    if (m_part998) return m_part998->vf18(arg);
    if (m_part9a0) return m_part9a0->vf18(arg);
    return 0;
}

int MainSystem::GetValueB0() { return m_session7c.m_value34; }

int MainSystem::Func156210(int local, int target) {
    int allowed = 0;
    if (g_14157f2b8->m_mode14 == 1) {
        Mob* mob = GetMob(local);
        Mob* other = GetMob(target);
        void* first = GetEventMob(mob);
        void* second = GetEventMob(other);
        if (first && second && CallEvent(first, 0x2b8 / 8) == CallEvent(second, 0x2b8 / 8)) allowed = 1;
    } else {
        allowed = 1;
    }
    if (m_session7c.IsTimeStopMode()) allowed = 1;
    return allowed;
}

int MainSystem::GetValueD524() { return m_valued524; }

int MainSystemQuest::IsPartKind3() {
    if (m_partA00) return CallEvent(m_partA00, 0x90 / 8) == 3;
    return 0;
}

int MainSystem::IsPaused() { return !sub_140155dd0() && (m_flags24 & 1); }

int MainSystem::GetValueD55C() { return m_session7c.m_value4c ? m_valued55c : 0; }

int MainSystem::Func156360() { return m_session7c.IsTtl(); }

int MainSystem::IsRoomAlone() { return IsRoomCount(0); }

__forceinline static int IsRoomModeInline() {
    MainSystemRoom* room = g_141568310->GetRoom();
    if (room) return reinterpret_cast<MainSystemResetManager*>(room)->GetMode() == 0x1a;
    return 0;
}

int MainSystem::IsRoomMode() {
    MainSystemRoom* room = g_141568310->GetRoom();
    if (room) return reinterpret_cast<MainSystemResetManager*>(room)->GetMode() == 0x1a;
    return 0;
}

int MainSystem::IsRoomCount(int count) {
    if (!IsRoomModeInline()) return 0;
    NeNetworkManager* network = g_14157f0b0;
    if (!network || !network->IsConnected()) return 0;
    MainSystemOnline* online = static_cast<MainSystemOnline*>(reinterpret_cast<MainSystemNetwork*>(network)->GetSystem());
    if (online->GetInvite()->GetCount() == count) return 1;
    return 0;
}

int MainSystem::IsLocalAlly(int index) {
    const int local = m_session7c.GetLocalIndex();
    return sub_140156480(local, index);
}

__forceinline int MainSystem::IsSameSide(int index, int other) {
    if (static_cast<unsigned int>(index) <= 13 && static_cast<unsigned int>(other) <= 13) {
        if (index == other) return 1;
        if (m_players3a58[index] && m_players3a58[other] && m_session7c.m_players64[index].m_chara00 >= 0 && m_session7c.m_players64[other].m_chara00 >= 0 &&
            m_session7c.m_players64[index].m_side18 && m_session7c.m_players64[index].m_side18 == m_session7c.m_players64[other].m_side18) {
            return 1;
        }
    }
    return 0;
}

int MainSystem::sub_140156480(int index, int other) {
    if (static_cast<unsigned int>(index) > 13 || static_cast<unsigned int>(other) > 13) return 0;
    if (index == other) return 1;
    if (!m_players3a58[index] || !m_players3a58[other]) return 0;
    if (m_session7c.m_players64[index].m_chara00 < 0 || m_session7c.m_players64[other].m_chara00 < 0) return 0;
    if (m_session7c.m_players64[index].m_side18 && m_session7c.m_players64[index].m_side18 == m_session7c.m_players64[other].m_side18) return 1;
    return 0;
}

int MainSystem::GetValueB4() { return m_session7c.m_value38; }

int MainSystem::GetValueBC() { return m_session7c.m_value40; }

int MainSystem::Func156510() {
    if (m_session7c.IsTimeStopMode() && m_valued558 == 1) return 0;
    return !m_bits24.m_bit13;
}

int MainSystem::HasResult() {
    const int mode = g_14157f2b8->m_mode14;
    if (!mode) return 0;
    if (mode == 1) {
        if (g_1415681b8->m_typea0 >= 0x13) return 1;
        switch (g_1415681b8->m_typea0) {
        case 5:
        case 12:
        case 13:
        case 14:
        case 15:
            return 0;
        }
        return 1;
    }
    return 1;
}

int MainSystem::IsVersusMode() { return g_14157f2b8->m_mode14 == 0; }

void MainSystem::SetReplace(int a, int b, int c) {
    m_requestd514[1] = a;
    m_requestd514[2] = b;
    m_requestd514[3] = c;
    m_requestd514[0] = 1;
}

void MainSystem::ReleasePause() {
    if (m_session7c.m_online30 && m_pause4a90) {
        delete m_pause4a90;
        m_pause4a90 = nullptr;
    }
}

void MainSystem::UpdatePause() {
    const float dt = Common::GetFrameDelta();
    if (!m_pauseWanted4acc) return;
    m_pauseWanted4acc = 0;
    if (!m_pause4a90) return;
    if (g_141568310->GetRoom()->Func850B40(1) && !IsWatching()) return;
    if (m_session7c.m_online30) {
        if (m_session7c.IsPlaying()) return;
        if (GetLocalKind() != 3) return;
        if (g_14157f0b0->m_host54 == 1) return;
    }
    if (!(m_flags24 & 0x40)) return;
    if (m_value6f28) return;
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    if (fade && fade->IsDrawable()) return;
    MainSystemQuest* quest = g_1415681b8;
    if (quest && quest->IsDemoRunning()) return;
    if (!sub_140155dd0()) {
        if (g_14157f2b8->m_mode14 == 1 && quest) {
            if (!quest->m_flagsc8.Is(8)) return;
            if (quest->m_flagsc8.Is(15)) return;
            if (quest->m_flagsc8.Is(2)) return;
            if (quest->m_flagsc8.Is(16)) return;
        }
        if (m_valued130) return;
    }
    if (g_14157f2b8->m_mode14 == 1 && quest && quest->m_typea0 < 0x13) {
        switch (quest->m_typea0) {
        case 7:
        case 12:
        case 13:
            return;
        }
    }
    if (g_1415681e0->GetPadIndex()) return;
    if (m_sub58.Func0431E0() != -1) return;
    if (IsPauseBlocked()) return;
    Mob* mob = GetPauseMob();
    void* pad = mob ? mob->GetPad() : nullptr;
    m_pause4a90->sub_14016f430(Common::GetFrameDelta(), pad);
    m_pause4a90->sub_14016ef20(dt);
}

int MainSystem::PlayBgm(int bank, int cue, int mode) {
    if (cue < 0) return 0;
    if (m_bgmBank4ad0 == bank && m_bgmCue4ad4 == cue) return 0;
    if (m_bgmCue4ad4 != -1) {
        if (m_bgm4ae8) m_bgm4ae8->StopWithReleaseTime(500);
        m_bgmBank4ad0 = 1;
        m_bgmCue4ad4 = -1;
        if (m_bgm4ae8) {
            Menu::sub_140363bf0(m_bgm4ae8);
            m_bgm4ae8 = nullptr;
        }
    }
    if (!m_bgm4ae8) {
        m_bgm4ae8 = Sound::CreateHandle(bank, 0);
        const float volume = m_bgmVolume4ae0;
        if (m_bgm4ae8) m_bgm4ae8->ApplyVolume(volume);
        Common::CSoundPlay::GetInstancePtr()->ApplyVolume(volume);
        m_bgmVolume4ae0 = volume;
    }
    if (m_bgm4ae8) m_bgm4ae8->PlayCue(cue, mode, 0, 0, 0);
    m_bgmBank4ad0 = bank;
    m_bgmCue4ad4 = cue;
    return 1;
}

void MainSystem::StartBgm(int list, int stop, int mode) {
    int kind = 1;
    if (g_14157f2b8->m_mode14 == 1) {
        MainSystemQuest* quest = g_1415681b8;
        if (quest) {
            if (!quest->Func816FF0()) {
                quest->Func810150();
                MuteBgm();
                Common::CSoundPlay::GetInstancePtr()->FadeOut(500);
                return;
            }
            if (list == 0) {
                quest->Func810150();
                MuteBgm();
                FadeOutBgm(500);
                Common::CSoundPlay::GetInstancePtr()->FadeOut(500);
                return;
            }
            kind = 2;
            quest->Func810130();
            if (m_bgm4ae8) m_bgm4ae8->ApplyVolume(1.0f);
            Common::CSoundPlay::GetInstancePtr()->ApplyVolume(1.0f);
            m_bgmVolume4ae0 = 1.0f;
        }
    }
    if (m_valued55c || m_valued560) return;
    if (stop) FadeOutBgm(500);
    if (sub_140859240(kind, list)) {
        FadeOutBgm(500);
        Common::CSoundPlay::GetInstancePtr()->Play(0, sub_140857320(kind, list));
        return;
    }
    Common::CSoundPlay::GetInstancePtr()->FadeOut(500);
    int bank = 1;
    int cue = -1;
    sub_140857420(kind, list, &bank, &cue);
    if (cue < 0) {
        bank = m_nextBank4ad8;
        cue = m_nextCue4adc;
    }
    if (reinterpret_cast<MainSystemOnlineServices*>(XG::ao::System::GetInstance())->v7() &&
        Sound::System::GetInstancePtr()->GetCueFlag(bank)) {
        bank = m_nextBank4ad8;
        cue = m_nextCue4adc;
    }
    PlayBgm(bank, cue, mode);
}

void MainSystem::UpdateEffects(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    const float dt = Common::GetFrameDelta();
    if (dt > 0.0f && !(m_flags24 & 0x100)) {
        MainSystemSubD5E0* effects = static_cast<MainSystemSubD5E0*>(job->GetTarget());
        if (effects) effects->sub_1401a2e50(dt);
    }
}

void MainSystem::UpdateStage(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    const float dt = Common::GetFrameDelta();
    if (dt > 0.0f && !(m_flags24 & 0x100)) {
        MainSystemStage* object = static_cast<MainSystemStage*>(job->GetTarget());
        if (object) object->sub_14026a020(dt, 0);
    }
}

void MainSystem::ShowNotice(int a, int b, int c) {
    MainSystemNotices* notices = sub_140064940();
    if (notices) notices->sub_140066030(a, b, c);
}

void MainSystem::SetSession(const MainSystemSession* session) {
    m_session7c.Clear();
    m_session7c = *session;
}

void MainSystem::EndMoving(Mob* mob) {
    MonitorLock lock(m_monitor);
    if (!mob || (mob == m_moving4af8 && reinterpret_cast<CameraManager*>(&m_sub4b40)->GetMode() != 5)) m_movingTime4af0 = 0.0f;
}

// Lets one fighter move while the others stand still.
void MainSystem::StartMoving(Mob* mob, float time) {
    if (time <= 0.0f) return;
    MonitorLock lock(m_monitor);
    if (m_moving4af8) {
        if (mob == m_moving4af8 && reinterpret_cast<CameraManager*>(&m_sub4b40)->GetMode() != 5) m_movingTime4af0 = time;
    } else {
        m_moving4af8 = mob;
        m_value4b04 = 0;
        m_movingTime4af0 = time;
    }
}

void MainSystem::AddHeldDamage(Mob* mob, float damage) {
    MonitorLock lock(m_monitor);
    if (mob && !mob->IsRemote() && damage >= 0.0f) {
        m_heldDamage4b08[static_cast<unsigned int>(mob->m_index44)] += damage;
    }
}

void MainSystem::RequestReplace(int index) {
    m_replacesd190[index].m_index10 = index;
    if (m_replacingd510) return;
    m_replacingd510 = 1;
    MonitorLock lock(m_monitor);
    GetJobs()->RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(20)), this,
                           &MainSystem::JobLoadReplace, nullptr);
}

void MainSystem::ClearFlag17() { m_flags24 &= ~0x20000u; }

void MainSystem::ClearValueD564() { m_valued564 = -1; }

void MainSystem::Restart(int clearStats) {
    ResetBattle({&Mob::vf27, &Mob::vf24});
    for (int i = 0; i < 14; ++i) {
        if (m_session7c.m_players64[i].m_partSet10 >= 0 && m_players3a58[i]) {
            m_players3a58[i]->StartForm(m_session7c.m_players64[i].m_partSet10, 1, -1, 0, 0, 0, 0.0f);
        }
    }
    if (m_stage4a68) reinterpret_cast<MainSystemStage*>(m_stage4a68)->sub_14026acd0();
    MainSystemSub4EF0* gauge = &m_sub4ef0;
    if (gauge) gauge->sub_14016e320();
    if (clearStats) g_14157f0b8->sub_14017a2d0();
    for (int i = 0; i < 14; ++i) {
        Mob* mob = m_players3a58[i];
        if (!mob) continue;
        mob->Func0D9E10();
        if (g_14157f2b8->m_mode14 != 1) continue;
        MainSystemEventMob* event = static_cast<MainSystemEventMob*>(GetEventMob(mob));
        if (!event) continue;
        event->m_spec40.ResetOverride();
        event->vf06(mob, &m_session7c.m_players64[i]);
    }
    if (m_portraits4ab8) {
        m_portraits4ab8->sub_140068160();
        for (int i = 0; i < 14; ++i) {
            Mob* mob = GetMob(i);
            if (!mob) continue;
            m_portraits4ab8->sub_140069d00(i, &mob->GetStats(), g_141568240->FindEntry(i), m_session7c.m_players64[i].m_valueb8);
            m_portraits4ab8->sub_140064200(i);
        }
    }
    m_portraits4ab8->sub_140066ba0();
}

void MainSystem::EndMobs() {
    const int local = m_session7c.GetLocalIndex();
    for (int i = 0; i < 14; ++i) {
        if (!m_players3a58[i]) continue;
        m_players3a58[i]->vf17();
        if (m_session7c.Func0928D0() && i != local && !Func156210(local, i)) m_players3a58[i]->vf63();
    }
}

__forceinline void MainSystem::ResetFloor() {
    if (!m_stage4a68) return;
    MainSystemStageB50* part = reinterpret_cast<MainSystemStageB50*>(reinterpret_cast<unsigned char*>(m_stage4a68) + 0xb50);
    if (part) part->sub_140276cd0();
}

// The end of a battle.
void MainSystem::Finish(int leave) {
    if (m_hud4a58) m_hud4a58->sub_1401b8430(0x20, 0);
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i]) m_players3a58[i]->vf19();
    }
    if (m_stage4a68) {
        ResetFloor();
        Mob* mob = GetLocalMob();
        if (mob && mob->IsOverFloor()) reinterpret_cast<MainSystemStage*>(m_stage4a68)->sub_140267000(0);
    }
    EndSsp();
    ClearHeldDamage();
    CameraManager* camera = CameraManager::GetInstancePtr();
    if (camera) {
        camera->SetCamera(0, CameraFixed(0));
        camera->Snap();
        if (camera->IsVersus()) camera->EndVersus();
    }
    Hit::GetInstancePtr()->ResetAll();
    m_sub4b40.sub_140174710();
    m_sub4d78.sub_14014fdc0();
    m_sub4dc8.Reset();
    if (leave) {
        const int done = m_sub4c80.sub_14017ac10();
        MainSystemNetwork* network = reinterpret_cast<MainSystemNetwork*>(g_14157f0b0);
        if (done) {
            network->sub_1401fdfd0(2);
        } else {
            network->sub_1401fdfd0(1);
        }
    }
    GetJobs()->Clear();
    memset(&m_jobs3bf8, 0, sizeof(m_jobs3bf8));
    if (m_session7c.Func0928D0()) m_subd5e0.sub_1401a1cc0();
    if (m_stage4a68 && static_cast<int>(g_141587a58.size()) > 0) {
        void* object = g_141587a58[0];
        if (object) sub_140342aa0(object);
    }
    Common::JobManager* jobs = Common::JobManager::GetInstancePtr();
    for (int i = 0; i < Common::JobManager::kSectionCount; ++i) jobs->SetCallback(i, nullptr);
}

void MainSystem::ClearCommands() {
    for (int i = 0; i < 14; ++i) {
        if (!m_players3a58[i]) continue;
        Command* command = m_players3a58[i]->GetCommand();
        command->ClearInputRing();
        command->ResetBcmState();
        command->ClearHoldCancelState();
    }
}

// Puts everything back for another round and calls the given methods of each fighter.
void MainSystem::ResetBattle(std::vector<void (Mob::*)()> calls) {
    Mob* local = GetLocalMob();
    if (local && local->GetValue2304()) local->Func0D6F70();
    if (m_hud4a58) {
        reinterpret_cast<MainSystemHud1BA70*>(reinterpret_cast<unsigned char*>(m_hud4a58) + 0x1ba70)->sub_1401e0a00();
        m_hud4a58->sub_1401b4240(0x5f);
    }
    if (m_stage4a68) {
        ResetFloor();
        Mob* mob = GetLocalMob();
        if (mob && mob->IsOverFloor()) reinterpret_cast<MainSystemStage*>(m_stage4a68)->sub_140267000(0);
    }
    EndSsp();
    ClearHeldDamage();
    Hit::GetInstancePtr()->ResetAll();
    m_sub4b40.sub_140174710();
    m_sub4d78.sub_14014fdc0();
    m_sub4dc8.Reset();
    EFFECTS->sub_1409639d0(-1);
    Shot::Manager::GetInstancePtr()->PostUpdate();
    for (int k = 0; k < calls.size(); ++k) {
        for (int i = 0; i < 14; ++i) {
            if (m_players3a58[i]) (m_players3a58[i]->*calls[k])();
        }
    }
    CameraManager* camera = CameraManager::GetInstancePtr();
    if (camera) {
        camera->SetCamera(0, CameraFixed(0));
        CameraBase* slot = camera->GetSlot(0);
        if (slot) slot->vf26(0);
        camera->Snap();
        camera->StopActions();
        camera->Reset();
    }
    if (m_stage4a68) reinterpret_cast<MainSystemStage*>(m_stage4a68)->sub_14026aa20();
}

void MainSystem::ResetRound() {
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i]) m_players3a58[i]->vf19();
    }
    ResetFloor();
    ClearHeldDamage();
    CameraManager* camera = CameraManager::GetInstancePtr();
    if (camera) {
        camera->SetCamera(0, CameraFixed(0));
        camera->Snap();
        if (camera->IsVersus()) camera->EndVersus();
    }
    Hit::GetInstancePtr()->ResetAll();
    EndSsp();
    ClearHeldDamage();
    m_sub4b40.sub_140174710();
    m_sub4c80.sub_14017b370();
    m_sub4d78.sub_14014fdc0();
    m_sub4dc8.Reset();
    EFFECTS->sub_1409639d0(-1);
    Shot::Manager::GetInstancePtr()->PostUpdate();
}

void MainSystem::StartLoad() {
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i]) m_players3a58[i]->vf20();
    }
    Hit::GetInstancePtr()->ResetAll();
    reinterpret_cast<MainSystemNetwork*>(g_14157f0b0)->sub_1401fdfd0(0);
    MonitorLock lock(m_monitor);
    for (int i = 0; i < 14; ++i) {
        if (static_cast<unsigned int>(i) >= 14) continue;
        std::map<int, void*>& files = reinterpret_cast<std::map<int, void*>&>(m_slots[i]);
        std::map<int, void*>::iterator it = files.find(0);
        if (it == files.end() || !it->second) continue;
        if (m_session7c.m_players64[i].m_flags1c & 1) continue;
        AddMobJobs(i);
    }
    AddUpdateJobs();
    AddDrawJobs();
    if (m_session7c.Func0928D0()) m_subd5e0.sub_1401a2d20();
    GetJobs()->RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(2)), this,
                           &MainSystem::JobUpdate, nullptr);
}

void MainSystem::Retry() {
    ResetBattle({&Mob::vf22, &Mob::vf24});
    if (m_hud4a58) {
        m_hud4a58->sub_1401b8e10(0x400, 1);
        m_hud4a58->sub_1401b8e10(0x200, 1);
        m_hud4a58->sub_1401b8e10(0x100, 1);
        if (m_hud4a58) reinterpret_cast<MainSystemHud19C30*>(reinterpret_cast<unsigned char*>(m_hud4a58) + 0x19c30)->sub_1401cd820();
    }
}

void MainSystem::Reload() {
    if (!(m_flags24 & 0x40)) return;
    m_flags24 = (m_flags24 & 0xfffd7fbf) | 2;
    Release();
    Init(m_world6f00, m_arg6f08, &m_first1c18);
}

void MainSystem::SetDrawJobsActive(int active) {
    m_drawJobsd568 = active;
    for (int i = 0; i < 14; ++i) {
        for (int k = 0; k < 16; ++k) {
            Job::HandlePrefix* job = m_jobs3bf8.m_players000[i][16 + k];
            if (job) job->SetActive(active);
        }
    }
    for (int k = 0; k < 8; ++k) {
        Job::HandlePrefix* job = m_jobs3bf8.m_commone00[k];
        if (job) job->SetActive(active);
    }
}

void MainSystem::SetFlag17() { m_flags24 |= 0x20000; }

void MainSystem::SetPlayerValue58(int player, int slot, int value) {
    if (static_cast<unsigned int>(player) > 13 || static_cast<unsigned int>(slot) > 8) return;
    m_session7c.m_players64[player].m_values58[slot] = value;
}

void MainSystem::SetPlayerValue7C(int player, int slot, int value) {
    if (static_cast<unsigned int>(player) > 13 || static_cast<unsigned int>(slot) > 8) return;
    m_session7c.m_players64[player].m_values7c[slot] = value;
}

void MainSystem::SetFlag13Off(int on) { m_flags24 = on ? m_flags24 & ~0x2000u : m_flags24 | 0x2000; }
void MainSystem::SetFlag20Off(int on) { m_flags24 = on ? m_flags24 & ~0x100000u : m_flags24 | 0x100000; }
void MainSystem::SetFlag14Off(int on) { m_flags24 = on ? m_flags24 & ~0x4000u : m_flags24 | 0x4000; }

void MainSystem::SetValueD528(int value) { m_valued528 = value; }
void MainSystem::SetValueD524(int value) { m_valued524 = value; }
void MainSystem::SetValueD128(int value) { m_valued128 = value; }
void MainSystem::SetValueD12C(int value) { m_valued12c = value; }
void MainSystem::SetValueD564(int value) { m_valued564 = value; }

void MainSystem::SetReady(int player) {
    if (static_cast<unsigned int>(player) <= 13) m_readyd56c[player] = 1;
}

void MainSystem::SetSide(int player, int side) {
    if (GetMob(player) && static_cast<unsigned int>(player) <= 13) m_session7c.m_players64[player].m_side18 = side;
}

void MainSystem::ShowSkill(int side, int skill, int arg) {
    MainSystemSub4EF0* gauge = &m_sub4ef0;
    if (gauge) {
        float time = 0.0f;
        void* file = g_141568308->sub_14086aa60(7);
        if (file) {
            const MainSystemSkillView* view = reinterpret_cast<const MainSystemSkillView*>(sub_14085f180(file, skill));
            if (view) {
                for (unsigned int i = 0; i < 3; ++i) time = view->m_parts050[i].m_time00 > time ? view->m_parts050[i].m_time00 : time;
            }
        }
        if (&m_sub58) gauge->sub_14016e750(side, Max(m_sub58.sub_14017aad0() + time, 0.0f));
    }
    for (unsigned int i = 0; i < 14; ++i) {
        if (GetSideInline(i) != side) continue;
        int index = i;
        if (g_14157f2b8->m_mode14 == 1) {
            MainSystemQuest* quest = g_1415681b8;
            if (!quest->GetListEntry(i)) continue;
            if (m_players3a58[i]) m_portraits4ab8->sub_140069820(GetMobEventId(m_players3a58[i]), skill);
        } else {
            m_portraits4ab8->sub_140069820(index, skill);
        }
        m_hud4a58->sub_1401b86d0(side, arg, -1);
    }
}

void MainSystem::SetDivided(int divided) {
    MainSystemStage* stage = reinterpret_cast<MainSystemStage*>(m_stage4a68);
    if (divided) {
        if (stage) stage->sub_14026b420();
        m_flags24 |= 0x10000;
    } else {
        if (stage) stage->sub_14026b410();
        m_flags24 &= ~0x10000u;
    }
}

void MainSystem::SetObject(int slot, MainSystemObject* object) {
    if (static_cast<unsigned int>(slot) > 7) return;
    if (m_objectsd140[slot] == object) return;
    if (m_objectsd140[slot]) m_objectsd140[slot]->vf01(m_objectsd140[slot]->m_owner3c8, 1);
    m_objectsd140[slot] = object;
    if (g_14157f2b8->m_mode14 == 1 && g_1415681b8) g_1415681b8->Func8125C0(slot, slot);
}

void MainSystem::SetPlayerValueF8(int player, int kind, int other, int value) {
    if (static_cast<unsigned int>(player) > 13 || static_cast<unsigned int>(kind) > 1 || static_cast<unsigned int>(other) > 13) return;
    m_session7c.m_players64[player].m_valuesf8[kind][other] = value;
}

void MainSystem::SetPlayerValue168(int player, int kind, int other, int value) {
    if (static_cast<unsigned int>(player) > 13 || static_cast<unsigned int>(kind) > 1 || static_cast<unsigned int>(other) > 13) return;
    m_session7c.m_players64[player].m_values168[kind][other] = value;
}

void MainSystem::SetValueD55C(int value) {
    if (m_session7c.m_value4c) m_valued55c = value;
}

void MainSystem::SetValueC8(int value) { m_session7c.m_value4c = value; }

void MainSystem::SetFlagD558Off(int on) { m_valued558 = on == 0; }

// The configuration of the buttons for a pad.
static __forceinline int GetPadConfig(int screen, int pad) {
    if (pad < 4) return sub_140857930(screen);
    if (pad < 8) return 4;
    return pad == 9 ? 6 : 5;
}

// Gives the pads to the fighters of the two screens.
void MainSystem::UpdatePads() {
    Common::InputMgr* input = Common::InputMgr::GetInstancePtr();
    int first;
    int second;
    if (m_session7c.m_split2c) {
        first = GetInputPad(input, 0);
        second = GetInputPad(input, 1);
        input->RegisterRemaps(first, second);
    } else {
        first = 9;
        second = -1;
    }
    const int local = m_session7c.GetLocalIndex();
    if (local != -1 && m_inputs3ad0[local]) {
        m_inputs3ad0[local]->SetPad(0, first);
        m_inputs3ad0[local]->SetConfig(GetPadConfig(0, first), local);
    }
    if (m_session7c.m_split2c) {
        if (!g_141580ca0) {
            Mob* mob = GetScreenMob(1);
            if (mob && m_inputs3ad0[0]) {
                const int index = mob->m_index44;
                m_inputs3ad0[index]->SetPad(1, second);
                m_inputs3ad0[index]->SetConfig(GetPadConfig(1, second), index);
            }
        } else {
            MainSystem* battle = GetInstancePtr();
            input->SetPlayerPad(0, 9);
            input->SetPlayerPad(1, -1);
            m_inputs3ad0[local]->SetPad(0, first);
            m_inputs3ad0[local]->SetConfig(GetPadConfig(0, first), local);
            const int index = battle->GetScreenMob(1)->m_index44;
            m_inputs3ad0[index]->SetPad(1, second);
            battle->m_inputs3ad0[index]->sub_1401fb790(-1, index, 0, nullptr);
        }
    }
    if (m_session7c.m_value40 && GetScreenMob(1)) {
        SetPad(input, 0, GetInputPad(input, 0));
        if (!g_141580ca0) SetPad(input, 1, GetInputPad(input, 1));
    }
}

// Shows the best fighter in the result; returns the fighter.
Mob* MainSystem::ShowResult() {
    int transformed = 0;
    int index = m_valued12c;
    Mob* mob = nullptr;
    if (index > -1) mob = GetMob(index);
    int skill = -1;
    int form = -1;
    int flag = 0;
    if (mob) {
        skill = mob->GetKnockOutSkill();
        form = mob->GetFormKind();
        flag = mob->GetKnockOutFlag();
        transformed = mob->GetValue6628() >= 0 && g_14157f2b8->m_mode14 != 1;
    }
    if (g_14157f2b8->m_mode14 == 1 && g_1415681b8) {
        void* cast = GetEventCast(g_1415681b8->m_mvp3e4);
        if (cast) {
            index = CallEvent(cast, 0x290 / 8);
            skill = CallEvent(cast, 0x2a0 / 8);
            form = CallEvent(cast, 0x298 / 8);
        }
    }
    if (index > -1) {
        g_14157f0b8->sub_140178130(index);
        switch (skill) {
        case 1:
            if (transformed) {
                g_14157f0b8->sub_1401781f0(index);
            } else {
                g_14157f0b8->sub_140178430(index);
            }
            break;
        case 0:
            g_14157f0b8->sub_140178370(index);
            break;
        }
        if (flag) g_14157f0b8->sub_1401784f0(index);
        g_14157f0b8->sub_1401782b0(index, form);
    }
    return mob;
}

void MainSystem::SendMobs() {
    if (g_14157f2b8->m_mode14 == 1 || !g_14157f0b0->IsConnected()) return;
    for (int i = 0; i < 14; ++i) {
        Mob* mob = GetMob(i);
        if (!mob) continue;
        const int kind = mob->GetControlKind();
        if (kind == 0 || kind == 2) continue;
        ShowBattleMob(mob);
    }
}


// Views for the jobs of a frame. GUESS: all names.
static inline int GetMobLevel(Mob* mob) { return *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(mob) + 0xfc); }
typedef void(__fastcall* MainSystemEventCallArg)(void*, int);
static inline void CallEventArg(void* object, int slot, int arg) {
    reinterpret_cast<MainSystemEventCallArg>((*reinterpret_cast<void***>(object))[slot])(object, arg);
}
void sub_1403085b0(void* world);
struct MainSystemPortraitFacesJobs {
    int sub_14022f0d0();
    void sub_14022f250();
};
struct MainSystemFileTableJobs {
    int sub_1402957c0();
    void sub_140294a80();
    void sub_140294a40();
};
struct MainSystemPhoto {
    int sub_14001fa10();                       // folded, returns 1
};
extern MainSystemPhoto* g_141568208;
struct MainSystemFade {
    int IsDrawable();                          // 0x1402c50a0
    int GetSubScene();                         // 0x1400431e0, folded
};
extern MainSystemFade* g_141568230;
struct MainSystemInputJobs;
struct MainSystemControl {
    virtual ~MainSystemControl();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10(); virtual void vf11(); virtual void vf12(); virtual void vf13(); virtual void vf14();
    virtual void vf15(); virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23(); virtual void vf24();
    virtual void vf25(); virtual void vf26(); virtual void vf27(); virtual void vf28(); virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    int GetKind();                             // 0x1400431e0, folded
    Mob* m_mob08;
    unsigned char unk010[0xd38];
    MainSystemInputJobs* m_inputd48;
};
struct MainSystemInputPad {
    int m_pad00;
    int unk04[4];
};
static inline MainSystemInputPad* GetInputPads(Common::InputMgr* input) {
    return reinterpret_cast<MainSystemInputPad*>(reinterpret_cast<unsigned char*>(input) + 0x8d0);
}
struct MainSystemCameraView {
    int GetPlayer();                           // folded
};
struct MainSystemArea {
    int x;
    int y;
    int width;
    int height;
};
struct MainSystemJobPause {
    int IsPaused();                            // 0x140044010, folded
};
struct MainSystemButton {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual int vf06();
};
struct MainSystemMapView {
    unsigned char unk00[0x70];
    void* m_object70;
};
struct MainSystemTicks {
    MainSystemTicks(float seconds) : m_value(static_cast<unsigned int>(seconds * 3.93216e6f)) {}
    unsigned int m_value;
};
struct MainSystemBrain {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02(const MainSystemTicks& time);
    virtual void vf03(const MainSystemTicks& time);
};
static inline MainSystemBrain*& GetBrain(Mob* mob) {
    return *reinterpret_cast<MainSystemBrain**>(reinterpret_cast<unsigned char*>(mob) + 0x11a0);
}
struct MainSystemMobFiles {
    ~MainSystemMobFiles();                     // 0x140113c50
};
struct MainSystemMobA10 {
    void sub_14001f580();                      // folded, does nothing
};
struct MainSystemMobB10 {
    void sub_14010a280();
};
struct MainSystemStatsJobs {
    void sub_140179f70();
    void sub_14017a620();
};
struct MainSystemAnimation {
    void Calculate(float frames);
};
static inline void Normalize(Eva::EmVector& v) {
    const float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
}
static inline Eva::EmVector TransformNormal(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    const __m128* rows = reinterpret_cast<const __m128*>(&m);
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), rows[0]), _mm_mul_ps(_mm_set1_ps(v.y), rows[1])), _mm_mul_ps(_mm_set1_ps(v.z), rows[2]));
    return r;
}
#define STAGE (reinterpret_cast<MainSystemStageJobs*>(m_stage4a68))
struct MainSystemStageJobs {
    void sub_14026bb80(void* section, float dt, int arg);
    void sub_14026bc10(void* section, float dt, int arg);
    void sub_14026bc40(void* section, float dt, int arg);
    void sub_140266b40();                      // the destructor
    void sub_140266f00();
    void sub_14026dfe0();
    void sub_14026aad0(void* section);
    void sub_14026abd0(Job::HandlePrefix* job);
    void sub_14026bc70(void* section);
    void sub_140267f60(Eva::EmDrawContext* context, Job::HandlePrefix* job);
    void sub_140268090(Eva::EmDrawContext* context);
    void sub_1402681c0(Eva::EmDrawContext* context);
    void sub_1402680c0(Eva::EmDrawContext* context);
    void sub_1402684b0(Eva::EmDrawContext* context);
    void sub_140268220(void* section);
    unsigned char unk00[0x70];
    Eva::EmTextureContainer* m_envMap70;
    unsigned char unk78[0x8b0];
    int m_id928;
};
static inline Eva::EmTextureContainer* GetEnvMap(::HitCheckStage* stage) {
    void* map = stage;
    if (map) map = reinterpret_cast<MainSystemStageJobs*>(stage)->m_envMap70;
    return static_cast<Eva::EmTextureContainer*>(map);
}
struct MainSystemDb {
    ~MainSystemDb();                           // 0x1401f3190
    void sub_1401f3220();
    void sub_1401f3650(Eva::EmDrawContext* context);
    void sub_1401f3fd0(Eva::EmCamera* camera);
    void sub_1401f4480(Eva::EmDrawContext* context);
    void sub_1401f4870(float dt);
};
struct MainSystemStageFull {
    ~MainSystemStageFull();                    // 0x140266b40
};
struct MainSystemSubD5E0Jobs {
    void sub_1401a0e70();
    void sub_1401a0eb0(int index);
    void sub_1401a1d10(Eva::EmDrawContext* context);
    void sub_1401a1d50();
    int sub_1401a2850();
    void sub_1401a2e60(Eva::EmCamera* camera);
    void sub_1401a3780(float dt);
    void sub_14001f580(float dt);              // folded, does nothing
};
#define EFFECT_JOBS (reinterpret_cast<MainSystemSubD5E0Jobs*>(&m_subd5e0))
struct MainSystemPauseJobs {
    void sub_14016ed00(int pad);
    void sub_14016edf0(Eva::EmDrawContext* context);
    void sub_14016f0b0(int pad);
    void sub_14016f4e0(int pad);
    unsigned char unk00[0xf0];
    int m_padf0;
};
#define PAUSE (reinterpret_cast<MainSystemPauseJobs*>(m_pause4a90))
struct MainSystemHudPart1B160 {
    int sub_1401c75e0(int index);
};
struct MainSystemHudPart1B870 {
    int sub_1401c4060();
    void sub_1401c40f0(int other, int kind);
    void sub_1401c42b0();
    void sub_1401c43a0(float rate);
    unsigned char unk00[0x1dc];
    int m_state1dc;
};
struct MainSystemHudCast {
    int GetValueC4();                          // 0x140155d90, folded
};
struct MainSystemHudJobs {
    void sub_1401b4250(Eva::EmDrawContext* context, int layer);
    void sub_1401b4270(Eva::EmDrawContext* context, int layer);
    void sub_1401b43c0(Eva::EmDrawContext* context, int layer);
    MainSystemHudCast* sub_1401b4e20(int index);
    void sub_1401b5250(const char* path);
    void sub_1401b74e0(int index, int aura);
    void sub_1401b77a0();
    void sub_1401b80b0(int chara);
    void sub_1401b80f0(const char* chara);
    void sub_1401b8490(int on);
    void sub_1401b84f0(int on);
    void sub_1401b8670(int gauge, int ready);
    void sub_1401b72b0(int index);
    void sub_1401b9290(float dt, const Eva::EmMatrix* projection, const Eva::EmMatrix* view);
    void sub_1401b9fc0(float dt);
    unsigned char unk00000[0x1b160];
    MainSystemHudPart1B160 m_part1b160;
    unsigned char unk1b161[0x70f];
    MainSystemHudPart1B870 m_part1b870;
};
#define HUD (reinterpret_cast<MainSystemHudJobs*>(m_hud4a58))
struct MainSystemSub4A60Jobs {
    void sub_1401eb310(float dt);
    void sub_1401eb380(float dt);
    void sub_1401eb9b0(float dt);
    void sub_1401ec190(float dt);
    void sub_1401ec460(float dt);
    void sub_1401ec4e0(float dt);
    void sub_1401ec9e0(float dt);
};
struct MainSystemEventJobs {
    void sub_1401806a0();
    void sub_140180770();
    int sub_140182680();
    int sub_140182870();
    void sub_14018a130(float dt);
    unsigned char unk00[0x34];
    int m_kind34;
};
#define EVENT (reinterpret_cast<MainSystemEventJobs*>(m_state4a80))
struct MainSystemSub4AC0Jobs {
    void sub_1405346c0(Eva::EmDrawContext* context);
    void sub_140534950(const char* path, void* a, void* b);
    void sub_140534fa0();
    void sub_1405355d0();
    void sub_140535600();
    ~MainSystemSub4AC0Jobs();                  // 0x1405345e0
};
struct MainSystemSub4EF0Jobs {
    int sub_14016e020(Mob* mob);
    int sub_14016e420(int gauge);
    int sub_14016e5a0(int gauge);
    int sub_14016e610(int gauge);
    int sub_14016e640(int gauge, float time);
    void sub_14016e720(int gauge, int shown);
    float sub_14016e3f0(Mob* mob);
    int sub_14016e490(Mob* mob);
    int sub_14016e510(Mob* mob);
    void sub_14016e7e0(int asked, Mob* mob);
};
extern float g_141580d5c;
struct MobMissionMngJobs {
    void sub_1401224b0(void* object);
    void sub_1401224d0();
    void sub_140122490(Mob* mob);
};
#define MISSIONS (reinterpret_cast<MobMissionMngJobs*>(MobMissionMng::GetInstancePtr()))
struct MainSystemInputJobs {
    void sub_1401fbe40();
    void sub_1401fbfe0();
    int sub_1401fbce0(int screen);
    int sub_1401fbd40();
    unsigned char unk00[0x130];
    int m_pad130;
};
struct MainSystemInputMgr {
    void sub_1402f36d0();
    void sub_1402f40e0();
    int sub_1402f4e30();                       // whether the keyboard and mouse are used (GUESS)
};
struct MainSystemNetworkJobs {
    int sub_1401fd9c0(int index);              // whether a player left (GUESS)
    int sub_1401fda40();
    void sub_1401fd630();
    void ResetBattle();                        // 0x1401fd630, folded (GUESS)
    void sub_1401fdcf0(Mob* mob);
    static void sub_1401fd6d0();
    void sub_1401fe390();
    void sub_1401fe410(int frames);
    unsigned char unk00[0x50];
    unsigned short m_local50;
    unsigned char unk52[2];
    int m_host54;
};
#define NETWORK (reinterpret_cast<MainSystemNetworkJobs*>(g_14157f0b0))
struct MainSystemMobSender {
    void sub_140201e40(unsigned short from, unsigned short cast, unsigned short mob, unsigned short arg5, unsigned char arg6);
};
extern MainSystemMobSender* g_14157f968;
struct MainSystemProfile {
    unsigned char unk00[0xf0];
    int m_levelf0;
};
struct MainSystemProfiles {
    MainSystemProfile* sub_1402f5220();
};
extern MainSystemProfiles* g_141568320;
struct MainSystemDrawList {
    void sub_1402abc20();
    void sub_1402abd00(int index, void (*draw)(Eva::EmDrawContext* context));
};
extern MainSystemDrawList* g_1415681d8;
struct MainSystemResources {
    void sub_1402d4f70(void (*release)());
    void sub_1402d4f90();
    void sub_1402d4fa0(const Common::ShadowParam* shadow);
    void sub_1402d5190();
};
extern MainSystemResources* g_141568248;
struct MainSystemQuestJobs {
    void sub_14080db20();
    void sub_14080be60(int arg);
    int sub_14007e850(int cast);
    void* sub_1407e33f0(int index);
    void* sub_1407e3290();
    std::list<int> sub_14080dbf0();
};
#define QUEST_JOBS (reinterpret_cast<MainSystemQuestJobs*>(g_1415681b8))
struct MainSystemCastView {
    int IsLeaving();                           // 0x1407ded20
    unsigned char unk000[0x2f4];
    unsigned int m_flags2f4;
    unsigned int m_flags2f8;
    unsigned char unk2fc[0x5c];
    int m_kind358;
};
struct MainSystemVfxJobs {
    void sub_140963930(void* owner, unsigned int flags, int arg);
    void sub_140963ad0();
};
#define VFX_JOBS (reinterpret_cast<MainSystemVfxJobs*>(dat_141568368))
struct MainSystemPe {
    void Reset();                              // 0x14079c2f0
    void Release();                            // 0x14079c3f0
};
extern MainSystemPe* g_14157f980;
struct MainSystemSub4B40Jobs {
    void sub_140174500();
    Mob* sub_140174510();
    float sub_140174550();
    int sub_1401745d0();
    void sub_140174880(Mob* mob);
    void sub_140174d70();
};
struct MainSystemSub4C80Jobs {
    void sub_14017b3e0(Mob* mob);
    void sub_14017b4f0(float dt);
};
struct MainSystemSub4D78Jobs {
    void sub_14014fdf0(Mob* mob);
    void sub_140150100();
};
struct MainSystemSub4DC8Jobs {
    void sub_14014f870();
};
struct MainSystemSub37B8Jobs {
    void sub_140170a90();
};
struct MainSystemPortraitJobs {
    void sub_140069db0(float dt);
    void sub_1400653c0(Mob* mob, int arg, int a, int b);
};
struct MainSystemSubD550 {
    virtual ~MainSystemSubD550();
    void sub_140190700(int arg);
    void sub_140190980();
    void sub_1401909d0();
};
struct MainSystemSubD540 {
    virtual ~MainSystemSubD540();
    void sub_1401929f0(int arg);
};
struct MainSystemSubD548 {
    virtual ~MainSystemSubD548();
    void sub_14018d850(int arg);
};
struct MainSystemCastArg {
    unsigned char unk00[0x18];
    unsigned int m_index;
};
// Something with a virtual destructor.
struct MainSystemAnyObject {
    virtual ~MainSystemAnyObject();
};
template <class T>
static __forceinline void DeleteAny(T*& object) {
    if (object) {
        delete reinterpret_cast<MainSystemAnyObject*>(object);
        object = nullptr;
    }
}
template <class T>
static __forceinline void Delete(T*& object) {
    if (object) {
        delete object;
        object = nullptr;
    }
}
void sub_140279a10(const char* name, int a, int b, Eva::EmVector* out);
void sub_1402792a0(Eva::EmVector* out, int a, const void* c, int d);
struct MainSystemQuestResources {
    void* GetLocator(const char* name, void* map, Eva::EmVector* out, void* arg);  // 0x1407c3610
};
extern MainSystemQuestResources* g_14157f160;
int sub_1402eef80(int key);
int sub_1402ed9e0(int key);
struct MainSystemInputScan {
    unsigned char unk00[0x1c];
    int m_key1c;
};
void* sub_1402f2290(int);

void DrawMob1(Eva::EmDrawContext* context, void* user);
void DrawMob2(Eva::EmDrawContext* context, void* user);
void DrawMob3(Eva::EmDrawContext* context, void* mob);
void DrawMob7(Eva::EmDrawContext* context, void* mob);
void DrawMob20(Eva::EmDrawContext* context, void* mob);
void DrawMob21(Eva::EmDrawContext* context, void* mob);
void DrawMob22(Eva::EmDrawContext* context, void* mob);

// Registers one of the methods as a job of a section.
#define ADD_JOB(section, method, target)                                                                                             \
    GetJobs()->RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(section)), this,     \
                           &MainSystem::method, target)

// Whether a pad can be used: 0 to 7, 8 for the keyboard, 9 for any.
static __forceinline bool IsPadConnected(int pad) {
    bool connected;
    if (pad == 9) {
        connected = reinterpret_cast<MainSystemInputMgr*>(Common::InputMgr::GetInstancePtr())->sub_1402f4e30() != 0;
        for (int i = 0; !connected && i <= 7; ++i) connected = Drv::Pad::GetStatus(i) == 1;
    } else if (pad == 8) {
        connected = reinterpret_cast<MainSystemInputMgr*>(Common::InputMgr::GetInstancePtr())->sub_1402f4e30() != 0;
    } else {
        connected = Drv::Pad::GetStatus(pad) == 1;
    }
    return connected;
}

// Tells the others which fighter this player shows (GUESS).
void MainSystem::ShowBattleMob(Mob* mob) {
    if (!mob) return;
    unsigned short from = NETWORK->m_local50;
    const int cast = mob->GetQuestCastValue();
    const unsigned short index = static_cast<unsigned short>(mob->m_index44);
    if (!NETWORK->sub_1401fda40() || !NETWORK->m_host54) return;
    if (g_14157f2b8->m_mode14 != 1 && !m_session7c.m_online30 && !m_session7c.m_value34 && !m_session7c.m_value38) {
        int counts[14] = {-1};
        for (int i = 0; i < 14; ++i) {
            Mob* other = GetMob(i);
            if (!other) continue;
            switch (other->GetControlKind()) {
            case 1:
            case 3:
                continue;
            }
            if (NETWORK->sub_1401fd9c0(i)) continue;
            const int owner = m_players3a58[i]->m_slot27cc;
            if (static_cast<unsigned int>(owner) > 13) continue;
            if (counts[owner] == -1) {
                counts[owner] = 1;
            } else {
                ++counts[owner];
            }
        }
        int enemy = -1;
        int enemyCount = 14;
        int ally = -1;
        int allyCount = 14;
        const int local = *reinterpret_cast<int*>(&NETWORK->m_local50);
        for (int i = 0; i < 14; ++i) {
            Mob* other = GetMob(i);
            if (!other) continue;
            switch (other->GetControlKind()) {
            case 1:
            case 3:
                continue;
            }
            if (NETWORK->sub_1401fd9c0(i)) continue;
            const int count = counts[i];
            if (count == -1) continue;
            if (!sub_140156480(m_players3a58[i]->m_index44, mob->m_index44)) {
                if (count < enemyCount) {
                    enemyCount = count;
                    enemy = i;
                }
            } else if (count < allyCount) {
                allyCount = count;
                ally = i;
            }
        }
        int to = enemy;
        if (to == -1) {
            to = local;
            if (ally != -1) to = ally;
        }
        if (static_cast<unsigned int>(to) <= 13) {
            g_14157f968->sub_140201e40(static_cast<unsigned short>(to), static_cast<unsigned short>(cast), index, 1, 0);
        }
    } else {
        g_14157f968->sub_140201e40(from, static_cast<unsigned short>(cast), index, 1, 0);
    }
}

void MainSystem::SetPad(void* inputs, int screen, int pad) {
    static_cast<Common::InputMgr*>(inputs)->SetPlayerPad(screen, pad);
    const int config = GetPadConfig(screen, pad);
    const int index = GetScreenMob(screen)->m_index44;
    m_inputs3ad0[static_cast<unsigned int>(index)]->SetPad(screen, pad);
    m_inputs3ad0[static_cast<unsigned int>(index)]->SetConfig(config, index);
}

void MainSystem::MuteBgm() {
    if (m_bgm4ae8) m_bgm4ae8->ApplyVolume(0.0f);
    Common::CSoundPlay::GetInstancePtr()->ApplyVolume(0.0f);
    m_bgmVolume4ae0 = 0.0f;
}

static __forceinline float RoundDown(float value) {
    if (value < 0.0f) value -= 1.0f;
    return static_cast<float>(static_cast<int>(value));
}

// The level of the enemies of a quest: a third of the level of the players.
__forceinline int MainSystem::GetAverageLevelInline() {
    MainSystemQuest* quest = g_1415681b8;
    int sum = 0;
    int count = 0;
    for (int i = 0; i < 14; ++i) {
        if (!m_players3a58[i]) continue;
        MainSystemCastView* cast = static_cast<MainSystemCastView*>(quest->GetListEntry(i));
        if (!cast || cast->m_kind358) continue;
        sum += GetMobLevel(m_players3a58[i]);
        ++count;
    }
    if (count > 0) sum = static_cast<int>(RoundDown(static_cast<float>(sum) / static_cast<float>(count)));
    if (sum <= 0) sum = 1;
    const float third = static_cast<float>(sum) * 0.33333334f;
    const int level = g_141568320->sub_1402f5220()->m_levelf0 + static_cast<int>(RoundDown(third));
    if (level < 1) return 1;
    return level > 199 ? 199 : level;
}

int MainSystem::GetAverageLevel() { return GetAverageLevelInline(); }

__forceinline void MainSystem::ClearObjectInline(int slot) {
    if (slot < 0 || static_cast<unsigned int>(slot) >= 8) return;
    m_objectsd140[slot] = nullptr;
}

void MainSystem::ClearObject(int slot) { ClearObjectInline(slot); }

void MainSystem::ClearObjects() {
    for (unsigned int i = 0; i < 8; ++i) ClearObjectInline(i);
}

// Takes the marks of a side off the screen.
void MainSystem::HideSide(int side) {
    for (unsigned int i = 0; i < 14; ++i) {
        if (GetSideInline(i) != side) continue;
        HUD->sub_1401b72b0(i);
    }
}

// A fighter comes into a running battle.
void MainSystem::AddMob(const int* slot, int arg) {
    MonitorLock lock(m_monitor);
    const unsigned int index = *slot;
    if (index > 13) return;
    RemoveMob(index);
    OnBattleCreateChar(reinterpret_cast<const MainSystemMobParam*>(slot), arg);
    if (m_session7c.Func0928D0()) EFFECT_JOBS->sub_1401a0eb0(index);
    AddMobJobs(index);
}

void MainSystem::CloseMenus() {
    m_flags24 |= 0x8000;
    if (m_objectd540) m_objectd540->sub_1401929f0(0);
    if (m_objectd548) m_objectd548->sub_14018d850(0);
    if (m_objectd550) m_objectd550->sub_140190700(0);
}

// A fighter leaves; it is deleted at the end of the frame.
void MainSystem::RemoveMob(int index) {
    MonitorLock lock(m_monitor);
    if (static_cast<unsigned int>(index) > 13) return;
    Mob* mob = m_players3a58[index];
    if (!mob) return;
    if (m_watched3ac8 && m_watched3ac8->m_index44 == mob->m_index44) m_watched3ac8 = nullptr;
    m_players3a58[index]->m_flags54 |= 1;
    m_left4a38.Add(m_players3a58[index]);
    m_players3a58[index] = nullptr;
    for (int i = 0; i < 32; ++i) {
        Job::HandlePrefix*& job = m_jobs3bf8.m_players000[index][i];
        if (job) GetJobs()->Remove(job);
        job = nullptr;
    }
    if (m_flags24 & 2) {
        m_session7c.m_players64[index] = m_first1c18.m_players64[index];
    } else {
        m_session7c.m_players64[index].Clear();
    }
    CameraManager* camera = CameraManager::GetInstancePtr();
    Mob* subject = camera->GetSubject();
    if (subject && mob == subject) {
        const int player = reinterpret_cast<MainSystemCameraView*>(camera)->GetPlayer();
        if (player != -1) {
            camera->SetSubject(GetMob(player));
        } else {
            camera->SetSubject(GetLocalMob());
        }
    }
    if (camera->IsWatching(GetMob(index))) camera->EndVersus();
    Shot::Manager::GetInstancePtr()->SetHavokWorld(mob);
    ForgetMobs();
}

// Closes the battle. When it only starts again, what was loaded stays.
void MainSystem::Release() {
    if (!m_ready20) return;
    ao::Account* account = ao::Account::GetInstance();
    CallEventArg(account, 0x28 / 8, 0);
    CallEvent(account, 0x58 / 8);
    Common::InputMgr::GetInstancePtr()->ApplyRemap();
    if (m_world6f00) sub_1403085b0(m_world6f00);
    Delete(m_qtef400);
    DeleteAny(m_friendshipf3f8);
    Delete(m_objectd538);
    DeleteAny(m_objectd550);
    DeleteAny(m_objectd540);
    DeleteAny(m_objectd548);
    GetJobs()->Clear();
    memset(&m_jobs3bf8, 0, sizeof(m_jobs3bf8));
    if (m_session7c.Func0928D0()) EFFECT_JOBS->sub_1401a1d50();
    for (int i = 0; i < Common::JobManager::kSectionCount; ++i) Common::JobManager::GetInstancePtr()->SetCallback(i, nullptr);
    Delete(m_callback6f10);
    Delete(m_callback6f18);
    if (!(m_flags24 & 2)) reinterpret_cast<MainSystemSub37B8Jobs*>(&m_sub37b8)->sub_140170a90();
    if (g_1415681b8) QUEST_JOBS->sub_14080db20();
    if (!(m_flags24 & 2)) CameraManager::GetInstancePtr()->Release();
    if (!(m_flags24 & 2)) {
        NETWORK->sub_1401fd630();
    } else {
        NETWORK->ResetBattle();
    }
    MobMissionMngJobs* missions = MISSIONS;
    if (missions && (m_flags24 & 2)) missions->sub_1401224d0();
    if (!(m_flags24 & 2)) {
        if (m_state4a80) {
            EVENT->sub_140180770();
            EVENT->sub_1401806a0();
        }
        MainSystemEffects* effects = EFFECTS;
        effects->sub_1409639d0(-1);
        reinterpret_cast<MainSystemVfxJobs*>(effects)->sub_140963ad0();
    } else {
        EFFECTS->sub_1409639d0(-1);
    }
    if (!(m_flags24 & 2)) {
        MainSystemPe* pe = g_14157f980;
        pe->Reset();
        pe->Release();
    } else {
        g_14157f980->Reset();
    }
    if (!(m_flags24 & 2)) DeleteAny(m_resources4a98);
    if (!(m_flags24 & 2)) DeleteAny(m_grass4aa8);
    if (!(m_flags24 & 2)) {
        Shot::Manager::GetInstancePtr()->ClearAll();
    } else {
        Shot::Manager::GetInstancePtr()->PostUpdate();
    }
    Delete(m_object3bb0);
    DeleteLeft(nullptr);
    for (int i = 0; i < 14; ++i) {
        if (!(m_flags24 & 2)) {
            DeleteAny(m_players3a58[i]);
            std::map<int, MainSystemMobFiles*>& files = reinterpret_cast<std::map<int, MainSystemMobFiles*>&>(m_slots[i]);
            for (std::map<int, MainSystemMobFiles*>::iterator it = files.begin(); it != files.end(); ++it) delete it->second;
            files.clear();
        }
        if (!(m_flags24 & 2)) Delete(m_inputs3ad0[i]);
        if (!(m_flags24 & 2)) DeleteAny(m_controls3b40[i]);
        if (missions && (m_flags24 & 2) && m_players3a58[i]) missions->sub_1401224b0(m_players3a58[i]);
    }
    Sound::System::GetInstancePtr()->SetGroupEnabled(0, 2, -1.0f);
    Sound::StopBankType(-1, 0);
    Sound::StopAndCollectHandles();
    if (m_bgm4ae8) {
        Menu::sub_140363bf0(m_bgm4ae8);
        m_bgm4ae8 = nullptr;
    }
    Common::CSoundPlay::GetInstancePtr()->FadeOut(500);
    SceneCtrl* scene = SceneCtrl::GetInstancePtr();
    scene->Update();
    if (!(m_flags24 & 2)) {
        scene->ReleaseStage();
        scene->Finalize();
    }
    QUEST_JOBS->sub_14080be60(0);
    if (!(m_flags24 & 2)) {
        DeleteAny(m_hud4a58);
        Delete(m_object4a60);
    }
    if (!(m_flags24 & 2)) DeleteAny(m_state4a80);
    if (!(m_flags24 & 2)) DeleteAny(m_result4a88);
    if (!(m_flags24 & 2)) Delete(m_pause4a90);
    if (!(m_flags24 & 2)) DeleteAny(m_charaImage4ab0);
    if (!(m_flags24 & 2)) Delete(m_portraits4ab8);
    if (!(m_flags24 & 2) && m_object4ac0) {
        reinterpret_cast<MainSystemSub4AC0Jobs*>(m_object4ac0)->sub_140535600();
        reinterpret_cast<MainSystemSub4AC0Jobs*>(m_object4ac0)->sub_1405355d0();
        reinterpret_cast<MainSystemSub4AC0Jobs*>(m_object4ac0)->sub_140534fa0();
        if (m_object4ac0) {
            delete reinterpret_cast<MainSystemSub4AC0Jobs*>(m_object4ac0);
            m_object4ac0 = nullptr;
        }
    }
    if (m_world6f00) sub_1403085b0(m_world6f00);
    if (!(m_flags24 & 2) && m_db4a70) {
        delete static_cast<MainSystemDb*>(m_db4a70);
        m_db4a70 = nullptr;
    }
    if (m_world6f00) sub_1403085b0(m_world6f00);
    if (!(m_flags24 & 2) && m_stage4a68) {
        delete reinterpret_cast<MainSystemStageFull*>(m_stage4a68);
        m_stage4a68 = nullptr;
    }
    if (!(m_flags24 & 2)) Common::Scene::GetInstancePtr()->Finalize();
    if (!(m_flags24 & 2)) reinterpret_cast<MainSystemPortraitFacesJobs*>(g_14157f978)->sub_14022f250();
    if (!(m_flags24 & 2)) {
        Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
        MainSystemDrawList* draws = g_1415681d8;
        g_141568248->sub_1402d4f90();
        draws->sub_1402abc20();
        pass->Stop();
        pass->FinalizeDecal();
        pass->FinalizePortrait();
        pass->FinalizeMassiveParticles();
        pass->FinalizePostFx();
        pass->FinalizeSSPL();
        pass->FinalizeDynToonLight();
        pass->FinalizeDynToonRenderer();
        pass->ResetGameRenderPassState();
    }
    sub_140790710()->vf13();
    sub_140790710()->vf18();
    reinterpret_cast<MainSystemFileTableJobs*>(g_141568318)->sub_140294a40();
    m_valued138 = nullptr;
    if (g_141568208) g_141568208->sub_14001fa10();
    m_flags24 &= ~0x20000u;
    Common::Scene::GetInstancePtr()->EnableNotDrawFog(0);
    m_ready20 = 0;
}

// The level a player has in a quest.
int MainSystem::GetPlayerLevel(int player) {
    MainSystemQuest* quest = g_1415681b8;
    if (g_14157f2b8->m_mode14 == 1 && reinterpret_cast<MainSystemResetManager*>(g_141568310->GetRoom())->GetMode() == 0x21 &&
        quest->m_list960 && player >= 0 && player < Quest::GetPlayerCount()) {
        MainSystemCastView* cast = static_cast<MainSystemCastView*>(reinterpret_cast<MainSystemQuestJobs*>(quest->m_list960)->sub_1407e33f0(player));
        if (cast && cast->m_kind358 == 1 && (cast->m_flags2f8 & 0x10000)) return GetAverageLevelInline();
    }
    return m_session7c.m_players64[player].m_level20;
}

void MainSystem::FadeOutBgm(int time) {
    if (m_bgmCue4ad4 == -1) return;
    if (m_bgm4ae8) m_bgm4ae8->StopWithReleaseTime(time);
    m_bgmBank4ad0 = 1;
    m_bgmCue4ad4 = -1;
    ReleaseBgmHandle();
}

int MainSystem::DrawPortraits() {
    if (!m_portraits4ab8) return 0;
    for (int i = 0; i < 14; ++i) {
        Mob* mob = GetMob(i);
        if (mob) reinterpret_cast<MainSystemPortraitJobs*>(m_portraits4ab8)->sub_1400653c0(mob, 0, -1, -1);
    }
    return 1;
}

// Called when the graphics device starts again (GUESS).
void MainSystem::OnReset() {
    MainSystem* battle = GetInstancePtr();
    if (battle->m_stage4a68) reinterpret_cast<MainSystemStageJobs*>(battle->m_stage4a68)->sub_140266f00();
    if (battle->m_db4a70) static_cast<MainSystemDb*>(battle->m_db4a70)->sub_1401f3220();
    if (battle->m_session7c.Func0928D0()) reinterpret_cast<MainSystemSubD5E0Jobs*>(&battle->m_subd5e0)->sub_1401a0e70();
}

// Job: turns the fighters that take a new place.
void MainSystem::JobLoadReplace(Job::HandlePrefix* job) {
    Eva::EmVector dir = Eva::EmMathConst::vW;
    for (int i = 0; i < 14; ++i) {
        MainSystemReplace& replace = m_replacesd190[i];
        if (replace.m_mob00) {
            switch (replace.m_kind14) {
            case 1: {
                if (replace.m_body08) {
                    const Eva::EmMatrix& world = *reinterpret_cast<const Eva::EmMatrix*>(reinterpret_cast<unsigned char*>(replace.m_body08) + 0xa0);
                    replace.m_pos20 = TransformNormal(replace.m_pos20, world);
                    dir = world.Row(3) + replace.m_pos20 - replace.m_mob00->GetCenterPos();
                    Normalize(dir);
                    sub_1402792a0(&dir, 0, &m_replacesd190[i].m_pitch30, 0);
                }
                break;
            }
            case 2: {
                char name[32];
                sprintf_s(name, "HumanStart_%d", replace.m_locator18);
                if (g_14157f160) {
                    if (!g_14157f160->GetLocator(name, nullptr, nullptr, &dir)) sub_140279a10(name, 0, 0, &dir);
                } else {
                    sub_140279a10(name, 0, 0, &dir);
                }
                break;
            }
            default:
                dir = replace.m_pos20 - replace.m_mob00->GetCenterPos();
                Normalize(dir);
                break;
            }
            replace.m_mob00->SetDir(&dir, 1);
            replace.m_mob00->SetPitch(-replace.m_pitch30, 0);
        }
        replace.m_mob00 = nullptr;
        replace.m_body08 = nullptr;
        replace.m_index10 = -1;
        replace.m_kind14 = 0;
        replace.m_pitch30 = 0.0f;
        replace.m_locator18 = -1;
        replace.m_pos20 = Eva::EmMathConst::vW;
    }
    m_replacingd510 = 0;
    MonitorLock lock(m_monitor);
    GetJobs()->Remove(job);
}

// Jobs of the stage: what moves in it is handed on to the sections of the frame.
void MainSystem::JobStageStart(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    const float dt = Common::GetFrameDelta();
    if (dt > 0.0f && !(m_flags24 & 0x100)) {
        MainSystemStageJobs* stage = static_cast<MainSystemStageJobs*>(job->GetTarget());
        if (!stage) return;
        Common::JobManager* jobs = Common::JobManager::GetInstancePtr();
        if (!jobs) return;
        Job::ISection* section = jobs->GetSection(9);
        if (section) stage->sub_14026bc40(section, dt, 0);
    }
}

void MainSystem::JobStageMove(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    const float dt = Common::GetFrameDelta();
    if (dt > 0.0f && !(m_flags24 & 0x100)) {
        MainSystemStageJobs* stage = static_cast<MainSystemStageJobs*>(job->GetTarget());
        if (!stage) return;
        Common::JobManager* jobs = Common::JobManager::GetInstancePtr();
        if (!jobs) return;
        Job::ISection* section = jobs->GetSection(12);
        if (stage->m_id928 == 42) section = jobs->GetSection(19);
        if (section) stage->sub_14026bb80(section, dt, 0);
    }
}

void MainSystem::JobStageStopped(Job::HandlePrefix* job) {
    if (sub_140155dd0() || !(m_flags24 & 1) || !m_session7c.m_value44) return;
    const float dt = Common::GetFrameDelta();
    if (dt > 0.0f && !(m_flags24 & 0x100)) {
        MainSystemStageJobs* stage = static_cast<MainSystemStageJobs*>(job->GetTarget());
        if (!stage) return;
        Common::JobManager* jobs = Common::JobManager::GetInstancePtr();
        if (!jobs) return;
        Job::ISection* section = jobs->GetSection(12);
        if (stage->m_id928 == 42) section = jobs->GetSection(19);
        if (section) stage->sub_14026bc10(section, dt, 0);
    }
}

// Deletes the fighters that left and the files no one uses.
void MainSystem::DeleteLeft(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_left4a38.m_count0c; ++i) {
        if (m_left4a38.m_data00[i]) {
            delete m_left4a38.m_data00[i];
            m_left4a38.m_data00[i] = nullptr;
        }
    }
    m_left4a38.m_count0c = 0;
    for (unsigned int i = 0; i < m_leftFiles4a48.m_count0c; ++i) {
        if (m_leftFiles4a48.m_data00[i]) {
            delete m_leftFiles4a48.m_data00[i];
            m_leftFiles4a48.m_data00[i] = nullptr;
        }
    }
    m_leftFiles4a48.m_count0c = 0;
}

// Two players on one screen: gives them other pads when one is lost.
void MainSystem::CheckPads(char other) {
    g_141580ca0 = other;
    if (m_pause4a90 && m_session7c.m_split2c) {
        Common::InputMgr* input = Common::InputMgr::GetInstancePtr();
        const int first = GetInputPad(input, 0);
        const int second = GetInputPad(input, 1);
        const bool lostFirst = !IsPadConnected(first);
        const bool lostSecond = !IsPadConnected(second);
        if (lostFirst || lostSecond) {
            int found[2];
            int count = 0;
            if (first != 8 && second != 8 && reinterpret_cast<MainSystemInputMgr*>(input)->sub_1402f4e30()) {
                found[0] = 8;
                count = 1;
            }
            for (unsigned int i = 0; i <= 7; ++i) {
                if (count >= 2) break;
                if (first != i && second != i && Drv::Pad::GetStatus(i) == 1) found[count++] = i;
            }
            int pad = -1;
            if (count >= lostFirst + lostSecond) {
                const bool lost[2] = {lostFirst, lostSecond};
                for (int i = 0; i < 2; ++i) {
                    if (!lost[i]) continue;
                    Mob* mob = GetScreenMob(i);
                    if (!mob) continue;
                    const unsigned int index = mob->m_index44;
                    if (!m_inputs3ad0[index]) continue;
                    pad = found[--count];
                    m_inputs3ad0[index]->SetPad(i, pad);
                    m_inputs3ad0[index]->SetConfig(GetPadConfig(i, pad), index);
                    input->SetPlayerPad(i, pad);
                }
            }
            PAUSE->sub_14016f4e0(pad);
        }
    }
    if (!m_session7c.m_split2c) UpdatePads();
}

static void DrawNothing(Eva::EmDrawContext* context) {}

// Sets up how the battle is drawn.
void MainSystem::InitDraw() {
    if (m_flags24 & 2) return;
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    pass->ResetGameRenderPassState();
    pass->InitializeDynToonRenderer();
    pass->InitializeDynToonLight();
    pass->InitializeSSPL();
    pass->InitializePostFx(Common::GetFrameRateMultiplier(), 2);
    pass->InitializeMassiveParticles();
    pass->InitializePortrait();
    pass->InitializeDecal();
    Common::GameRenderPassStateMgr* states = pass->GetGRPStateMgr();
    if (states) {
        Common::System::RenderSettingDesc desc;
        Common::System::RenderSettings::GetDesc(desc);
        Common::GameRenderPassState state;
        states->GetCurrentState(state);
        state.unk30 = desc.unk24;
        state.unk28 = desc.unk2c;
        state.unk00 = 1;
        state.unk04 = 1;
        state.unk08 = 1;
        state.unk10 = 1;
        states->UpdateState(state);
    }
    pass->Start(0x33b);
    MainSystemDrawList* draws = g_1415681d8;
    draws->sub_1402abd00(5, DrawNothing);
    draws->sub_1402abd00(7, DrawNothing);
    draws->sub_1402abd00(6, DrawStageShadow);
    draws->sub_1402abd00(9, DrawEffects);
    draws->sub_1402abd00(0, DrawShadows);
    draws->sub_1402abd00(1, DrawNothing);
    draws->sub_1402abd00(2, DrawNothing);
    draws->sub_1402abd00(10, DrawStageLate);
    draws->sub_1402abd00(11, DrawStageLast);
    draws->sub_1402abd00(12, DrawScene);
    draws->sub_1402abd00(13, DrawNothing);
    draws->sub_1402abd00(14, DrawNothing);
    draws->sub_1402abd00(15, DrawNothing);
    g_141568248->sub_1402d4f70(OnReset);
}

// Whether the computer controls a fighter and may think now (GUESS).
int MainSystem::CanThink(Mob* mob) {
    if (!mob || mob->IsPortraitDrawn() || mob->IsRemote()) return 0;
    const int kind = mob->GetControlKind();
    if (kind == 0 || kind == 2) return 0;
    if (mob->m_state4e8 && mob->m_state4e8->m_value18) return 0;
    if (m_state4a80 && EVENT->sub_140182680() && EVENT->sub_140182870()) return 0;
    if (!GetBrain(mob)) return 0;
    return 1;
}

int MainSystem::IsPadState(int pad, int connected) {
    const bool is = IsPadConnected(pad);
    if (!connected) return !is;
    return is;
}

// Job: the first one after the battle was closed.
void MainSystem::JobRestart(Job::HandlePrefix* job) {
    UpdatePads();
    MonitorLock lock(m_monitor);
    ADD_JOB(2, JobStart, nullptr);
    GetJobs()->Remove(job);
}

// Registers all the jobs of the battle.
void MainSystem::AddJobs() {
    MonitorLock lock(m_monitor);
    for (int i = 0; i < 14; ++i) {
        if (static_cast<unsigned int>(i) >= 14) continue;
        std::map<int, void*>& files = reinterpret_cast<std::map<int, void*>&>(m_slots[i]);
        std::map<int, void*>::iterator it = files.find(0);
        if (it == files.end() || !it->second) continue;
        if (m_session7c.m_players64[i].m_flags1c & 1) continue;
        AddMobJobs(i);
    }
    AddUpdateJobs();
    AddDrawJobs();
    if (m_session7c.Func0928D0()) m_subd5e0.sub_1401a2d20();
    ADD_JOB(2, JobUpdate, nullptr);
}

void MainSystem::AddMobJobs(int index) {
    Mob* mob = m_players3a58[index];
    if (!mob) return;
    m_jobs3bf8.m_players000[index][0] = ADD_JOB(7, JobMove, mob);
    m_jobs3bf8.m_players000[index][1] = ADD_JOB(9, JobAfterMove, mob);
    m_jobs3bf8.m_players000[index][2] = ADD_JOB(11, JobPose, mob);
    m_jobs3bf8.m_players000[index][3] = ADD_JOB(13, JobAfterPose, mob);
    m_jobs3bf8.m_players000[index][4] = ADD_JOB(19, JobHits, mob);
    m_jobs3bf8.m_players000[index][5] = ADD_JOB(17, JobThinkStart, mob);
    m_jobs3bf8.m_players000[index][6] = ADD_JOB(18, JobThinkEnd, mob);
    if (m_controls3b40[index]) {
        m_jobs3bf8.m_players000[index][7] = ADD_JOB(3, JobControl, mob);
        m_jobs3bf8.m_players000[index][8] = ADD_JOB(4, JobAfterControl, mob);
    }
    m_jobs3bf8.m_players000[index][16] = ADD_JOB(23, JobDrawMob, mob);
    m_jobs3bf8.m_players000[index][17] = ADD_JOB(23, JobDrawMob1, mob);
    m_jobs3bf8.m_players000[index][18] = ADD_JOB(23, JobDrawMob2, mob);
    m_jobs3bf8.m_players000[index][19] = ADD_JOB(23, JobDrawMob3, mob);
    m_jobs3bf8.m_players000[index][20] = ADD_JOB(23, JobDrawMob7, mob);
    m_jobs3bf8.m_players000[index][21] = ADD_JOB(23, JobDrawMob20, mob);
    m_jobs3bf8.m_players000[index][22] = ADD_JOB(23, JobDrawMob21, mob);
    m_jobs3bf8.m_players000[index][23] = ADD_JOB(23, JobDrawMob22, mob);
    if (!m_drawJobsd568) SetDrawJobsActive(0);
}

void MainSystem::AddDrawJobs() {
    m_jobs3bf8.m_commone00[0] = ADD_JOB(21, JobPreRender, nullptr);
    m_jobs3bf8.m_commone00[1] = ADD_JOB(21, JobPreRenderStage, nullptr);
    m_jobs3bf8.m_commone00[2] = ADD_JOB(24, JobPostRender, nullptr);
    m_jobs3bf8.m_commone00[3] = ADD_JOB(23, JobDrawStage, nullptr);
    m_jobs3bf8.m_commone00[4] = ADD_JOB(23, JobDrawHud, nullptr);
    m_jobs3bf8.m_commone00[5] = ADD_JOB(23, JobDrawHudBack, nullptr);
    m_jobs3bf8.m_commone00[6] = ADD_JOB(23, JobDrawPause, nullptr);
    if (!m_drawJobsd568) SetDrawJobsActive(0);
}

void MainSystem::AddUpdateJobs() {
    ADD_JOB(4, JobStats, nullptr);
    if (m_stage4a68) {
        Common::JobManager::GetInstancePtr()->SetCallback(10, m_callback6f18);
        ADD_JOB(9, JobStageMove, m_stage4a68);
        ADD_JOB(15, JobStageStopped, m_stage4a68);
        ADD_JOB(7, JobStageStart, m_stage4a68);
        ADD_JOB(13, UpdateStage, m_stage4a68);
        ADD_JOB(19, JobStageOpen, m_stage4a68);
        ADD_JOB(19, JobStageFrame, m_stage4a68);
    }
    if (m_session7c.Func0928D0()) ADD_JOB(13, UpdateEffects, &m_subd5e0);
    ADD_JOB(2, JobQte, m_qtef400);
    if (m_db4a70) ADD_JOB(14, JobDb, nullptr);
    if (m_state4a80) ADD_JOB(4, JobEvent, nullptr);
    ADD_JOB(6, UpdateMobs, nullptr);
    ADD_JOB(12, JobGrabs, nullptr);
    if (m_session7c.m_kind0c != 42) ADD_JOB(19, JobScene, nullptr);
    ADD_JOB(19, JobFrame, nullptr);
    ADD_JOB(20, JobHud, nullptr);
    ADD_JOB(20, DeleteLeft, nullptr);
    ADD_JOB(0, JobInput, nullptr);
    ADD_JOB(0, JobStop, nullptr);
    Common::JobManager::GetInstancePtr()->SetCallback(2, m_callback6f10);
    ADD_JOB(18, JobCamera, nullptr);
}

// Two fighters change their pads.
void MainSystem::SwapPads(int first, int second) {
    Mob* mob = m_players3a58[first];
    Mob* other = m_players3a58[second];
    if (!mob || !other) return;
    void* pad = mob->GetPad();
    void* otherPad = other->GetPad();
    *reinterpret_cast<void**>(reinterpret_cast<unsigned char*>(mob->m_state4e8) + 0xd48) = otherPad;
    *reinterpret_cast<void**>(reinterpret_cast<unsigned char*>(other->m_state4e8) + 0xd48) = pad;
    m_inputs3ad0[first] = static_cast<MainSystemInput*>(otherPad);
    m_inputs3ad0[second] = static_cast<MainSystemInput*>(pad);
}

// The fighter whose player asks for the pause.
Mob* MainSystem::GetPauseMob() {
    if (sub_140155dd0()) {
        PAUSE->m_padf0 = 9;
        return GetLocalMob();
    }
    if (!m_session7c.m_split2c && !m_session7c.m_value40 && !m_session7c.m_value44) {
        Mob* mob = reinterpret_cast<CombinationBattle*>(this)->GetLocalMob();
        if (!mob) return nullptr;
        if (IsPadState(static_cast<MainSystemInputJobs*>(mob->GetPad())->m_pad130, 1)) return mob;
        PAUSE->m_padf0 = 9;
        PAUSE->sub_14016f0b0(9);
        PAUSE->sub_14016ed00(9);
        m_pauseScreend188 = 0;
        return nullptr;
    }
    if (sub_140155dd0() || !(m_flags24 & 1)) m_pauseMobd180 = nullptr;
    Mob* mobs[2] = {GetScreenMob(0), GetScreenMob(1)};
    Common::InputMgr* input = Common::InputMgr::GetInstancePtr();
    const int pads[2] = {GetInputPad(input, 0), GetInputPad(input, 1)};
    if (!m_pauseMobd180) {
        int screen = 0;
        for (int i = 0; i < 2; ++i) {
            Mob* mob = mobs[i];
            if (!mob || mob->GetControlKind()) continue;
            MainSystemInputJobs* input = static_cast<MainSystemInputJobs*>(mob->GetPad());
            if (pads[i] == -1 || !IsPadState(input->m_pad130, 0)) continue;
            if (!m_session7c.m_value40 && !m_session7c.m_value44) screen = i;
            m_pauseMobd180 = mobs[screen];
            const int lost = pads[i];
            PAUSE->m_padf0 = lost;
            PAUSE->sub_14016f0b0(lost);
            PAUSE->sub_14016ed00(lost);
            m_pauseScreend188 = screen;
            return m_pauseMobd180;
        }
        for (int i = 0; i < 2; ++i) {
            Mob* mob = mobs[i];
            if (!mob) continue;
            if (static_cast<MainSystemInputJobs*>(mob->GetPad())->sub_1401fbd40() || static_cast<MainSystemInputJobs*>(mob->GetPad())->sub_1401fbce0(i)) {
                m_pauseMobd180 = mobs[i];
                PAUSE->m_padf0 = 9;
                if (!m_session7c.m_value44) screen = i;
                m_pauseScreend188 = screen;
                break;
            }
        }
        return m_pauseMobd180;
    }
    if (m_pauseScreend188 < 0) m_pauseScreend188 = 0;
    const int pad = pads[m_pauseScreend188];
    if (IsPadState(pad, 1)) {
        if (static_cast<MainSystemInputJobs*>(m_pauseMobd180->GetPad())->m_pad130 != pad) {
            m_inputs3ad0[m_pauseMobd180->m_index44]->sub_1401fb790(pad, m_pauseMobd180->m_index44, 0, nullptr);
        }
        return m_pauseMobd180;
    }
    PAUSE->sub_14016ed00(pads[m_pauseScreend188]);
    return nullptr;
}

// Job: stops and starts the time when it was asked for.
void MainSystem::JobStop(Job::HandlePrefix* job) {
    if (!m_requestd514[0]) return;
    if (m_requestd514[1]) {
        m_flags24 |= 1;
        if (m_requestd514[2]) m_flags24 |= 0x40000;
    } else {
        m_flags24 &= ~1u;
        if (m_flags24 & 0x40000) {
            m_flags24 &= ~0x40000u;
        } else if (sub_140155dd0()) {
            m_requestd514[0] = 0;
            return;
        }
    }
    if (m_flags24 & 1) {
        if (!reinterpret_cast<MainSystemJobPause*>(Common::JobManager::GetInstancePtr())->IsPaused()) Common::JobManager::GetInstancePtr()->Pause(1);
        if ((!&m_sub58 || m_sub58.Func0431E0() == -1) && Sound::System::GetInstancePtr()) {
            Sound::SetBankTypePaused(1, 2, 0);
            Sound::SetCuePaused(1, 0x19a, 0);
        }
    } else {
        if (reinterpret_cast<MainSystemJobPause*>(Common::JobManager::GetInstancePtr())->IsPaused() == 1) Common::JobManager::GetInstancePtr()->Pause(0);
        if ((!GetInstancePtr()->m_session7c.IsTimeStopMode() || GetInstancePtr()->m_players3a58[0]->GetValue6558()) && Sound::System::GetInstancePtr()) {
            Sound::SetBankTypePaused(0, 2, 0);
            Sound::SetCuePaused(0, 0x19a, 0);
        }
    }
    m_requestd514[0] = 0;
}

// Job: the computer controls a fighter.
void MainSystem::JobAfterControl(Job::HandlePrefix* job) {
    if (!job) return;
    Mob* mob = static_cast<Mob*>(job->GetTarget());
    if (!mob) return;
    MainSystemControl* control = m_controls3b40[static_cast<unsigned int>(mob->m_index44)];
    if (!control || (m_flags24 & 1)) return;
    if (!(m_session7c.IsTimeStopMode() && mob->GetValue6560()) && Func156120(mob)) return;
    if (mob->IsRemote()) return;
    control->vf04();
    if (mob->m_sub11d0.m_state3f0 == 0x35 || (mob->m_flags54 & 0x4000000)) return;
    control->vf31();
}

// Job: the first one of a battle.
void MainSystem::JobStart(Job::HandlePrefix* job) {
    m_flags24 &= ~2u;
    m_flags24 |= 0x40;
    Common::Message::GetSharedTextDrawManager()->UpdateSettings(1, 1);
    if (m_objectd550) m_objectd550->sub_1401909d0();
    MonitorLock lock(m_monitor);
    ADD_JOB(2, JobUpdate, nullptr);
    GetJobs()->Remove(job);
}

// Job: prepares the drawing of the frame.
void MainSystem::JobPreRender(Job::HandlePrefix* job) {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    unsigned int screen = 0;
    if (Common::GameRenderPass::GetInstancePtr()) screen = Common::GameRenderPass::GetInstancePtr()->GetDevidedScreenIndex();
    g_141568248->sub_1402d5190();
    if (sub_140155dd0() || !(m_flags24 & 1)) scene->UpdateSystemTime(Common::GetScaledFrameDelta());
    scene->UpdateInteractionViewMatrix();
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(0);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(28);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    CameraManager* camera = CameraManager::GetInstancePtr();
    scene->SetMainCamera(camera->GetCamera(screen));
    scene->SetMainPrevCamera(static_cast<Eva::EmCamera*>(camera->GetSystem08(screen)));
    Common::Scene::GetInstancePtr()->SetEnvMap(GetEnvMap(m_stage4a68));
    if (m_flags24 & 0x10000) {
        PostFx::PostFxInterface* postfx = PostFx::PostFxInterface::GetInstancePtr();
        if (postfx) {
            PostFx::PostFxStateMgrYebis* states = postfx->GetStateMgr();
            if (states) {
                PostFx::PostFxState_Yebis state;
                states->GetState(state, postfx->GetActiveScreen());
                state.u0e = 0;
                states->UpdateState(state, postfx->GetActiveScreen());
            }
        }
    }
    device->PushPriority();
    device->SetPrioritySubScene(24);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    Common::Scene::GetInstancePtr()->UpdateCamera();
    Common::Scene::GetInstancePtr()->PreRender();
    device->PopPriority();
    device->ApplyPriority();
    device->PushPriority();
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if ((m_flags24 & 0x40) && pass->NeedsRestart()) pass->Restart();
    pass->Execute();
    device->PopPriority();
    device->ApplyPriority();
    Common::Scene::GetInstancePtr()->PreRenderMain();
    device->PushPriority();
    device->SetPrioritySubScene(26);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(2));
    device->ApplyPriority();
    Common::Scene::GetInstancePtr()->ClearMainScene();
    device->PopPriority();
    device->ApplyPriority();
    if (m_db4a70) static_cast<MainSystemDb*>(m_db4a70)->sub_1401f3fd0(CameraManager::GetInstancePtr()->GetCamera());
    if (m_session7c.Func0928D0()) EFFECT_JOBS->sub_1401a2e60(CameraManager::GetInstancePtr()->GetCamera());
    for (unsigned int i = 0; i < draw->GetContextNum(); ++i) {
        Eva::EmGeDeviceContext* other = draw->GetContext(i)->GetGeDeviceContext();
        other->SetZBufferState(1, 1);
        other->PopPriority();
    }
}

void MainSystem::JobPreRenderStage(Job::HandlePrefix* job) {
    if (!m_stage4a68 || static_cast<int>(g_141587a58.size()) <= 0) return;
    MainSystemMapView* map = static_cast<MainSystemMapView*>(g_141587a58[0]);
    if (!map || !map->m_object70) return;
    STAGE->sub_14026dfe0();
    if (m_value6f28 == 1) return;
    Common::JobManager* jobs = Common::JobManager::GetInstancePtr();
    if (jobs) STAGE->sub_140268220(jobs->GetSection(22));
}

void MainSystem::JobPostRender(Job::HandlePrefix* job) { Common::Scene::GetInstancePtr()->PostRenderMain(); }

// Jobs: the computer thinks for a fighter (GUESS).
void MainSystem::JobThinkStart(Job::HandlePrefix* job) {
    Mob* mob = static_cast<Mob*>(job->GetTarget());
    if (!mob || !CanThink(mob)) return;
    const float dt = Common::GetFrameDelta();
    GetBrain(mob)->vf03(MainSystemTicks(dt));
}

void MainSystem::JobThinkEnd(Job::HandlePrefix* job) {
    Mob* mob = static_cast<Mob*>(job->GetTarget());
    if (!mob || !CanThink(mob)) return;
    const float dt = Common::GetFrameDelta();
    GetBrain(mob)->vf02(MainSystemTicks(dt));
}

// Shows how a fighter can break free or take over (GUESS).
void MainSystem::UpdateGuide() {
    MainSystemSub4EF0Jobs* guide = reinterpret_cast<MainSystemSub4EF0Jobs*>(&m_sub4ef0);
    MainSystemHudPart1B870* hud = &HUD->m_part1b870;
    int show = 0;
    int asked = 0;
    Mob* mob = GetLocalMob();
    if (mob && !mob->vf62()) {
        Command* command = mob->GetCommand();
        if (command && command->vf06(0x400000)) asked = 1;
    }
    const int other = guide->sub_14016e020(mob) == 0;
    if (asked && ((other == 0 && guide->sub_14016e510(mob)) || (other == 1 && guide->sub_14016e490(mob)))) show = 1;
    guide->sub_14016e7e0(asked, mob);
    switch (hud->m_state1dc) {
    case -1:
        if (show) hud->sub_1401c40f0(other, 0);
        break;
    case 0:
        if (!hud->sub_1401c4060()) break;
        hud->sub_1401c40f0(other, 1);
        // falls through
    case 1:
        if (!show) {
            hud->sub_1401c40f0(other, 3);
        } else if (!other) {
            const float rate = guide->sub_14016e3f0(mob) / g_141580d5c;
            hud->sub_1401c43a0(rate);
            if (rate >= 1.0f) hud->sub_1401c40f0(other, 2);
        }
        break;
    case 2:
    case 3:
        if (!hud->sub_1401c4060()) break;
        // falls through
    default:
        hud->sub_1401c42b0();
        break;
    }
}

void MainSystem::JobQte(Job::HandlePrefix* job) {
    if (!job) return;
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    const float dt = Common::GetFrameDelta();
    if (dt > 0.0f) {
        QTEControl* qte = static_cast<QTEControl*>(job->GetTarget());
        if (qte) qte->Update(dt);
    }
}

// Job: a fighter tells where it can be hit and where it hits.
void MainSystem::JobHits(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    if (m_flags24 & 0x100) return;
    Mob* mob = static_cast<Mob*>(job->GetTarget());
    if (!mob) return;
    mob->vf68(Hit::GetInstancePtr());
    mob->vf69(Hit::GetInstancePtr());
}

void MainSystem::DrawScene(Eva::EmDrawContext* context) {
    MainSystem* battle = GetInstancePtr();
    if (battle->m_value6f28 == 1) return;
    if (battle->m_session7c.IsTimeStopMode() && battle->m_valued558 == 1) return;
    if (!(~(battle->m_flags24 >> 13) & 1) || (battle->m_flags24 & 0x10000)) return;
    Common::LightingInterface::GetInstancePtr()->Apply(context, 1, Eva::EmMathConst::vW, 0, 0);
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    scene->SetEnvMap(GetEnvMap(battle->m_stage4a68));
    Common::Scene::GetInstancePtr()->PreRenderMain();
}

void DrawMob7(Eva::EmDrawContext* context, void* mob) {
    if (mob) static_cast<Mob*>(mob)->vf46(context);
}

void DrawMob2(Eva::EmDrawContext* context, void* user) {
    Mob* mob = static_cast<Mob*>(user);
    if (!mob) return;
    const int index = mob->GetIndex();
    Common::Scene::GetInstancePtr()->ApplyCharaEdgeParam(context, index, index, index);
    mob->vf48(context);
}

// Job: the marks and texts over the picture.
void MainSystem::JobDrawHud(Job::HandlePrefix* job) {
    if (m_value6f28 || !m_hud4a58 || (m_session7c.m_value44 && m_valued528)) return;
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    const Afx::ScreenInfo area = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    MainSystemMovies* movies = sub_140790710();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    for (int i = 0; i < 0x82; ++i) {
        device->SetPriorityUser(i);
        device->ApplyPriority();
        device->SetCullMode(static_cast<Eva::EmCullMode>(0));
        Eva::EmViewportRange range;
        range.x = 0;
        range.y = 0;
        range.width = 0;
        range.height = 0;
        range.min_z = 0.0f;
        range.max_z = 0.0f;
        device->GetViewport(range);
        range.x = area.viewport_x;
        range.y = area.viewport_y;
        range.width = area.viewport_width;
        range.height = area.viewport_height;
        device->SetViewport(range);
        HUD->sub_1401b43c0(context, i);
        Sprite::System::DrawQueued(context);
        movies->vf36(context->GetGeDevice());
        HUD->sub_1401b4250(context, i);
        movies->vf37(context->GetGeDevice());
    }
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    device->PopPriority();
    if (m_object4ac0 && m_state4a80 && EVENT->sub_140182870()) {
        device->PushPriority();
        device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
        device->SetPrioritySubScene(g_141568230->GetSubScene());
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
        device->SetPriorityUser(1);
        device->ApplyPriority();
        device->SetCullMode(static_cast<Eva::EmCullMode>(0));
        reinterpret_cast<MainSystemSub4AC0Jobs*>(m_object4ac0)->sub_1405346c0(context);
        Sprite::System::DrawQueued(context);
        device->SetCullMode(static_cast<Eva::EmCullMode>(2));
        device->PopPriority();
    }
}

void MainSystem::JobDrawHudBack(Job::HandlePrefix* job) {
    if (m_value6f28 || !m_hud4a58 || (m_session7c.m_value44 && m_valued528)) return;
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    for (int i = 0; i < 0x82; ++i) {
        device->ApplyPriority();
        HUD->sub_1401b4270(context, i);
    }
    device->PopPriority();
}

// Jobs: draw a fighter, for each of the parts of the picture it is in.
void MainSystem::JobDrawMob(Job::HandlePrefix* job) {
    Mob* mob = static_cast<Mob*>(job->GetTarget());
    if (!mob) return;
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(28);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    if (!Common::GameRenderPass::IsRenderingEnable() || m_value6f28) {
    } else {
        mob->vf45(context);
    }
    device->PopPriority();
    device->ApplyPriority();
    mob->vf50(context);
}

#define DRAW_MOB(name, sub_scene, draw)                                                                                    \
    void MainSystem::name(Job::HandlePrefix* job) {                                                                        \
        Mob* mob = static_cast<Mob*>(job->GetTarget());                                                                    \
        if (!mob) return;                                                                                                  \
        Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());                         \
        Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();                                           \
        if (pass && !m_value6f28) {                                                                                        \
            pass->CallRenderPassSubSceneProcedure(context, static_cast<Common::RenderPassSubSceneId>(sub_scene), draw, mob); \
        }                                                                                                                  \
    }

DRAW_MOB(JobDrawMob2, 2, DrawMob2)
DRAW_MOB(JobDrawMob1, 1, DrawMob1)
DRAW_MOB(JobDrawMob7, 7, DrawMob7)
DRAW_MOB(JobDrawMob20, 20, DrawMob20)
DRAW_MOB(JobDrawMob22, 22, DrawMob22)
DRAW_MOB(JobDrawMob21, 21, DrawMob21)
DRAW_MOB(JobDrawMob3, 3, DrawMob3)

void MainSystem::JobDrawPause(Job::HandlePrefix* job) {
    if (!m_pause4a90) return;
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(0xffffe);
    device->ApplyPriority();
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    sub_140790710()->vf36(context->GetGeDevice());
    PAUSE->sub_14016edf0(context);
    sub_140790710()->vf37(context->GetGeDevice());
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    device->PopPriority();
}

void MainSystem::JobDrawStage(Job::HandlePrefix* job) {
    if (m_value6f28 == 1 || !m_stage4a68 || static_cast<int>(g_141587a58.size()) <= 0) return;
    MainSystemMapView* map = static_cast<MainSystemMapView*>(g_141587a58[0]);
    if (!map || !map->m_object70) return;
    if ((m_session7c.IsTimeStopMode() && m_valued558 == 1) || !(~(m_flags24 >> 13) & 1) || (m_flags24 & 0x10000)) {
        CameraManager* camera = CameraManager::GetInstancePtr();
        if (camera && camera->IsDivided()) {
            MassPtcl::MassiveParticlesInterface* particles = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
            if (particles) particles->RequestSkipRender();
        }
        return;
    }
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(30);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    Common::LightingInterface::GetInstancePtr()->Apply(context, 1, Eva::EmMathConst::vW, 0, 0);
    STAGE->sub_140267f60(context, job);
    if (m_db4a70) {
        device->PushPriority();
        device->SetPrioritySubScene(34);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(1));
        device->ApplyPriority();
        static_cast<MainSystemDb*>(m_db4a70)->sub_1401f4480(context);
        device->PopPriority();
        device->ApplyPriority();
    }
    if (m_session7c.Func0928D0()) {
        device->PushPriority();
        device->SetPrioritySubScene(34);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(1));
        device->ApplyPriority();
        EFFECT_JOBS->sub_1401a1d10(context);
        device->PopPriority();
        device->ApplyPriority();
    }
    device->PopPriority();
}

void DrawMob1(Eva::EmDrawContext* context, void* user) {
    Mob* mob = static_cast<Mob*>(user);
    if (!mob) return;
    const int index = mob->GetIndex();
    Common::Scene::GetInstancePtr()->ApplyCharaEdgeParam(context, index, index, index);
    mob->vf47(context);
}

void MainSystem::DrawStageShadow(Eva::EmDrawContext* context) {
    reinterpret_cast<MainSystemStageJobs*>(GetInstancePtr()->m_stage4a68)->sub_140268090(context);
}

void MainSystem::DrawShadows(Eva::EmDrawContext* context) {
    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    if (desc.unk0c > 0) {
        MainSystem* battle = GetInstancePtr();
        if (battle->m_value6f28 == 1) return;
        for (int i = 0; i < 14; ++i) {
            if (battle->m_players3a58[i]) battle->m_players3a58[i]->vf46(context);
        }
        reinterpret_cast<MainSystemStageJobs*>(battle->m_stage4a68)->sub_1402681c0(context);
    }
}

void MainSystem::DrawStageLate(Eva::EmDrawContext* context) {
    reinterpret_cast<MainSystemStageJobs*>(GetInstancePtr()->m_stage4a68)->sub_1402680c0(context);
}

void DrawMob20(Eva::EmDrawContext* context, void* mob) {
    if (mob) static_cast<Mob*>(mob)->vf51(context);
}

void DrawMob22(Eva::EmDrawContext* context, void* mob) {
    if (mob) static_cast<Mob*>(mob)->vf53(context);
}

void DrawMob21(Eva::EmDrawContext* context, void* mob) {
    if (mob) static_cast<Mob*>(mob)->vf52(context);
}

void DrawMob3(Eva::EmDrawContext* context, void* mob) {
    if (mob) static_cast<Mob*>(mob)->vf49(context);
}

void MainSystem::DrawEffects(Eva::EmDrawContext* context) {
    MainSystem* battle = GetInstancePtr();
    if (battle->m_value6f28 == 1) return;
    if (battle->m_db4a70) static_cast<MainSystemDb*>(battle->m_db4a70)->sub_1401f3650(context);
    if (battle->m_session7c.Func0928D0()) reinterpret_cast<MainSystemSubD5E0Jobs*>(&battle->m_subd5e0)->sub_1401a1d10(context);
}

void MainSystem::DrawStageLast(Eva::EmDrawContext* context) {
    MainSystem* battle = GetInstancePtr();
    if (battle->m_value6f28 == 1) return;
    if (battle->m_session7c.IsTimeStopMode() && battle->m_valued558 == 1) return;
    if (!(~(battle->m_flags24 >> 13) & 1) || (battle->m_flags24 & 0x10000)) return;
    reinterpret_cast<MainSystemStageJobs*>(battle->m_stage4a68)->sub_1402684b0(context);
}

// Everyone forgets the fighters that left.
void MainSystem::ForgetMobs() {
    const unsigned int count = m_left4a38.m_count0c;
    if (count < 1) return;
    for (unsigned int i = 0; i < count; ++i) m_left4a38.m_data00[i]->vf03(m_left4a38.m_data00[i]);
    for (unsigned int i = 0; i < count; ++i) {
        Mob* left = m_left4a38.m_data00[i];
        const int index = left->m_index44;
        for (int k = 0; k < 14; ++k) {
            if (m_players3a58[k]) m_players3a58[k]->vf03(left);
        }
        NETWORK->sub_1401fdcf0(left);
        Hit::GetInstancePtr()->ForgetMob(left);
        reinterpret_cast<MainSystemSub4B40Jobs*>(&m_sub4b40)->sub_140174880(left);
        reinterpret_cast<MainSystemSub4C80Jobs*>(&m_sub4c80)->sub_14017b3e0(left);
        reinterpret_cast<MainSystemSub4D78Jobs*>(&m_sub4d78)->sub_14014fdf0(left);
        reinterpret_cast<CombinationManager*>(&m_sub4dc8)->Forget(left);
        VFX_JOBS->sub_140963930(&left->m_vfx9e0, -1, -1);
        Shot::Manager::GetInstancePtr()->Update(left, 0);
        m_heldDamage4b08[index] = 0.0f;
    }
}

// Opens the pause when the window or the pad is lost.
int MainSystem::IsPauseBlocked() {
    if (sub_140155dd0()) return 0;
    if (!Afx::IFramework::GetInstance()->vf52() && !(m_flags24 & 1)) {
        PAUSE->sub_14016f0b0(9);
        return 1;
    }
    const int lost = ao::System::GetInstance()->IsSystemUiActive();
    if (lost && !(m_flags24 & 1)) {
        if (!m_session7c.m_split2c && !m_session7c.m_value40 && !m_session7c.m_value44) {
            Mob* mob = reinterpret_cast<CombinationBattle*>(this)->GetLocalMob();
            if (mob) {
                mob->GetPad();
                m_pauseMobd180 = mob;
                PAUSE->m_padf0 = 9;
                PAUSE->sub_14016f0b0(9);
                m_pauseScreend188 = 0;
            }
        } else {
            Mob* mobs[2] = {GetScreenMob(0), GetScreenMob(1)};
            const int count = m_session7c.m_value40 ? 1 : 2;
            for (int i = 0; i < count; ++i) {
                Mob* mob = mobs[i];
                if (!mob || mob->GetControlKind()) continue;
                const int pad = static_cast<MainSystemInputJobs*>(mob->GetPad())->m_pad130;
                if (IsPadState(pad, 0) || pad == 8) {
                    m_pauseMobd180 = mobs[i];
                    const int used = GetInputPads(Common::InputMgr::GetInstancePtr())[i].m_pad00;
                    PAUSE->m_padf0 = used;
                    PAUSE->sub_14016f0b0(used);
                    m_pauseScreend188 = i;
                    break;
                }
            }
        }
    }
    return lost;
}

// Someone who only watches changes the camera: over one fighter, over the other, or free.
void MainSystem::UpdateWatching() {
    if (!m_session7c.m_online30 || (m_flags24 & 1)) return;
    if (!(m_flags24 & 0x20000)) {
        Common::InputMgr::KeyConfig& keys = Common::InputMgr::GetInstancePtr()->GetScanKeys(0);
        if ((sub_1402eef80(0x10000) == 1 || sub_1402ed9e0(reinterpret_cast<int*>(&keys)[7])) ) {
            if (!sub_140155dd0()) return;
            int first = -1;
            int second = -1;
            CheckSidesInline(&first, &second);
            MainSystemVfxJobs* vfx = VFX_JOBS;
            switch (m_watchModecbd0) {
            case 0:
                m_watchModecbd0 = 1;
                WatchOnly(first);
                break;
            case 1:
                m_watchModecbd0 = 2;
                WatchOnly(second);
                vfx->sub_140963930(&GetInstancePtr()->GetMob(first)->m_vfx9e0, 0x400, -1);
                break;
            case 2: {
                m_watchModecbd0 = 0;
                MainSystem* battle = GetInstancePtr();
                Mob* mob = battle->GetMob(first);
                Mob* other = battle->GetMob(second);
                CameraManager::GetInstancePtr()->SetSubject(mob);
                CameraManager::GetInstancePtr()->SetLocalTarget(other);
                CameraManager::GetInstancePtr()->SetCamera(5, CameraFixed(0));
                CameraManager::GetInstancePtr()->RemoveFlags(0x10);
                vfx->sub_140963930(&GetInstancePtr()->GetMob(second)->m_vfx9e0, 0x400, -1);
                break;
            }
            }
        }
    }
    if (!m_session7c.m_online30) return;
    if (!m_session7c.IsPlaying() && GetLocalKind() == 3) return;
    const unsigned int frames = m_watchFramescbd4 + 1;
    m_watchFramescbd4 = frames;
    if (frames % 10) return;
    m_watchFramescbd4 = 0;
    for (unsigned int i = 0; i < 14; ++i) {
        Mob* mob = GetInstancePtr()->GetMob(i);
        if (!mob || !mob->IsFlag78Bit18()) continue;
        Eva::EmVector target;
        CameraManager::GetInstancePtr()->GetDefaultVector030(&target);
        NeSystemCamera::GetInstancePtr()->Request(i, target.x, target.y, target.z);
    }
}

void MainSystem::JobEvent(Job::HandlePrefix* job) {
    if (m_state4a80) EVENT->sub_14018a130(Common::GetFrameDelta());
}

// What a player who only watches looks at next.
struct MainSystemNextSubject {
    void Select(int forward);                  // 0x140152ad0
    CameraManager* m_camera00;
    MainSystem* m_battle08;
    Mob** m_local10;
};

void MainSystemNextSubject::Select(int forward) {
    const int step = forward ? 1 : -1;
    int index = m_camera00->GetSubject()->GetIndex();
    for (int i = 0; i < 14; ++i) {
        index += step;
        index = index < 0 ? 13 : index;
        index = index < 14 ? index : 0;
        int leaving = 0;
        if (g_14157f2b8->m_mode14 == 1 && m_battle08->m_players3a58[index] && g_1415681b8) {
            MainSystemQuest* quest = g_1415681b8;
            MainSystemCastView* cast = static_cast<MainSystemCastView*>(GetEventMob(m_battle08->m_players3a58[index]));
            if (cast && cast->IsLeaving() && reinterpret_cast<MainSystemQuestJobs*>(quest)->sub_14007e850(CallEvent(cast, 0x2a8 / 8))) leaving = 1;
        }
        Mob* mob = m_battle08->m_players3a58[index];
        if (!mob || mob == *m_local10) continue;
        if (!m_battle08->IsSameSide((*m_local10)->GetIndex(), mob->GetIndex())) continue;
        if (!m_battle08->Func156210((*m_local10)->GetIndex(), mob->GetIndex())) continue;
        if (m_battle08->m_players3a58[index]->vf65() || leaving) continue;
        m_camera00->SetSubject(m_battle08->m_players3a58[index]);
        return;
    }
}

// Job: moves the camera.
void MainSystem::JobCamera(Job::HandlePrefix* job) {
    CameraManager* camera = CameraManager::GetInstancePtr();
    const float dt = Common::GetFrameDelta();
    UpdateWatching();
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    if (m_value6f28) return;
    int locked = 0;
    int down = 0;
    if (g_14157f2b8->m_mode14 == 1 && m_state4a80 && EVENT->m_kind34 == 1) locked = 1;
    Mob* mob = GetLocalMob();
    if (mob) {
        const int state = mob->m_sub11d0.m_state3f0;
        if (state == 0xf || state == 0x53 || state == 0x54) down = 1;
        if (mob->vf62() && down && !camera->GetIndex(nullptr) && !locked) {
            MainSystemHudCast* cast = HUD->sub_1401b4e20(0);
            int shown = 0;
            if (cast) {
                switch (cast->GetValueC4()) {
                case 1:
                case 2:
                    shown = 1;
                    break;
                }
            }
            if (!shown) {
                MainSystemButton** pads = static_cast<MainSystemButton**>(mob->GetPad());
                MainSystemNextSubject next = {camera, this, &mob};
                if (!m_session7c.m_value44) {
                    if (pads[1] && pads[1]->vf06()) next.Select(1);
                    if (pads[0] && pads[0]->vf06()) next.Select(0);
                    if (pads[5] && pads[5]->vf06()) camera->SetSubject(mob);
                }
            }
            Mob* subject = camera->GetSubject();
            if (subject) {
                if (!Func156210(mob->m_index44, subject->m_index44)) camera->SetSubject(mob);
                if (g_14157f2b8->m_mode14 == 1 && mob != subject && g_1415681b8) {
                    MainSystemCastView* cast2 = static_cast<MainSystemCastView*>(GetEventMob(subject));
                    if (cast2 && (cast2->m_flags2f8 & 0x80000)) camera->SetSubject(mob);
                }
            }
        }
    }
    if (!m_session7c.IsTimeStopMode() && (!&m_sub58 || m_sub58.Func0431E0() == -1) && !m_session7c.m_value44 && mob && !mob->IsFlag78Bit18()) {
        Mob* subject = camera->GetSubject();
        if (subject && subject->m_index44 != mob->m_index44) camera->SetSubject(mob);
    }
    camera->Update(dt);
    camera->Calculate();
}

// Job: a fighter acts and moves.
void MainSystem::JobMove(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    Mob* mob = static_cast<Mob*>(job->GetTarget());
    if (!mob) return;
    if (Func156120(mob)) {
        if (m_session7c.IsTimeStopMode() == 1 && mob->GetValue6560()) {
            const float dt = Common::GetFrameDelta();
            mob->vf37(dt);
            MainSystemAnimation* animation = static_cast<MainSystemAnimation*>(reinterpret_cast<void*>(mob->m_body4d8->vf104(-1)));
            if (animation) animation->Calculate(dt * 60.0f);
            mob->Action().AdvanceFrameVoid(dt);
            if (mob->GetFpfValue()) FPF_Operator::ApplyLoaded(mob);
        } else {
            mob->vf38(0.0f);
        }
    } else {
        const float dt = Common::GetFrameDelta();
        mob->vf37(dt);
        mob->vf38(dt);
    }
    if (!HUD->m_part1b160.sub_1401c75e0(mob->m_index44)) mob->vf42();
}

void MainSystem::JobAfterPose(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    Mob* mob = static_cast<Mob*>(job->GetTarget());
    if (!mob) return;
    mob->vf41();
    if (MISSIONS) MISSIONS->sub_140122490(mob);
}

void MainSystem::JobPose(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    Mob* mob = static_cast<Mob*>(job->GetTarget());
    if (!mob) return;
    if (Func156120(mob)) {
        mob->vf41();
    } else {
        mob->vf40();
    }
}

// Job: fighters that hold each other move together.
void MainSystem::JobGrabs(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] && m_players3a58[i]->m_sub11d0.m_state3f0 == 0x33) m_players3a58[i]->m_sub_a10.MoveTogether();
    }
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] && m_players3a58[i]->m_sub11d0.m_state3f0 == 0x34) reinterpret_cast<MainSystemMobA10*>(&m_players3a58[i]->m_sub_a10)->sub_14001f580();
    }
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i]) reinterpret_cast<MainSystemMobB10*>(&m_players3a58[i]->m_sub_b10)->sub_14010a280();
    }
}

void MainSystem::JobAfterMove(Job::HandlePrefix* job) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    const float dt = Common::GetFrameDelta();
    if (dt != 0.0f) {
        Mob* mob = static_cast<Mob*>(job->GetTarget());
        if (mob) mob->vf39(dt);
    }
}

void MainSystem::JobControl(Job::HandlePrefix* job) {
    if (!job) return;
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    Mob* mob = static_cast<Mob*>(job->GetTarget());
    if (!mob) return;
    MainSystemControl* control = m_controls3b40[static_cast<unsigned int>(mob->m_index44)];
    if (!control) return;
    if (!(m_session7c.IsTimeStopMode() && mob->GetValue6560()) && Func156120(mob)) return;
    if (mob->IsRemote()) return;
    control->vf03();
}

void MainSystem::JobStats(Job::HandlePrefix* job) {
    reinterpret_cast<MainSystemStatsJobs*>(g_14157f0b8)->sub_140179f70();
    reinterpret_cast<MainSystemStatsJobs*>(g_14157f0b8)->sub_14017a620();
}

// Job: moves what is shown over the picture.
void MainSystem::JobHud(Job::HandlePrefix* job) {
    if ((!&m_sub58 || m_sub58.Func0431E0() == -1) && !sub_140155dd0() && (m_flags24 & 1)) return;
    if (!m_hud4a58) return;
    CameraManager* manager = CameraManager::GetInstancePtr();
    Eva::EmCamera* camera = manager->GetCamera();
    if (!camera) return;
    manager->GetIndex(nullptr);
    const int local = m_session7c.GetLocalIndex();
    if (static_cast<unsigned int>(local) >= 14 || !m_players3a58[local]) return;
    if (!m_session7c.IsTimeStopMode() && !manager->GetSubject()) return;
    const Eva::EmMatrix& projection = camera->GetProjectionMatrix();
    const Eva::EmMatrix& view = camera->GetViewMatrix();
    HUD->sub_1401b9290(Common::GetFrameDelta(), &projection, &view);
    HUD->sub_1401b9fc0(Common::GetFrameDelta());
    Mob* mob = m_players3a58[local];
    if (mob) {
        mob->m_flags78 &= ~0x80u;
        MainSystemHudCast* cast = HUD->sub_1401b4e20(0);
        if (cast) {
            switch (cast->GetValueC4()) {
            case 1:
            case 2:
                mob->m_flags78 |= 0x80;
                break;
            }
        }
    }
    if (m_object4a60) {
        const float dt = Common::GetFrameDelta();
#define SUB4A60 (reinterpret_cast<MainSystemSub4A60Jobs*>(m_object4a60))
        SUB4A60->sub_1401ec460(dt);
        SUB4A60->sub_1401ec9e0(dt);
        SUB4A60->sub_1401eb310(dt);
        SUB4A60->sub_1401eb9b0(dt);
        SUB4A60->sub_1401eb380(dt);
        SUB4A60->sub_1401ec190(dt);
        SUB4A60->sub_1401ec4e0(dt);
    }
}

void MainSystem::JobDb(Job::HandlePrefix* job) {
    if (m_db4a70) static_cast<MainSystemDb*>(m_db4a70)->sub_1401f4870(Common::GetFrameDelta());
}

static __forceinline void WatchMob(Mob* mob) {
    CameraManager::GetInstancePtr()->SetSubject(mob);
    CameraManager::GetInstancePtr()->SetLocalTarget(nullptr);
    CameraManager::GetInstancePtr()->AddFlags(0x40, 0.0f, 0.0f);
    CameraManager::GetInstancePtr()->SetCamera(0, CameraFixed(0x1999));
    CameraManager::GetInstancePtr()->ResetDefault();
    CameraManager::GetInstancePtr()->AddFlags(0x10, 0.0f, 0.0f);
    CameraManager::GetInstancePtr()->Snap();
}

__forceinline void MainSystem::WatchOnly(int index) { WatchMob(GetInstancePtr()->GetMob(index)); }

__forceinline void MainSystem::CheckSidesInline(int* first, int* second) {
    if (!m_session7c.m_online30) return;
    MainSystemRoom* room = g_141568310->GetRoom();
    for (unsigned int i = 0; i < 14; ++i) {
        switch (room->GetMemberKind(i)) {
        case 1:
            *first = i;
            break;
        case 2:
            *second = i;
            break;
        }
    }
}

static __forceinline void GetPostFxState(PostFx::PostFxStateMgrYebis* states, PostFx::PostFxState_Yebis& state, unsigned int screen) {
    if (states->m_states && screen < states->m_screen_num) state = states->m_states[screen];
}
static __forceinline void SetPostFxState(PostFx::PostFxStateMgrYebis* states, const PostFx::PostFxState_Yebis& state, unsigned int screen) {
    if (states->m_states && screen < states->m_screen_num) states->m_states[screen] = state;
}

// Ends a special attack during which the others stand still: the picture gets its colours back (GUESS).
void MainSystem::EndSsp() {
    m_flags24 &= ~0x100u;
    m_moving4af8 = nullptr;
    m_movingTime4af0 = 0.0f;
    m_movingMask4b00 = 0;
    PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetStateMgr();
    if (!states) return;
    const unsigned int count = states->m_screen_num;
    PostFx::PostFxState_Yebis state;
    for (unsigned int i = 0; i < count; ++i) {
        GetPostFxState(states, state, i);
        state.u08 = 0;
        state.uc0 = 1.0f;
        SetPostFxState(states, state, i);
    }
}

// Job: the pads and the computer players of a frame, and the special attacks during which the others stand still.
void MainSystem::JobInput(Job::HandlePrefix* job) {
    for (int i = 0; i < 14; ++i) {
        MainSystemControl* control = m_controls3b40[i];
        if (control && !(control->m_mob08 && control->m_mob08->IsRemote())) m_controls3b40[i]->vf02();
    }
    for (int i = 0; i < 14; ++i) {
        if (m_inputs3ad0[i]) reinterpret_cast<MainSystemInputJobs*>(m_inputs3ad0[i])->sub_1401fbe40();
    }
    for (int i = 0; i < 14; ++i) {
        MainSystemControl* control = m_controls3b40[i];
        if (!control || (control->m_mob08 && control->m_mob08->IsRemote()) || control->GetKind()) continue;
        MainSystemInputJobs* input = m_controls3b40[i]->m_inputd48;
        if (!input) continue;
        for (int j = 0; j < 14; ++j) {
            MainSystemInputJobs* other = reinterpret_cast<MainSystemInputJobs*>(m_inputs3ad0[j]);
            if (input == other) {
                other->sub_1401fbfe0();
                break;
            }
        }
    }
    CameraManager* camera = CameraManager::GetInstancePtr();
#define SSP_QUEUE (reinterpret_cast<MainSystemSub4B40Jobs*>(&m_sub4b40))
    if (m_movingTime4af0 > 0.0f) {
        if (!(m_flags24 & 0x100) && GetLocalMobInline() != m_moving4af8) {
            CameraSsp* ssp = static_cast<CameraSsp*>(camera->GetSlot(3));
            CameraSsp::StartParam param;
            param.m_subject08 = m_players3a58[m_session7c.GetLocalIndex()];
            param.m_target10 = m_moving4af8;
            param.m_duration18 = static_cast<int>((m_movingTime4af0 - 20.0f) * 65536.0f);
            ssp->Start(&param);
            camera->BlendTo(ssp, CameraFixed(0xf0000));
        }
        PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetStateMgr();
        if (states) {
            PostFx::PostFxState_Yebis state;
            unsigned int screen = 0;
            if (m_session7c.m_split2c) {
                unsigned int count = 1;
                Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
                if (pass) {
                    Common::GameRenderPassStateMgr* screens = pass->GetGRPStateMgr();
                    if (screens) count = screens->GetRenderingScreenNum();
                }
                screen = static_cast<unsigned int>(m_moving4af8->m_index44) % count;
            }
            GetPostFxState(states, state, screen);
            state.u08 = 1;
            state.uc0 = m_movingTime4af0 > 60.0f ? 0.6f : 1.0f - m_movingTime4af0 * (0.4f / 60.0f);
            SetPostFxState(states, state, screen);
        }
        const float frames = Common::GetFrameDelta() * 60.0f;
        m_flags24 |= 0x100;
        m_moving4b00 |= m_value4b04;
        m_value4b04 = 0;
        m_movingTime4af0 -= frames;
    } else if (SSP_QUEUE->sub_1401745d0()) {
        m_moving4af8 = SSP_QUEUE->sub_140174510();
        m_movingTime4af0 = SSP_QUEUE->sub_140174550();
        m_flags24 |= 0x100;
        m_movingMask4b00 = 0;
    } else if (m_flags24 & 0x100) {
        EndSsp();
        SSP_QUEUE->sub_140174500();
        CameraSsp* ssp = static_cast<CameraSsp*>(camera->GetSlot(3));
        ssp->Stop(0);
    }
    if (m_session7c.m_value44) camera->UpdatePhoto(Common::GetFrameDelta());
}

// Job: the light, the camera and the shadow of the scene.
void MainSystem::JobScene(Job::HandlePrefix* job) {
    Common::LightingInterface::GetInstancePtr()->Update();
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    unsigned int screen = 0;
    if (Common::GameRenderPass::GetInstancePtr()) screen = Common::GameRenderPass::GetInstancePtr()->GetDevidedScreenIndex();
    CameraManager* camera = CameraManager::GetInstancePtr();
    scene->SetMainCamera(camera->GetCamera(screen));
    scene->SetMainPrevCamera(static_cast<Eva::EmCamera*>(camera->GetSystem08(screen)));
    if (Common::IsLastFrameworkFrame()) {
        MainSystemResources* resources = g_141568248;
        if (resources) {
            Common::ShadowParam shadow;
            scene->GetShadowParam(shadow);
            resources->sub_1402d4fa0(&shadow);
        }
    }
}

// Jobs: the stage goes on, unless all but one stand still.
void MainSystem::JobStageOpen(Job::HandlePrefix* job) {
    if (!(m_flags24 & 0x100)) {
        MainSystemStageJobs* stage = static_cast<MainSystemStageJobs*>(job->GetTarget());
        if (!stage) return;
        void* section = Common::JobManager::GetInstancePtr()->GetSection(11);
        if (section) stage->sub_14026bc70(section);
    }
}

void MainSystem::JobStageFrame(Job::HandlePrefix* job) {
    if (m_flags24 & 0x100) return;
    MainSystemStageJobs* stage = static_cast<MainSystemStageJobs*>(job->GetTarget());
    if (!stage) return;
    if (stage->m_id928 == 42) {
        JobScene(job);
        stage->sub_14026abd0(job);
    } else {
        void* section = Common::JobManager::GetInstancePtr()->GetSection(20);
        if (section) stage->sub_14026aad0(section);
    }
}

struct MainSystemResultJobs {
    void sub_140231940(float dt);
};
struct MainSystemMessages {
    void sub_140194380(int kind, int index);
};
struct MainSystemTalk {
    unsigned char unk000[0x204];
    int m_state204;
};
struct MainSystemTalks {
    MainSystemTalk* sub_140804860();
};
struct MainSystemClock {
    void sub_14017ab30(int a, int b);
};
struct MainSystemSubD538Jobs {
    void sub_14001f580();              // folded, does nothing
};
struct MainSystemSkillEntry {
    unsigned char unk00[0x36];
    short m_arg36;
    short m_aura38;
    short m_skills3a[3];
};
struct MainSystemTargetList {
    int GetCount() const;                      // 0x1401131a0
    const char* GetName() const;               // 0x14004b9b0
};
static inline MainSystemTargetList* GetTargets(void* cast) {
    return reinterpret_cast<MainSystemTargetList*>(static_cast<unsigned char*>(cast) + 0x40);
}
int sub_1408159f0();
// The screens of a battle with two players: whose picture shows which fighter (GUESS: names).
struct MainSystemMobScreen {
    unsigned char unk0000[0x2020];
    Mob* m_other2020;
    int m_state2028;
    unsigned char unk202c[0x108];
    int m_state2134;
    unsigned char unk2138[8];
    int m_shown2140;
    int m_changed2144;
};
// The game tests the low byte of some masked flags.
static inline unsigned char LowByte(const unsigned int& value) { return *reinterpret_cast<const unsigned char*>(&value); }
static inline int IsHeldBit(Mob* mob) {
    return LowByte(*reinterpret_cast<unsigned int*>(reinterpret_cast<unsigned char*>(mob) + 0x4b0) & 8);
}

__forceinline int MainSystem::GetLocalKindInline() {
    MainSystemRoom* room = g_141568310->GetRoom();
    return room->GetMemberKind(m_session7c.GetLocalIndex());
}

// Whether the clocks of the fight run (GUESS).
__forceinline int MainSystem::IsRunning() {
    if (!(m_flags24 & 0x40)) return 0;
    if (!(m_session7c.m_online30 && !m_session7c.IsPlaying() && GetLocalKindInline() == 3) && (m_flags24 & 1)) return 0;
    if (g_141568230 && g_141568230->IsDrawable()) return 0;
    if (g_1415681e0 && g_1415681e0->GetPadIndex()) return 0;
    if (g_1415681b8 && g_1415681b8->m_flagsc8.Is(2)) return 0;
    return 1;
}

// Job: starts a frame.
void MainSystem::JobUpdate(Job::HandlePrefix* job) {
    m_pauseWanted4acc = 1;
    const float dt = Common::GetFrameDelta();
    reinterpret_cast<MainSystemClock*>(&m_sub58)->sub_14017ab30(1, 1);
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (pass && Common::IsLastFrameworkFrame()) pass->FlipDividedScreenFrame();
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    for (int i = 0; i < 14; ++i) {
        if (!m_players3a58[i] || !m_players3a58[i]->vf62() || IsHeldBit(m_players3a58[i])) continue;
        if (m_valued138) static_cast<MainSystemMessages*>(m_valued138)->sub_140194380(5, i);
        for (int j = 0; j < 14; ++j) {
            if (i != j && m_players3a58[j]) m_players3a58[j]->vf62();
        }
        m_watched3ac8 = m_players3a58[i];
    }
    for (int i = 0; i < 14; ++i) {
        if (m_readyd56c[i] && m_objectd550) m_objectd550->sub_140190980();
        m_readyd56c[i] = 0;
    }
    if (Common::Scene::GetInstancePtr()) Common::Scene::GetInstancePtr()->GetGrassActionManager().Update();
    if (m_session7c.m_split2c) {
        Mob* mobs[2] = {GetScreenMob(0), GetScreenMob(1)};
        CameraManager::GetInstancePtr()->GetSubject();
        for (int i = 0; i < 2; ++i) {
            const int next = 1 - i;
            Mob* mob = mobs[1 - next];
            if (!mob || static_cast<unsigned int>(next) > 1) continue;
            Mob* other = mobs[next];
            if (!other || mob->vf62() || other->vf62()) continue;
            MainSystemMobScreen* screen = reinterpret_cast<MainSystemMobScreen*>(mob);
            if (other == mob) {
                screen->m_state2134 = -1;
                screen->m_other2020 = nullptr;
                screen->m_state2028 = -1;
                screen->m_shown2140 = 0;
            } else {
                screen->m_shown2140 = 1;
                screen->m_changed2144 = 1;
                screen->m_state2134 = 0;
                screen->m_other2020 = other;
                screen->m_state2028 = 0;
            }
        }
    }
    if (dt > 0.0f) {
        SSP_QUEUE->sub_140174d70();
        reinterpret_cast<MainSystemSub4C80Jobs*>(&m_sub4c80)->sub_14017b4f0(dt);
        reinterpret_cast<MainSystemSub4D78Jobs*>(&m_sub4d78)->sub_140150100();
        reinterpret_cast<MainSystemSub4DC8Jobs*>(&m_sub4dc8)->sub_14014f870();
    }
    if (m_session7c.Func0928D0()) EFFECT_JOBS->sub_14001f580(dt);
    if (IsRunning() && m_portraits4ab8) reinterpret_cast<MainSystemPortraitJobs*>(m_portraits4ab8)->sub_140069db0(dt);
    int talking = 0;
    MainSystemTalks* talks = *reinterpret_cast<MainSystemTalks**>(reinterpret_cast<unsigned char*>(g_1415681b8) + 0x940);
    if (talks) {
        MainSystemTalk* talk = talks->sub_140804860();
        if (talk) talking = talk->m_state204 == 2;
    }
    if (IsRunning() && !m_valued130 && !talking) {
        reinterpret_cast<MainSystemInputMgr*>(Common::InputMgr::GetInstancePtr())->sub_1402f36d0();
    } else {
        reinterpret_cast<MainSystemInputMgr*>(Common::InputMgr::GetInstancePtr())->sub_1402f40e0();
    }
    if (m_objectd538) reinterpret_cast<MainSystemSubD538Jobs*>(m_objectd538)->sub_14001f580();
    MainSystemSub4EF0Jobs* gauge = reinterpret_cast<MainSystemSub4EF0Jobs*>(&m_sub4ef0);
    if (gauge) {
        int ready[3];
        for (unsigned int i = 0; i < 3; ++i) {
            if (!i) continue;
            const float time = m_sub58.sub_14017aad0();
            ready[i] = gauge->sub_14016e5a0(i) && !gauge->sub_14016e640(i, time) ? 1 : 0;
            HUD->sub_1401b8670(i, ready[i]);
        }
        if (g_14157f2b8->m_mode14 == 1) {
            MainSystemQuest* quest = g_1415681b8;
            if (quest) {
                for (int i = 0; i < 3; ++i) {
                    if (!i || !ready[i] || m_valuesd52c[i]) continue;
                    const int index = gauge->sub_14016e420(i);
                    if (index == -1) continue;
                    MainSystemCastView* cast = static_cast<MainSystemCastView*>(quest->GetListEntry(index));
                    MainSystemCastView* own = quest->m_list960 ? static_cast<MainSystemCastView*>(reinterpret_cast<MainSystemQuestJobs*>(quest->m_list960)->sub_1407e3290()) : nullptr;
                    if (!cast || !own) continue;
                    const unsigned int flags = cast->m_flags2f8;
                    const unsigned int ownFlags = own->m_flags2f8;
                    const int side = CallEvent(own, 0x2b8 / 8);
                    if (CallEvent(cast, 0x2b8 / 8) == side && !((flags >> 19) & 1) && !((ownFlags >> 19) & 1)) continue;
                    if (gauge->sub_14016e610(i)) continue;
                    const int skill = GetTargets(cast)->GetCount();
                    int aura = 0;
                    int arg = 0;
                    int name = -1;
                    void* file = g_141568308->sub_14086aa60(7);
                    if (file) {
                        const MainSystemSkillEntry* entry = reinterpret_cast<const MainSystemSkillEntry*>(sub_14085f180(file, skill));
                        if (entry) {
                            aura = entry->m_aura38;
                            arg = entry->m_arg36;
                            int language = sub_1408159f0();
                            if (static_cast<size_t>(language) >= 3) language = 2;
                            name = entry->m_skills3a[language];
                        }
                    }
                    ShowSkill(i, name, arg);
                    HUD->sub_1401b74e0(index, aura);
                    gauge->sub_14016e720(i, 1);
                }
            }
        }
        m_valuesd52c[1] = ready[1];
        m_valuesd52c[2] = ready[2];
    }
    if (m_flags24 & 0x20000) reinterpret_cast<MainSystemResultJobs*>(m_result4a88)->sub_140231940(dt);
}

#define NEXT_JOB(section, method)               \
    {                                           \
        MonitorLock lock(m_monitor);            \
        ADD_JOB(section, method, nullptr);      \
        GetJobs()->Remove(job);                 \
    }

// Job: ends the battle once everything has gone out (GUESS).
void MainSystem::JobEnd(Job::HandlePrefix* job) {
    m_flags24 |= 0x10;
    if (LowByte(m_flags24 & 0x20)) NEXT_JOB(4, JobRestart);
}

struct MainSystemPairs {
    float* sub_140195f20(int index) const;
};
struct MainSystemFileTableView {
    unsigned char unk00[0x48];
    MainSystemPairs* m_pairs48;
};
// Has the values of two motors or volumes per kind (GUESS).
struct MainSystemLevels {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05(int kind, float first, float second);
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
};
extern MainSystemLevels* g_141568228;
static inline void SetLevels(MainSystemPairs* pairs, int index, int kind) {
    const float* pair = pairs->sub_140195f20(index);
    if (pair) g_141568228->vf05(kind, pair[0], pair[1]);
}
struct MainSystemRoomView {
    int sub_1408506c0();
};
struct MainSystemVfxReady {
    int sub_14019b3e0();
};
int sub_140818370();
const char* sub_1404c03d0(const char* kind);
int sub_140290000(const char* chara);
static inline int GetListCount(MainSystemQuest* quest) {
    if (!quest->m_list960) return 0;
    return quest->m_list960->GetCount();
}
static inline int IsPart(void* part, int kind) { return CallEvent(part, 0x90 / 8) == kind; }

// Job: once the files are there, builds the display and asks for the rest.
void MainSystem::JobInit(Job::HandlePrefix* job) {
    if (NETWORK->sub_1401fda40()) MainSystemNetworkJobs::sub_1401fd6d0();
    if (!(m_flags24 & 2) && !reinterpret_cast<MainSystemPortraitFacesJobs*>(g_14157f978)->sub_14022f0d0()) return;
    if (!reinterpret_cast<MainSystemFileTableJobs*>(g_141568318)->sub_1402957c0()) return;
    if (!reinterpret_cast<MainSystemVfxReady*>(dat_141568368)->sub_14019b3e0()) return;
    if (!(m_flags24 & 2)) {
        m_hud4a58 = reinterpret_cast<MainSystemHud*>(XG_NEW HudCockpit);
        if (m_hud4a58) {
            for (int i = 0; i < 14; ++i) {
                const int chara = m_session7c.m_players64[i].m_chara00;
                if (chara < 0) continue;
                HUD->sub_1401b80b0(chara);
                MainSystemSkill* skill = sub_140262880(8, GetInstancePtr()->m_session7c.m_players64[i].m_skillSet44);
                if (!skill) continue;
                const short* charas = &skill->m_value46;
                for (int j = 0; j < 3; ++j) {
                    if (charas[j] >= 0) HUD->sub_1401b80b0(charas[j]);
                }
            }
            MainSystemQuest* quest = g_1415681b8;
            for (int i = 0; GetListCount(quest) > i; ++i) {
                MainSystemCastView* cast = static_cast<MainSystemCastView*>(quest->GetListEntry(i));
                if (!cast) continue;
                if (quest->m_partA00 && IsPart(quest->m_partA00, 7) && !(cast->m_flags2f4 & 0x20)) continue;
                HUD->sub_1401b80f0(GetTargets(cast)->GetName());
            }
            HUD->sub_1401b80f0("TRX");
            std::list<int> charas = reinterpret_cast<MainSystemQuestJobs*>(quest)->sub_14080dbf0();
            for (std::list<int>::iterator it = charas.begin(); it != charas.end(); ++it) HUD->sub_1401b80b0(*it);
            if (sub_140818370()) {
                const int kind = reinterpret_cast<MainSystemRoomView*>(g_141568310->GetRoom())->sub_1408506c0();
                if (static_cast<unsigned int>(kind) <= 0x27) {
                    const char name = static_cast<char>(kind);
                    HUD->sub_1401b80b0(sub_140290000(sub_1404c03d0(&name)));
                }
            }
            if (m_session7c.m_kind0c == 60) {
                MainSystemRoom* room = g_141568310->GetRoom();
                if (room) {
                    int shown = room->Func850B40(0x8000);
                    if (!shown) {
                        switch (reinterpret_cast<MainSystemResetManager*>(room)->GetMode()) {
                        case 9:
                        case 10:
                        case 12:
                        case 13:
                        case 17:
                            shown = 1;
                            break;
                        }
                    }
                    if (shown) HUD->sub_1401b80f0("NP1");
                }
            }
            HUD->sub_1401b5250("data/ui");
            HUD->sub_1401b84f0(m_session7c.m_value40);
            HUD->sub_1401b8490(m_session7c.m_value44);
        }
    } else {
        HUD->sub_1401b84f0(m_session7c.m_value40);
        HUD->sub_1401b8490(m_session7c.m_value44);
        HUD->sub_1401b77a0();
    }
    if (!(m_flags24 & 2) && m_resources4a98) {
        Common::SceneResourceManager::LoadParameter parameter;
        parameter.type = 0;
        m_resources4a98->Request(parameter);
        parameter.type = 1;
        parameter.index = m_session7c.m_kind0c;
        m_resources4a98->Request(parameter);
        parameter.type = 2;
        m_resources4a98->Request(parameter);
        parameter.type = 3;
        parameter.index = -1;
        m_resources4a98->Request(parameter);
    }
    if (!(m_flags24 & 2) && m_grass4aa8) m_grass4aa8->Load();
    if (!(m_flags24 & 2)) {
        for (int i = 0; i < 14; ++i) LoadPlayer(i, &m_session7c.m_players64[i]);
    }
    reinterpret_cast<MainSystemFileTableJobs*>(g_141568318)->sub_140294a80();
    MainSystemPairs* pairs = reinterpret_cast<MainSystemFileTableView*>(g_141568318)->m_pairs48;
    g_141568228->vf09();
    SetLevels(pairs, 0, 3);
    SetLevels(pairs, 1, 4);
    SetLevels(pairs, 2, 5);
    SetLevels(pairs, 3, 6);
    SetLevels(pairs, 4, 7);
    SetLevels(pairs, 5, 8);
    MainSystemPhoto* photo = g_141568208;
    if (photo) {
        int offline = 1;
        if (g_141568310->GetRoom()->Func850B40(1)) offline = 0;
        int alone = m_session7c.m_split2c;
        alone = alone == 0 ? offline : 0;
        if (!alone) photo->sub_14001fa10();
    }
    if (m_object4ac0) reinterpret_cast<MainSystemSub4AC0Jobs*>(m_object4ac0)->sub_140534950("data", nullptr, nullptr);
    NEXT_JOB(2, JobInitWait);
}

// Jobs: wait until the players of an online battle are ready.
void MainSystem::JobSync(Job::HandlePrefix* job) {
    EFFECT_JOBS->sub_1401a3780(Common::GetFrameDelta());
    NEXT_JOB(2, JobSyncWait);
}

void MainSystem::JobSyncWait(Job::HandlePrefix* job) {
    if (!EFFECT_JOBS->sub_1401a2850()) {
        NETWORK->sub_1401fe410(3600);
        if (NetworkErrorManager::GetInstancePtr()->IsDisconnected()) NEXT_JOB(2, JobSyncFail);
    } else {
        NETWORK->sub_1401fe390();
        NEXT_JOB(2, JobSyncEnd);
    }
}

// Views for swapping two fighters and for loading over the network. GUESS: all names.
struct MainSystemHudSwitch {
    int sub_1401e0b10();
    void sub_1401e0fd0(int kind);
};
struct MainSystemHudSwap {
    void sub_1401b4160();
    void sub_1401b4240(int arg);
    int sub_1401b5d10();                       // loads the next part, whether all is there (GUESS)
    void sub_1401b84a0(int index, int on);
    void sub_1401b8db0(int index);
    unsigned char unk00000[0x1ba70];
    MainSystemHudSwitch m_part1ba70;
};
#define HUD_SWAP (reinterpret_cast<MainSystemHudSwap*>(m_hud4a58))
struct MainSystemTraining {
    int sub_140278550(int index);
};
extern MainSystemTraining* g_141568188;
struct MainSystemHypno {
    int sub_14007cf60();
};
struct MainSystemHookView {
    void sub_140070010();
    void sub_140070070(int skin);
    int sub_14006f880();                       // skin
    unsigned char unk00[0x20];
    MainSystemHypno m_part20;
};
static inline MainSystemHookView* GetHook(Mob* mob) { return reinterpret_cast<MainSystemHookView*>(mob->GetStatusHook()); }
struct MainSystemMobB10Swap {
    void sub_140106860();
};
struct MainSystemStatsSwap {
    void sub_1401777d0(int from, int to);
};
struct MainSystemSubD540Swap {
    void sub_140191e80();
};
struct MainSystemSubD548Swap {
    void sub_14018c410();
    void sub_14018e330(int from, int to);
    unsigned char unk00[0x178];
    int m_value178;
};
struct MainSystemPortraitsSwap {
    void sub_1400685f0(int index);
};
struct MainSystemNetworkLoad {
    static int sub_1401fdb60();                // folded
    int sub_1401fd680();                       // folded
    int sub_1401fe3d0();
    void sub_1401fe440();
    void sub_1401fe470();
    unsigned char unk00[0x50];
    int m_local50;
};
#define NETWORK_LOAD (reinterpret_cast<MainSystemNetworkLoad*>(g_14157f0b0))
struct MainSystemSubD5E0Load {
    void sub_1401a29d0();
    void sub_1401a2d20();
};
#define EFFECT_LOAD (reinterpret_cast<MainSystemSubD5E0Load*>(&m_subd5e0))
struct MainSystemPauseLoad {
    int sub_14016f0a0();                       // folded
};
struct MainSystemSub4AC0Load {
    int sub_140534df0();
};
struct MainSystemQuestSides {
    int sub_14080dba0(int cast);               // machine that controls a character (GUESS)
};
class MainSystemSwapCast {
public:
#define V(n) virtual void vf##n();
    V(00) V(01) V(02) V(03) V(04) V(05) V(06) V(07) V(08) V(09) V(10) V(11) V(12) V(13) V(14) V(15) V(16) V(17) V(18) V(19)
    V(20) V(21) V(22) V(23) V(24) V(25) V(26) V(27) V(28) V(29) V(30) V(31) V(32) V(33) V(34) V(35) V(36) V(37) V(38) V(39)
    V(40) V(41) V(42) V(43) V(44) V(45) V(46) V(47) V(48) V(49) V(50) V(51) V(52) V(53) V(54) V(55) V(56) V(57)
#undef V
    virtual void vf58(int cast, float health, float maxHealth, float ki, float maxKi, float stamina, float maxStamina);
};
void* QmlIdToEventCast(int id);

static __forceinline void ForgetTarget(MobTarget& target) {
    target.m_target_mode164 = -1;
    target.m_target050 = nullptr;
    target.m_part058 = 0;
}

__forceinline void MainSystem::ShowEveryone() {
    for (int i = 0; i < 14; ++i) {
        Mob* mob = GetMob(i);
        if (mob) mob->m_flags74 &= ~0x10u;
    }
}

// Two fighters change bodies: everything that belongs to the one who plays goes over to the other body.
void MainSystem::ChangeBody(int from, int to) {
    Mob* mob = m_players3a58[from];
    Mob* other = m_players3a58[to];
    if (!mob || !other) return;
    if (m_session7c.m_value44) {
        if (m_objectd548) reinterpret_cast<MainSystemSubD548Swap*>(m_objectd548)->sub_14018e330(from, to);
        return;
    }
    int keeps = 0;
    int otherKeeps = 0;
    if (m_session7c.m_value40) {
        MainSystemTraining* training = g_141568188;
        if (training) {
            if (mob->m_stats0b0.m_flags00 & 0x10) keeps = training->sub_140278550(mob->m_index44);
            if (other->m_stats0b0.m_flags00 & 0x10) otherKeeps = training->sub_140278550(other->m_index44);
        }
    }
    if (sub_1402900c0(mob->m_stats0b0.m_model0c) && (mob->m_stats0b0.m_flags00 & 0x10) && !keeps) mob->RevertForm(1, 0);
    if (sub_1402900c0(other->m_stats0b0.m_model0c) && (other->m_stats0b0.m_flags00 & 0x10) && !otherKeeps) other->RevertForm(1, 0);
    reinterpret_cast<MainSystemMobB10Swap&>(mob->m_sub_b10).sub_140106860();
    reinterpret_cast<MainSystemMobB10Swap&>(other->m_sub_b10).sub_140106860();
    if (m_hud4a58) {
        MainSystemHudSwitch* part = &HUD_SWAP->m_part1ba70;
        const int local = m_session7c.GetLocalIndex();
        if (local == from) {
            const int kind = m_kindsd5a4[to];
            if (part->sub_1401e0b10() != kind) part->sub_1401e0fd0(kind);
        } else if (local == to) {
            const int kind = m_kindsd5a4[from];
            if (part->sub_1401e0b10() != kind) part->sub_1401e0fd0(kind);
        }
    }

    const int local = m_session7c.GetLocalIndex();
    int shown = -1;
    std::swap(m_session7c.m_players64[from], m_session7c.m_players64[to]);
    if (local == from) {
        m_session7c.m_local1b84 = to;
        shown = from;
    } else if (local == to) {
        m_session7c.m_local1b84 = from;
        shown = to;
    }

    MobStatsB0 stats = mob->m_stats0b0;
    MobStatsB0 otherStats = other->m_stats0b0;
    std::swap(reinterpret_cast<int&>(stats.m_unknown178[0]), reinterpret_cast<int&>(otherStats.m_unknown178[0]));
    int partner = stats.m_partner300;
    if (static_cast<unsigned int>(partner) > 13) partner = mob->m_index44;
    int otherPartner = otherStats.m_partner300;
    if (static_cast<unsigned int>(otherPartner) > 13) otherPartner = other->m_index44;
    otherStats.m_partner300 = partner;
    stats.m_partner300 = otherPartner;
    mob->m_body4d8->Func173(otherPartner);
    other->m_body4d8->Func173(partner);
    reinterpret_cast<MainSystemStatsSwap*>(g_14157f0b8)->sub_1401777d0(partner, otherPartner);
    mob->m_stats0b0 = stats;
    other->m_stats0b0 = otherStats;

    if (g_14157f2b8->m_mode14 == 1) {
        int id = -1;
        int otherId = -1;
        void* record = GetEventMob(mob);
        if (record) id = CallEvent(record, 0x420 / 8);
        record = GetEventMob(other);
        if (record) otherId = CallEvent(record, 0x420 / 8);
        if (GetEventMob(mob)) {
            MainSystemSwapCast* cast = static_cast<MainSystemSwapCast*>(QmlIdToEventCast(id));
            if (cast) {
                cast->vf58(other->m_sub1fd0.m_event_id330, otherStats.m_value50, otherStats.m_factor054, otherStats.m_ki05c, otherStats.m_maxKi060,
                           otherStats.m_hp0bc, otherStats.m_factor0c0);
            }
        }
        if (GetEventMob(other)) {
            MainSystemSwapCast* cast = static_cast<MainSystemSwapCast*>(QmlIdToEventCast(otherId));
            if (cast) {
                cast->vf58(mob->m_sub1fd0.m_event_id330, stats.m_value50, stats.m_factor054, stats.m_ki05c, stats.m_maxKi060, stats.m_hp0bc,
                           stats.m_factor0c0);
            }
        }
    }
    std::swap(mob->m_sub1fd0.m_event_id330, other->m_sub1fd0.m_event_id330);

    Mob* first = m_players3a58[from];
    if (first) {
        Mob* second = m_players3a58[to];
        if (second) {
            void* pad = first->GetPad();
            void* otherPad = second->GetPad();
            first->m_state4e8->m_padd48 = otherPad;
            second->m_state4e8->m_padd48 = pad;
            m_inputs3ad0[from] = static_cast<MainSystemInput*>(otherPad);
            m_inputs3ad0[to] = static_cast<MainSystemInput*>(pad);
        }
    }
    if (g_14157f2b8->m_mode14 == 1 && m_hud4a58) {
        HUD_SWAP->sub_1401b4160();
        HUD_SWAP->sub_1401b84a0(to, 1);
    }

    CameraManager* camera = CameraManager::GetInstancePtr();
    if (camera) {
        if (NETWORK->sub_1401fda40()) {
            if (camera->GetSubject() == mob) {
                camera->SetSubject(other);
            } else if (camera->GetSubject() == other) {
                camera->SetSubject(mob);
            }
        } else if (m_objectd548 && reinterpret_cast<MainSystemSubD548Swap*>(m_objectd548)->m_value178) {
            if (camera->GetSubject() == mob) {
                camera->SetSubject(other);
            } else if (camera->GetSubject() == other) {
                camera->SetSubject(mob);
            }
        } else if (camera->GetSubject() != reinterpret_cast<CombinationBattle*>(this)->GetLocalMob()) {
            camera->SetSubject(reinterpret_cast<CombinationBattle*>(this)->GetLocalMob());
        }
    }

    if (m_session7c.m_online30 && !m_watchModecbd0) {
        int left = -1;
        int right = -1;
        MainSystemRoom* room = g_141568310->GetRoom();
        for (unsigned int i = 0; i < 14; ++i) {
            switch (room->GetMemberKind(i)) {
                case 1: left = i; break;
                case 2: right = i; break;
            }
        }
        MainSystem* battle = MainSystem::GetInstancePtr();
        Mob* leftMob = battle->GetMob(left);
        Mob* rightMob = battle->GetMob(right);
        CameraManager::GetInstancePtr()->SetSubject(leftMob);
        CameraManager::GetInstancePtr()->SetLocalTarget(rightMob);
        battle = MainSystem::GetInstancePtr();
        if (battle) {
            Mob* mobs[2] = {mob, other};
            for (int i = 0; i < 2; ++i) {
                if (mobs[i]->m_flags5c & 0x20000) battle->ShowEveryone();
            }
        }
    }

    if (!NETWORK->sub_1401fda40() || g_14157f2b8->m_mode14 == 1 || NETWORK->m_host54) {
        const int control = mob->GetControlKind();
        mob->SetControlKind(other->GetControlKind());
        other->SetControlKind(control);
    }
    NeSystemLock* lock = NeSystemLock::GetInstancePtr();
    if (lock) lock->SwapRequests(from, to);

    const int skin = GetHook(mob) ? GetHook(mob)->sub_14006f880() : 0;
    const int otherSkin = GetHook(other) ? GetHook(other)->sub_14006f880() : 0;
    if (GetHook(mob)) {
        if (GetHook(other)->m_part20.sub_14007cf60()) {
            GetHook(mob)->sub_140070070(otherSkin);
        } else {
            GetHook(mob)->sub_140070070(0);
        }
    }
    if (GetHook(other)) {
        if (GetHook(mob)->m_part20.sub_14007cf60()) {
            GetHook(other)->sub_140070070(skin);
        } else {
            GetHook(other)->sub_140070070(0);
        }
    }
    std::swap(mob->m_slot27cc, other->m_slot27cc);
    if (NETWORK->sub_1401fda40() && NETWORK->m_host54 && g_14157f2b8->m_mode14 != 1) {
        g_14157f968->sub_140201e40(static_cast<unsigned short>(mob->m_slot27cc), static_cast<unsigned short>(mob->GetQuestCastValue()),
                                   static_cast<unsigned short>(mob->m_index44), static_cast<unsigned short>(mob->GetControlKind()), 0);
        g_14157f968->sub_140201e40(static_cast<unsigned short>(other->m_slot27cc), static_cast<unsigned short>(other->GetQuestCastValue()),
                                   static_cast<unsigned short>(other->m_index44), static_cast<unsigned short>(other->GetControlKind()), 0);
    }
    const int knockOuts = mob->GetKnockOutCount();
    mob->SetKnockOutCount(other->GetKnockOutCount());
    other->SetKnockOutCount(knockOuts);
    if (m_hud4a58) {
        if (m_objectd540) {
            reinterpret_cast<MainSystemSubD540Swap*>(m_objectd540)->sub_140191e80();
            HUD_SWAP->sub_1401b8db0(shown);
        }
        if (m_objectd548) {
            reinterpret_cast<MainSystemSubD548Swap*>(m_objectd548)->sub_14018c410();
            HUD_SWAP->sub_1401b8db0(shown);
        }
    }

    const Eva::EmVector& facing = reinterpret_cast<const Eva::EmVector&>(mob->m_dir1cd0);
    const Eva::EmVector dir(-facing.x, -facing.y, -facing.z, -facing.w);
    mob->SetDir(&dir, 1);
    ForgetTarget(mob->m_sub1fd0);
    ForgetTarget(other->m_sub1fd0);
    for (int i = 0; i < 14; ++i) {
        Mob* watcher = GetMob(i);
        if (!watcher) continue;
        watcher->ClearPair2850(from, to);
        Mob* target = watcher->m_sub1fd0.GetTarget();
        if (mob == watcher || other == watcher) continue;
        if (mob != target && other != target) continue;
        if (!watcher->IsLocal()) continue;
        ForgetTarget(watcher->m_sub1fd0);
        switch (watcher->GetControlKind()) {
            case 1:
            case 3:
                if (GetHook(watcher)) GetHook(watcher)->sub_140070010();
                break;
        }
    }
    reinterpret_cast<MainSystemPortraitsSwap*>(m_portraits4ab8)->sub_1400685f0(mob->m_index44);
    reinterpret_cast<MainSystemPortraitsSwap*>(m_portraits4ab8)->sub_1400685f0(other->m_index44);
}

// Job: goes on once the other machines are ready (GUESS).
void MainSystem::JobSyncEnd(Job::HandlePrefix* job) {
    if (MainSystemNetworkLoad::sub_1401fdb60()) {
        NETWORK_LOAD->sub_1401fe470();
        NETWORK_LOAD->sub_1401fe440();
    }
    EFFECT_JOBS->sub_1401a3780(Common::GetFrameDelta());
    if (!NETWORK_LOAD->sub_1401fe3d0()) {
        NETWORK->sub_1401fe410(3600);
    } else {
        EFFECT_LOAD->sub_1401a29d0();
        NEXT_JOB(2, Job167990);
    }
}

// Job: the connection broke while the battle was starting (GUESS).
void MainSystem::JobSyncFail(Job::HandlePrefix* job) {
    if (MainSystemNetworkLoad::sub_1401fdb60()) {
        NETWORK_LOAD->sub_1401fe470();
        NETWORK_LOAD->sub_1401fe440();
    }
    if (!NETWORK_LOAD->sub_1401fe3d0()) {
        NETWORK->sub_1401fe410(3600);
        return;
    }
    m_flags24 |= 0x400;
    if (!(m_flags24 & 2)) {
        if (!(m_flags24 & 0x820)) return;
        LeaveLoading();
    }
    StartBattle();
    AddDrawJobs();
    Common::JobManager::GetInstancePtr()->SetCallback(2, nullptr);
    AddUpdateJobs();
    if (m_session7c.Func0928D0()) EFFECT_LOAD->sub_1401a2d20();
    HUD_SWAP->sub_1401b4240(3);
    NEXT_JOB(2, Job167CE0);
}

// Job: waits until everything the battle needs is loaded.
void MainSystem::JobInitWait(Job::HandlePrefix* job) {
    if (m_pause4a90 && !reinterpret_cast<MainSystemPauseLoad*>(m_pause4a90)->sub_14016f0a0()) return;
    if (m_hud4a58 && !HUD_SWAP->sub_1401b5d10()) return;
    if (m_resources4a98) {
        m_resources4a98->Update();
        if (!m_resources4a98->IsLoadCompleted()) return;
    }
    if (m_grass4aa8 && !m_grass4aa8->IsLoaded()) return;
    if (!(m_flags24 & 2)) {
        for (int i = 0; i < 14; ++i) {
            if (!IsLoaded(i)) return;
        }
    }
    if (m_object4ac0 && !reinterpret_cast<MainSystemSub4AC0Load*>(m_object4ac0)->sub_140534df0()) return;
    if (!(m_flags24 & 2)) {
        m_resources4a98->SetUp(Common::Scene::GetInstancePtr());
        m_resources4a98->ReleaseFiles();
    }
    if (!(m_flags24 & 2)) {
        m_grass4aa8->SetResource(Common::Scene::GetInstancePtr());
        m_grass4aa8->Release();
    }
    NEXT_JOB(2, Job1680F0);
}

// Puts a fighter into a slot and starts to load it. Returns who controls it.
int MainSystem::LoadPlayer(int index, const MainSystemPlayer* player) {
    if (static_cast<unsigned int>(index) <= 13) {
        if (m_loading6ec4[index] == 1) return m_loadPlayers53a4[index].m_control14;
        m_loading6ec4[index] = 1;
        if (player) m_loadPlayers53a4[index] = *player;
        int* slot = &m_loadIndices4f44[index];
        *slot = index;
        int control = 1;
        if (player) control = player->m_control14;
        if (!m_session7c.IsPlaying()) {
            const int local = NETWORK_LOAD->m_local50;
            int owner = -1;
            if (IsGbbMode()) {
                MainSystemQuestSides* sides = reinterpret_cast<MainSystemQuestSides*>(g_1415681b8);
                if (sides) {
                    Mob* mob = GetMob(local);
                    if (mob) {
                        owner = sides->sub_14080dba0(mob->GetQuestCastValue());
                        if (owner < 0) owner = NETWORK_LOAD->sub_1401fd680();
                    }
                }
            }
            control = owner != local ? 3 : 1;
            if (Func156360()) control = 0;
            m_loadOwners536c[index] = owner;
        }
        m_loadPlayers53a4[index].m_control14 = control;
        MainSystemPlayer* to = &m_session7c.m_players64[index];
        *to = m_loadPlayers53a4[index];
        LoadFiles(index, to);
        {
            MonitorLock lock(m_monitor);
            ADD_JOB(0, JobLoadPlayer, slot);
        }
        return control;
    }
    return 1;
}

// Views for the last steps before the battle starts. GUESS: all names.
struct MainSystemEffectTable {
    void* sub_14019e910(int id);
};
struct MainSystemEffectPlayer {
    void sub_14019e5d0(void* effect);
};
struct MainSystemSubD5E0Start {
    int sub_1401a26c0();
    void sub_1401a2a10(int stage);
    unsigned char unk0000[0x1368];
    MainSystemEffectTable m_table1368;
};
#define EFFECT_START (reinterpret_cast<MainSystemSubD5E0Start*>(&m_subd5e0))
struct MainSystemStageLayers {
    void sub_14026b380(const char* name);      // switches a group of objects on (GUESS)
};
#define STAGE_LAYERS (reinterpret_cast<MainSystemStageLayers*>(m_stage4a68))
struct MainSystemReady {
    int sub_140192830();
    int sub_14018d570();
    int sub_1401906a0();
    int sub_14018b9c0();
};
struct MainSystemQuestStart {
    int sub_140813910();
    void sub_140810080();
    void sub_14080fa00();
    unsigned char unk00[0xa0];
    int m_phasea0;
};
#define QUEST_START (reinterpret_cast<MainSystemQuestStart*>(g_1415681b8))
struct MainSystemVfxLoad {
    void sub_140964df0(void* update, void* late, void* draw);
    void sub_1409644b0(int kind, int index, int arg3, int arg4, int arg5);
    void sub_14026fca0(int count);
};
struct MainSystemPeLoad {
    void RegisterJobs(Job::QueuePrefix* update, Job::QueuePrefix* late, Job::QueuePrefix* draw);  // 0x14079c460
    void Load();                               // 0x14079c390
    int IsLoaded() const;                      // 0x14079c370
    void CreateRuntime();                      // 0x14079c4e0
};
struct MainSystemResultLoad {
    void sub_1402317b0();
};
struct MainSystemCharaImageLoad {
    void sub_1402a19a0();
};
struct MainSystemFormFileView {
    struct Entry {
        unsigned char unk00[0x18];
        short m_costume18;
    };
    Entry* sub_1402c5560(int chara) const;
};
unsigned int sub_1402b9970();                  // installed content level

// Job: waits for the effects of the stage (GUESS).
void MainSystem::Job167990(Job::HandlePrefix* job) {
    if (!EFFECT_START->sub_1401a26c0()) return;
    EFFECT_START->sub_1401a2a10(STAGE->m_id928);
    MainSystemEffectTable* table = &EFFECT_START->m_table1368;
    if (table) {
        void* effect = table->sub_14019e910(0x183);
        if (effect) reinterpret_cast<MainSystemEffectPlayer*>(&m_subf3b8)->sub_14019e5d0(effect);
    }
    NEXT_JOB(2, Job167AA0);
}

static __forceinline int IsRaidPhase(MainSystemQuest* quest) {
    const int phase = reinterpret_cast<MainSystemQuestStart*>(quest)->m_phasea0;
    if (phase >= 19) return 0;
    switch (phase) {
    case 12: return 1;
    case 13: return 1;
    }
    return 0;
}

// Job: waits until the voices, the portraits and the quest are ready, and picks what the stage shows (GUESS).
void MainSystem::Job167CE0(Job::HandlePrefix* job) {
    if (!(m_flags24 & 2)) {
        Mob** mobs = m_players3a58;
        for (int i = 0; i < 14; ++i, ++mobs) {
            Mob* mob = *mobs;
            if (mob && mob->m_sound9d8 && !mob->m_sound9d8->ForgetUnloadedBanks()) return;
        }
    }
    if (!(m_flags24 & 2)) {
        Common::PortraitManager* portraits = Common::PortraitManager::GetInstancePtr();
        if (portraits && !portraits->IsAllPortraitRendered()) return;
    }
    if (g_14157f2b8->m_mode14 == 1 && !NetworkErrorManager::GetInstancePtr()->IsDisconnected()) {
        if (g_1415681b8 && !QUEST_START->sub_140813910()) return;
    }
    if (m_objectd540 && !reinterpret_cast<MainSystemReady*>(m_objectd540)->sub_140192830()) return;
    if (m_objectd548 && !reinterpret_cast<MainSystemReady*>(m_objectd548)->sub_14018d570()) return;
    if (m_objectd550 && !reinterpret_cast<MainSystemReady*>(m_objectd550)->sub_1401906a0()) return;
    if (m_friendshipf3f8 && !reinterpret_cast<MainSystemReady*>(m_friendshipf3f8)->sub_14018b9c0()) return;
    if (m_session7c.m_split2c || m_session7c.m_online30) STAGE_LAYERS->sub_14026b380("LOCALBATTLE");
    if (m_session7c.Func0928D0()) STAGE_LAYERS->sub_14026b380("GBBBATTLE");
    if (g_14157f2b8->m_mode14 == 1 && g_1415681b8) {
        if (IsRaidPhase(g_1415681b8)) STAGE_LAYERS->sub_14026b380("ORERAID");
    }
    if (g_14157f2b8->m_mode14 == 1 && g_1415681b8) QUEST_START->sub_140810080();
    NETWORK->sub_1401fe390();
    NEXT_JOB(2, Job1693F0);
}

// Job: starts to load the stage, the shots, the effects and the rest.
void MainSystem::Job1680F0(Job::HandlePrefix* job) {
    if (NETWORK->sub_1401fda40()) MainSystemNetworkJobs::sub_1401fd6d0();
    if (!(m_flags24 & 2)) ADD_JOB(2, Job16BEE0, nullptr);
    if (!(m_flags24 & 2)) {
        const int stage = m_session7c.m_kind0c;
        SceneCtrl::GetInstancePtr()->RequestStage(&stage);
    }
    if (!(m_flags24 & 2)) Shot::Manager::GetInstancePtr()->RequestLoad(0, -1, 0);
    if (!(m_flags24 & 2)) {
        MainSystemVfxLoad* vfx = reinterpret_cast<MainSystemVfxLoad*>(dat_141568368);
        Common::JobManager* jobs = Common::JobManager::GetInstancePtr();
        void* draw = jobs->GetSection(23);
        void* late = jobs->GetSection(16);
        vfx->sub_140964df0(jobs->GetSection(15), late, draw);
        int packs;
        if (sub_1402b9970() < 7) {
            packs = 7;
        } else {
            packs = sub_1402b9970() < 0x27 ? 0x47 : 0x247;
        }
        for (int i = 0; i < 10; ++i) {
            if (packs & (1 << i)) vfx->sub_1409644b0(0, i, 0, 1, 1);
        }
        if (m_session7c.IsTimeStopMode()) vfx->sub_1409644b0(0, 4, 0, 1, 1);
        vfx->sub_14026fca0(11);
    }
    if (!(m_flags24 & 2)) {
        MainSystemPeLoad* effects = reinterpret_cast<MainSystemPeLoad*>(g_14157f980);
        Common::JobManager* jobs = Common::JobManager::GetInstancePtr();
        Job::QueuePrefix* draw = reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(23));
        Job::QueuePrefix* late = reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(16));
        effects->RegisterJobs(reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(15)), late, draw);
        effects->Load();
    }
    if (!(m_flags24 & 2)) reinterpret_cast<MainSystemResultLoad*>(m_result4a88)->sub_1402317b0();
    if (!(m_flags24 & 2)) reinterpret_cast<MainSystemCharaImageLoad*>(m_charaImage4ab0)->sub_1402a19a0();
    if (!(m_flags24 & 2) && IsQuestMode() && g_1415681b8) QUEST_START->sub_14080fa00();
    NEXT_JOB(2, Job168400);
}

int MainSystem::IsLoaded(int index) {
    if (static_cast<unsigned int>(index) <= 13) return m_loading6ec4[index] == 2;
    return 0;
}

int MainSystem::LeaveLoading() {
    if (!(m_flags24 & 0x200)) return 0;
    CameraManager::GetInstancePtr()->Release();
    SceneCtrl::GetInstancePtr()->Update();
    Common::LightingInterface::GetInstancePtr()->End();
    return 1;
}

// Starts to load the files of a fighter, with the parts that its transformations need.
void MainSystem::LoadFiles(int index, const MainSystemPlayer* player) {
    MainSystemPlayer& own = m_session7c.m_players64[index];
    if (own.m_chara00 < 0 && !player) return;
    if (player && player->m_chara00 >= 0) own = *player;
    int costume = own.m_costume04;
    const int chara = own.m_chara00;
    if (chara < 0) return;
    if (costume <= 0) {
        const MainSystemFormFileView* file = static_cast<const MainSystemFormFileView*>(g_141568238->GetData(0));
        if (file) {
            const MainSystemFormFileView::Entry* entry = file->sub_1402c5560(chara);
            if (entry) {
                costume = 0;
                if (entry->m_costume18 >= 0) costume = entry->m_costume18;
            }
        }
    }
    Common::CharaResourceParam setup(chara, costume, 0x400);
    for (int i = 0; i < 9; ++i) {
        MainSystemSkill* skill = sub_140262880(i, own.m_skills34[i]);
        if (!skill || skill->m_value46 >= 0) continue;
        int part = skill->m_aura40;
        const int count = skill->m_count3c;
        if (part < 0) continue;
        static const int s_gohan = sub_140290000("GHL");
        if (chara == s_gohan && costume == 3) part += 10;
        for (int j = 0; j < count; ++j) setup.m_list10.push_back(part + j);
    }
    if (own.m_partSet10 >= 0) setup.m_list10.push_back(own.m_partSet10);
    if (!sub_1402900c0(setup.m_chara00)) {
        setup.m_list10.push_back(100);
        setup.m_list10.push_back(200);
        setup.m_list10.push_back(201);
        setup.m_list10.push_back(202);
        setup.m_list10.push_back(203);
    }
    MainSystem* battle = MainSystem::GetInstancePtr();
    if (battle && battle->m_session7c.IsTimeStopMode()) {
        setup.m_unk30 = 1;
        setup.m_unk34 = own.m_valueec >= 0 ? own.m_valueec : setup.m_unk34;
    }
    ForgetFiles(index, 0);
    MobCharacterFiles* files = XG_NEW MobCharacterFiles(index);
    if (files) {
        files->Load(&setup, 0);
        reinterpret_cast<std::map<int, MobCharacterFiles*>&>(m_slots[index]).insert(std::pair<const int, MobCharacterFiles*>(0, files));
    }
    LoadForms(index, &own);
    ForgetFiles(index, 4);
    files = XG_NEW MobCharacterFiles(index);
    if (files) {
        Common::CharaResourceParam plain(own.m_chara00, own.m_costume04, 0x400);
        files->Load(&plain, 0);
        reinterpret_cast<std::map<int, MobCharacterFiles*>&>(m_slots[index]).insert(std::pair<const int, MobCharacterFiles*>(4, files));
    }
}

// Views for the start of a battle. GUESS: all names.
struct MainSystemNetworkStart {
    static unsigned int sub_1401fd6d0();       // machine that this one is
    static unsigned int sub_1401fd710();       // how many there are
};
struct MainSystemPortraitsStart {
    void sub_140066620();
    void sub_140066ba0();
    void sub_140069d00(int index, MobStatsB0* stats, void* entry, int value);
};
#define PORTRAITS_START (reinterpret_cast<MainSystemPortraitsStart*>(m_portraits4ab8))
struct MainSystemPartStart {
    void sub_140534630(int a, int b);
    void sub_14014b180();
    void sub_14014fa70();
    void sub_140170ec0();
    void sub_1401f3240();
    void sub_1401a1c70(int stage);
    void sub_14001f580();                      // does nothing
    void Restart();                            // 0x14001f580 too, folded (GUESS)
    void sub_140174710();
    void sub_14017b370();
    void sub_14017b420();
    void sub_14014fdc0();
    void sub_14014d720();
    void sub_1401785b0(int index, Mob* mob);
    void sub_1401921f0(Mob* mob, Mob* other);
    void sub_14018cce0(Mob* mob, Mob* other);
    void sub_140812b40();
    int sub_1401a2680();
    int sub_140964390();
    int sub_140964320(int a, int b, int c);
    int sub_140964350();
    int sub_140231770();
    void sub_140231750();
    int sub_1402a1940();
};
#define PART(x) (reinterpret_cast<MainSystemPartStart*>(x))
void sub_1401a5560(int on);
class NetworkEventBuilder {
public:
    NetworkEventBuilder();                  // 0x140204cf0
    void sub_1402052a0();
    unsigned char unk00[0x70];
};
extern NetworkEventBuilder* g_141580cf8;
int sub_140195d10(const void* file);
int sub_140195b80(const void* file);
int sub_140195aa0(const void* file);
int sub_140195bd0(const void* file);
void* sub_140263180(int kind, unsigned int flags);
void sub_140032a20(char* output, const char* format, ...);
void sub_140279a10(const char* name, int a, Eva::EmVector* pos, Eva::EmVector* dir);

// What a new fighter starts with.
struct MainSystemMobParam {
    int m_index00;
    int m_player04;
    int m_partSet08;
    int m_control0c;
    int m_side10;
    unsigned char unk14[0x0c];
    Eva::EmVector m_pos20;
    Eva::EmVector m_dir30;
    int m_value40;
    int m_value44;
    int m_flags48;
    int m_owner4c;
};

__forceinline MobCharacterFiles* MainSystem::GetFiles(unsigned int index, int kind) {
    if (index >= 14) return nullptr;
    std::map<int, MobCharacterFiles*>& files = reinterpret_cast<std::map<int, MobCharacterFiles*>&>(m_slots[index]);
    std::map<int, MobCharacterFiles*>::iterator it = files.find(kind);
    if (it != files.end()) return it->second;
    return nullptr;
}

__forceinline void MainSystem::CreateMob(const MainSystemMobParam& param) {
    MonitorLock lock(m_monitor);
    const int index = param.m_index00;
    if (static_cast<unsigned int>(index) <= 13) {
        RemoveMob(index);
        OnBattleCreateChar(&param, 1);
        if (m_session7c.Func0928D0()) EFFECT_JOBS->sub_1401a0eb0(index);
        AddMobJobs(index);
        return;
    }
}

// The two players of a battle that this machine only watches.
__forceinline void MainSystem::GetFightingPlayers(int& left, int& right) {
    if (!m_session7c.m_online30) return;
    MainSystemRoom* room = g_141568310->GetRoom();
    for (unsigned int i = 0; i < 14; ++i) {
        switch (room->GetMemberKind(i)) {
            case 1: left = i; break;
            case 2: right = i; break;
        }
    }
}

extern const int s_ownSkin;                    // 999

// Keeps the skin of the computer's fighters while they are trained with (GUESS).
__forceinline void MainSystem::KeepSkins() {
    for (int i = 0; i < 14; ++i) {
        Mob* mob = m_players3a58[i];
        if (!mob) continue;
        switch (mob->GetControlKind()) {
            case 1:
            case 3:
                if (GetHook(mob)) GetHook(mob)->sub_140070070(s_ownSkin);
                break;
        }
    }
}

static __forceinline void AimAt(MobTarget& aim, Mob* mob, Mob* target) {
    if (target == mob) {
        aim.m_target_mode164 = -1;
        aim.m_target050 = nullptr;
        aim.m_part058 = -1;
        aim.m_value170 = 0;
        return;
    }
    if (target) {
        aim.m_target_mode164 = 0;
        aim.m_value170 = 1;
        aim.m_value174 = 1;
    } else {
        aim.m_target_mode164 = -1;
    }
    aim.m_target050 = target;
    aim.m_part058 = 0;
}

static __forceinline int IsStageTalk(MainSystemRoom* room) {
    if (room->Func850B40(0x8000)) return 1;
    switch (reinterpret_cast<MainSystemResetManager*>(room)->GetMode()) {
    case 9:
    case 10:
    case 12:
    case 13:
    case 17:
        return 1;
    }
    return 0;
}

// Puts the fighters on the stage and starts everything that runs during the battle.
void MainSystem::StartBattle() {
    if (m_portraits4ab8) PORTRAITS_START->sub_140066620();
    if (m_object4ac0) PART(m_object4ac0)->sub_140534630(1, 0);
    PART(&m_sub6f38)->sub_14014b180();
    PART(&m_subcba0)->sub_14014fa70();
    PART(&m_sub37b8)->sub_140170ec0();
    if (m_db4a70) PART(m_db4a70)->sub_1401f3240();
    if (m_session7c.Func0928D0()) {
        if (m_stage4a68) PART(&m_subd5e0)->sub_1401a1c70(STAGE->m_id928);
    } else if (m_stage4a68) {
        sub_1401a5560(1);
    }
    if (NETWORK->sub_1401fda40()) {
        const unsigned int local = MainSystemNetworkStart::sub_1401fd6d0();
        for (unsigned int i = 0; i < 14; ++i) {
            MainSystemPlayer& player = m_session7c.m_players64[i];
            if (player.m_chara00 < 0) continue;
            int control = 2;
            if (local == i) {
                control = 0;
            } else if (i >= MainSystemNetworkStart::sub_1401fd710()) {
                int plays = 0;
                if (m_session7c.m_online30 == 1) {
                    MainSystemRoom* room = g_141568310->GetRoom();
                    if (!room) {
                        plays = 1;
                    } else {
                        const int kind = room->GetMemberKind(i);
                        if (kind == 1 || kind == 2) plays = 1;
                    }
                }
                if (!plays) control = local == 0 ? 1 : 3;
            }
            if (m_session7c.IsTimeStopMode()) control = 0;
            player.m_control14 = control;
        }
    }
    NETWORK->ResetBattle();
    if (!g_141580cf8) {
        SingletonObjList* singletons = reinterpret_cast<SingletonObjList*>(m_owned28);
        singletons->push_back(XG_NEW SingletonObj<NetworkEventBuilder>(XG_NEW NetworkEventBuilder));
    } else {
        g_141580cf8->sub_1402052a0();
    }

    for (int i = 0; i < 14; ++i) {
        const MainSystemPlayer& player = m_session7c.m_players64[i];
        if ((m_flags24 & 2) && player.m_chara00 < 0) continue;
        if (!GetFiles(i, 0)) continue;
        const int flags = reinterpret_cast<const int&>(player.m_flags1c);
        if (flags & 1) continue;
        MainSystemMobParam param;
        param.m_index00 = i;
        param.m_player04 = i;
        param.m_partSet08 = player.m_partSet10;
        param.m_control0c = player.m_control14;
        param.m_side10 = player.m_side18;
        param.m_pos20 = Eva::EmVector(-i * 1.5f, 0.0f, 0.0f, 1.0f);
        param.m_dir30 = Eva::EmVector(0.0f, 0.0f, 1.0f, 1.0f);
        param.m_value40 = 1;
        param.m_value44 = 0;
        param.m_flags48 = flags;
        param.m_owner4c = player.m_control14 == 1 || player.m_control14 == 3 ? 0 : i;
        if (m_session7c.m_mode04 == 1) {
            char name[0x80];
            sub_140032a20(name, "VS_INIT_POS_A_%02d", i);
            sub_140279a10(name, 0, &param.m_pos20, &param.m_dir30);
        }
        CreateMob(param);
    }
    if (m_session7c.m_mode04 != 1) {
        for (int i = 0; i < 14; ++i) {
            Mob* mob = m_players3a58[i];
            if (mob && m_portraits4ab8) {
                void* entry = reinterpret_cast<Common::AvatarDataManager*>(g_141568240)->FindEntry(i);
                PORTRAITS_START->sub_140069d00(i, &mob->m_stats0b0, entry, m_session7c.m_players64[i].m_valueb8);
            }
        }
    }
    reinterpret_cast<MainSystemNetwork*>(g_14157f0b0)->sub_1401fdfd0(0);
    Shot::Manager::GetInstancePtr()->CreateRuntimes(nullptr);
    Common::Scene::GetInstancePtr()->Start();
    SceneCtrl::GetInstancePtr()->SetupStage();
    reinterpret_cast<MainSystemPeLoad*>(g_14157f980)->CreateRuntime();

    CameraManager::InitParam camera;
    camera.m_camera00 = 0;
    camera.m_flags04 = 1;
    camera.m_flip10 = 0;
    camera.m_mob08 = m_players3a58[m_session7c.GetLocalIndex()];
    if (m_session7c.m_split2c) camera.m_camera00 = 5;
    if (!(m_flags24 & 2)) {
        CameraManager::GetInstancePtr()->Init(&camera);
    } else {
        CameraManager::GetInstancePtr()->SetCamera(camera.m_camera00, CameraFixed(0));
        CameraManager::GetInstancePtr()->SetSubject(camera.m_mob08);
    }
    m_camera4ac8 = CameraManager::GetInstancePtr()->GetIndex(nullptr);

    CharacterFileTable* files = reinterpret_cast<CharacterFileTable*>(&m_sub3bd8);
    m_files3bb8[0] = GetLoadedCharacterFile(files, 0);
    if (!sub_140195d10(m_files3bb8[0])) {
        m_files3bb8[0] = nullptr;
        ResetCharacterFile(files, 0);
    }
    m_files3bb8[1] = GetLoadedCharacterFile(files, 1);
    if (!sub_140195b80(m_files3bb8[1])) {
        m_files3bb8[1] = nullptr;
        ResetCharacterFile(files, 1);
    }
    m_files3bb8[2] = GetLoadedCharacterFile(files, 2);
    if (!sub_140195aa0(m_files3bb8[2])) {
        m_files3bb8[2] = nullptr;
        ResetCharacterFile(files, 2);
    }
    m_files3bb8[3] = GetLoadedCharacterFile(files, 3);
    if (!sub_140195bd0(m_files3bb8[3])) {
        m_files3bb8[3] = nullptr;
        ResetCharacterFile(files, 3);
    }
    if (m_session7c.m_mode04 == 1) PART(g_1415681b8)->sub_140812b40();
    if (m_state4a80) {
        if (m_flags24 & 2) {
            PART(m_state4a80)->Restart();
        } else {
            PART(m_state4a80)->sub_14001f580();
        }
    }
    m_movingTime4af0 = 0.0f;
    m_moving4af8 = nullptr;
    PART(&m_sub4b40)->sub_140174710();
    if (m_flags24 & 2) {
        PART(&m_sub4c80)->sub_14017b420();
    } else {
        PART(&m_sub4c80)->sub_14017b370();
    }
    PART(&m_sub4d78)->sub_14014fdc0();
    PART(&m_sub4dc8)->sub_14014d720();
    MainSystemStats* stats = g_14157f0b8;
    if (stats) {
        if (m_flags24 & 2) stats->sub_14017a2d0();
        Mob* mob = GetLocalMob();
        if (mob) PART(stats)->sub_1401785b0(mob->m_index44, mob);
    }
    if (!(m_session7c.m_online30 && !m_session7c.IsPlaying() && GetLocalKindInline() == 3)) {
        Mob* mob = GetLocalMob();
        if (mob && mob->GetCommand()) mob->GetCommand()->PadThunk1FBF00(0);
    }
    if (m_portraits4ab8) PORTRAITS_START->sub_140066ba0();

    if (m_session7c.m_split2c) {
        Mob* mobs[2] = {GetScreenMob(0), GetScreenMob(1)};
        size_t other = 1;
        for (int i = 0; i < 2; ++i, --other) {
            Mob* mob = mobs[i];
            if (!mob) continue;
            mob->GetCommand()->PadThunk1FBF00(i);
            if (other <= 1) AimAt(mob->m_sub1fd0, mob, mobs[other]);
        }
    } else if (m_session7c.m_online30 == 1) {
        MainSystemRoom* room = g_141568310->GetRoom();
        for (unsigned int i = 0; i < 14; ++i) {
            if (room->GetMemberKind(i) != 3) continue;
            int left = -1;
            int right = -1;
            GetFightingPlayers(left, right);
            Mob* mob = GetMob(i);
            if (!mob) continue;
            mob->m_flags78 |= 0x40000;
            mob->vf63();
            switch (mob->GetControlKind()) {
            case 1:
            case 3:
                continue;
            }
            if (mob->IsRemote()) continue;
            CameraManager::GetInstancePtr()->SetSubject(GetMob(left));
            CameraManager::GetInstancePtr()->SetLocalTarget(GetMob(right));
                CameraManager::GetInstancePtr()->SetCamera(5, CameraFixed(0));
        }
    }
    if (m_session7c.m_value40) {
        KeepSkins();
        m_objectd540 = reinterpret_cast<MainSystemSubD540*>(XG_NEW TrainingEvent);
        Mob* mob = GetScreenMob(0);
        Mob* other = GetScreenMob(1);
        PART(m_objectd540)->sub_1401921f0(mob, other);
        HUD_SWAP->sub_1401b8db0(other->m_index44);
    }
    if (m_session7c.m_value44) {
        KeepSkins();
        m_objectd548 = reinterpret_cast<MainSystemSubD548*>(XG_NEW PhotoArtEvent);
        Mob* mob = GetScreenMob(0);
        Mob* other = GetScreenMob(1);
        PART(m_objectd548)->sub_14018cce0(mob, other);
        HUD_SWAP->sub_1401b8db0(other->m_index44);
    }
    if (m_session7c.m_kind0c == 60) {
        MainSystemRoom* room = g_141568310->GetRoom();
        if (room && IsStageTalk(room) && m_session7c.m_kind0c == 60) {
            m_objectd550 = reinterpret_cast<MainSystemSubD550*>(XG_NEW StageTalkEvent(0));
            room = g_141568310->GetRoom();
            if (room && reinterpret_cast<MainSystemResetManager*>(room)->GetMode() == 12 && m_hud4a58) m_hud4a58->sub_1401b8430(8, 1);
        }
    }
    m_valued128 = -1;
    m_valued12c = -1;
    m_valued564 = -1;
}

// Job: waits until all the effects are there (GUESS).
void MainSystem::Job167AA0(Job::HandlePrefix* job) {
    if (!PART(&m_subd5e0)->sub_1401a2680()) return;
    NETWORK->sub_1401fe390();
    NEXT_JOB(2, JobSyncFail);
}

// Job: waits for what Job1680F0 began to load.
void MainSystem::Job168400(Job::HandlePrefix* job) {
    if (NETWORK->sub_1401fda40()) MainSystemNetworkJobs::sub_1401fd6d0();
    if (!(m_flags24 & 2) && !SceneCtrl::GetInstancePtr()->IsStageLoaded()) return;
    if (!(m_flags24 & 2)) {
        Shot::Manager* shots = Shot::Manager::GetInstancePtr();
        shots->UpdateLoad();
        if (!shots->IsAllLoaded()) return;
    }
    if (!(m_flags24 & 2)) {
        if (m_session7c.m_mode04) {
            MainSystemPartStart* vfx = PART(dat_141568368);
            vfx->sub_140964390();
            if (vfx->sub_140964320(0, 0, 0)) m_flags24 |= 0x1000;
            if (!vfx->sub_140964350()) return;
        } else {
            m_flags24 |= 0x1000;
        }
    }
    if (!(m_flags24 & 2) && !reinterpret_cast<MainSystemPeLoad*>(g_14157f980)->IsLoaded()) return;
    if (!(m_flags24 & 2)) {
        if (!PART(m_result4a88)->sub_140231770()) return;
        PART(m_result4a88)->sub_140231750();
    }
    if (!(m_flags24 & 2) && !PART(m_charaImage4ab0)->sub_1402a1940()) return;
    NEXT_JOB(2, Job1685B0);
}

// Job: waits for the other machines and ends the start of the battle.
void MainSystem::Job1693F0(Job::HandlePrefix* job) {
    if (!NETWORK_LOAD->sub_1401fe3d0()) {
        NETWORK->sub_1401fe410(3600);
        return;
    }
    NeDbState* state = NeDbState::GetInstancePtr();
    if (state) state->Clear(1);
    NEXT_JOB(2, JobEnd);
}

// Job: shows the stage as soon as it is there, behind the loading picture (GUESS).
void MainSystem::Job16BEE0(Job::HandlePrefix* job) {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (!scene->IsInitCompleted()) return;
    SceneCtrl* stage = SceneCtrl::GetInstancePtr();
    if (!stage->IsStageLoaded()) return;
    InitDraw();
    Common::HUDCharaEdgeParam edge;
    scene->GetHUDCharaEdge(edge);
    edge.enable = 0;
    scene->SetHUDCharaEdge(edge);
    scene->Start();
    stage->SetupStage();
    reinterpret_cast<MainSystemPeLoad*>(g_14157f980)->CreateRuntime();
    CameraManager::InitParam camera;
    camera.m_camera00 = 0;
    camera.m_flags04 = 1;
    camera.m_mob08 = nullptr;
    camera.m_flip10 = 0;
    CameraManager::GetInstancePtr()->Init(&camera);
    m_flags24 |= 0x200;
    MonitorLock lock(m_monitor);
    GetJobs()->Remove(job);
}

void MainSystem::ForgetFiles(int index, int kind) {
    std::map<int, MobCharacterFiles*>& files = reinterpret_cast<std::map<int, MobCharacterFiles*>&>(m_slots[index]);
    std::map<int, MobCharacterFiles*>::iterator it = files.find(kind);
    if (it == files.end()) return;
    delete it->second;
    files.erase(it);
}

// Starts to load the characters that a fighter turns into with its awoken skill.
void MainSystem::LoadForms(int index, MainSystemPlayer* player) {
    m_forms4f7c[index][0].Clear();
    m_forms4f7c[index][1].Clear();
    m_forms4f7c[index][2].Clear();
    const int id = player->m_skillSet44;
    MainSystemSkill* skill = sub_140262880(8, id);
    if (!skill) return;
    const short* charas = &skill->m_value46;
    const short* costumes = &skill->m_aura40;
    const short* skills = &skill->m_value4c;
    for (int i = 0; i < 3; ++i) {
        if (charas[i] <= -1 && !sub_140263180(id, 0x20000000) && !sub_140263180(id, 0x40000000) && skills[i] <= -1) continue;
        MobCharacterFiles* files = XG_NEW MobCharacterFiles(index);
        if (!files) continue;
        ForgetFiles(index, i + 1);
        {
            Common::CharaResourceParam setup(player->m_chara00, player->m_costume04, 0x400);
            if (charas[i] > -1 && costumes[i] > -1) {
                setup.m_chara00 = charas[i];
                setup.m_costume04 = costumes[i];
                setup.m_unk28 = 1;
                setup.m_unk38 = 1;
                setup.m_unk3c = i;
                reinterpret_cast<MainSystemVfxLoad*>(dat_141568368)->sub_1409644b0(2, charas[i], 0, 1, 1);
            }
            reinterpret_cast<std::map<int, MobCharacterFiles*>&>(m_slots[index]).insert(std::pair<const int, MobCharacterFiles*>(i + 1, files));
            files->Load(&setup, 0);
        }
        MainSystemForm& form = m_forms4f7c[index][i];
        form.m_chara00 = charas[i];
        form.m_costume04 = costumes[i];
        form.m_skills08 = skills[i];
        if (skill->m_flags58 & 4) {
            form.m_each14 = 1;
        } else if (i == 0) {
            if (sub_140263180(id, 0x20000000)) form.m_value0c = 1;
            if (sub_140263180(id, 0x40000000)) form.m_value10 = 1;
        }
    }
}

// Views for the creation of a fighter. GUESS: all names.
#define FORM_FILES(index, form) (reinterpret_cast< ::MobBattleSys*>(this)->GetFormFiles(index, form))
#define FILES_CHARA(files) (reinterpret_cast<Common::CharaUnk30*>((files)->GetBcs()))
struct MainSystemAvatar {
    unsigned char unk00[0x24];
    int m_value24;
    short m_values28[5];
};
struct MainSystemPad : MainSystemInput {
    MainSystemPad();                           // 0x1401fb1c0
    void sub_1401fbe80();
    unsigned char unk00[0x1d0];
};
struct MainSystemCommand {
    explicit MainSystemCommand(MainSystemInput* pad);  // 0x1401f5f10
    unsigned char unk00[0x14];
    int m_remote14;
    unsigned char unk18[0x1038];
};
struct OozaruMobView {
    OozaruMobView(const MobPlace& place, int control);     // 0x14013a610
    unsigned char unk00[0x6770];
};
struct CellMaxMobView {
    CellMaxMobView(const MobPlace& place, int control);    // 0x1400bb970
    unsigned char unk00[0x6770];
};
struct BlackHoleMobView {
    BlackHoleMobView(const MobPlace& place, int control);  // 0x1400ba830
    unsigned char unk00[0x6750];
};
int IsOzaru(const char* code);                 // 0x14013ae10
int IsCellMax(const char* code);               // 0x1400bc340
int sub_1400badf0(const char* code);           // whether it is the black hole
struct MainSystemBattleAI {
    explicit MainSystemBattleAI(Mob* mob);     // 0x14006f240
    virtual ~MainSystemBattleAI();
    void* sub_14006f8a0(int keep);
    void sub_1400700c0(void* file);
    unsigned char unk08[0x378];
};
struct MainSystemRelation {
    virtual ~MainSystemRelation();
    virtual MainSystemRelation* Create();
};
struct MainSystemRelationHolder {
    void* unk00;
    MainSystemRelation* m_factory08;
};
extern MainSystemRelationHolder* g_14157fd80;
struct MainSystemSetupResources {
    void sub_140295890(MobStatsB0* stats, const MainSystemPlayer* setup, MainSystemSession* players, int flag, bool online, int bonus, int index);
};
#define SETUP_RESOURCES (reinterpret_cast<MainSystemSetupResources*>(g_141568318))
struct MainSystemSessionParty {
    int sub_140092930(int index);
};
#define PARTY (reinterpret_cast<MainSystemSessionParty*>(&m_session7c))
struct MainSystemOnlineRoom {
    bool IsOnline();                           // 0x140850b50
};
struct MainSystemQuestNames {
    std::string sub_140801ed0(int player, int kind);
};
struct MainSystemNewCast {
#define CAST_SLOT(n) virtual void vf##n();
#define CAST_SLOTS(n) CAST_SLOT(n##0) CAST_SLOT(n##1) CAST_SLOT(n##2) CAST_SLOT(n##3) CAST_SLOT(n##4) \
    CAST_SLOT(n##5) CAST_SLOT(n##6) CAST_SLOT(n##7) CAST_SLOT(n##8) CAST_SLOT(n##9)
    CAST_SLOT(00) CAST_SLOT(01) CAST_SLOT(02) CAST_SLOT(03) CAST_SLOT(04) CAST_SLOT(05)
    virtual void SetMob(Mob* mob, const MainSystemPlayer* setup);  // slot 6
    CAST_SLOT(07) CAST_SLOT(08) CAST_SLOT(09)
    CAST_SLOTS(1) CAST_SLOTS(2) CAST_SLOTS(3) CAST_SLOTS(4) CAST_SLOTS(5) CAST_SLOTS(6) CAST_SLOTS(7)
    CAST_SLOT(80) CAST_SLOT(81) CAST_SLOT(82) CAST_SLOT(83) CAST_SLOT(84) CAST_SLOT(85) CAST_SLOT(86)
    virtual int GetNameKind();                 // slot 87
#undef CAST_SLOTS
#undef CAST_SLOT
    int GetPlayerIndex();                      // 0x1407de420
    void SetName(const char* name, int arg);   // 0x1407def40
    unsigned char unk008[0x2f0];
    unsigned int m_flags2f8;
    unsigned char unk2fc[0x24];
    float m_pos320[4];
    unsigned char unk330[0x1c];
    int m_player34c;
};
struct MainSystemQuestCasts {
    MainSystemNewCast* sub_1407e33f0(int index);
};
#define QUEST_CASTS(quest) (reinterpret_cast<MainSystemQuestCasts*>((quest)->m_list960))
void* sub_140298090(Common::CharaUnk30* chara, int kind);

static __forceinline void SetBattleAI(MobBadStatus& status, MainSystemBattleAI* ai) {
    MainSystemBattleAI*& hook = reinterpret_cast<MainSystemBattleAI*&>(status.m_hook1f0);
    void* file = hook ? hook->sub_14006f8a0(1) : nullptr;
    delete hook;
    hook = ai;
    if (ai) ai->sub_1400700c0(file);
}
static __forceinline void SetRelation(MobBadStatus& status, MainSystemRelation* relation) {
    MainSystemRelation*& now = reinterpret_cast<MainSystemRelation*&>(status.m_relation1e8);
    delete now;
    now = relation;
}

// Makes the fighter of a player and gives it what it was set up with.
void MainSystem::OnBattleCreateChar(const MainSystemMobParam* param, int withOthers) {
    const int index = param->m_index00;
    if (static_cast<unsigned int>(index) > 13 || m_players3a58[index]) return;
    MobCharacterFiles* files = FORM_FILES(param->m_player04, 0);
    if (!files) return;
    Common::CharaUnk30* chara = FILES_CHARA(files);
    if (!chara) return;
    MainSystemPlayer* setup = &m_session7c.m_players64[index];
    setup->m_chara00 = chara->m_chara_code;
    setup->m_costume04 = chara->m_unkd4;
    setup->m_partSet10 = param->m_partSet08;
    setup->m_control14 = param->m_control0c;
    setup->m_side18 = param->m_side10;
    reinterpret_cast<int&>(setup->m_flags1c) = param->m_flags48 & ~1;
    const MainSystemAvatar* avatar = reinterpret_cast<const MainSystemAvatar*>(reinterpret_cast<Common::AvatarDataManager*>(g_141568240)->FindEntry(index));
    if (avatar) {
        setup->m_valuesa0[0] = avatar->m_values28[0];
        setup->m_valuesa0[1] = avatar->m_values28[1];
        setup->m_valuesa0[2] = avatar->m_values28[2];
        setup->m_valuesa0[3] = avatar->m_values28[3];
        setup->m_valuesa0[4] = avatar->m_values28[4];
        if (!(g_14157f2b8->m_mode14 == 1 && m_session7c.m_value14 == 16)) setup->m_valuec0 = avatar->m_value24;
    }
    if (g_14157f2b8->m_mode14 == 1 && reinterpret_cast<MainSystemResetManager*>(g_141568310->GetRoom())->GetMode() == 0x21) {
        setup->m_level20 = GetPlayerLevel(index);
    }

    {
        MobPlace place;
        place.m_index04 = index;
        place.m_setupFlags08 = reinterpret_cast<int&>(setup->m_flags1c);
        place.m_value0c = setup->m_valuef0;
        const char* code = GetCharacterCode(chara->m_chara_code);
        Mob* made;
        if (IsOzaru(code)) {
            place.m_mode00 = 1;
            made = reinterpret_cast<Mob*>(XG_NEW OozaruMobView(place, param->m_control0c));
        } else if (IsCellMax(code)) {
            place.m_mode00 = 2;
            made = reinterpret_cast<Mob*>(XG_NEW CellMaxMobView(place, param->m_control0c));
        } else if (sub_1400badf0(code)) {
            place.m_mode00 = 3;
            made = reinterpret_cast<Mob*>(XG_NEW BlackHoleMobView(place, param->m_control0c));
        } else {
            place.m_mode00 = 0;
            made = XG_NEW Mob(place, param->m_control0c);
        }
        m_players3a58[index] = made;
    }

    if (!m_inputs3ad0[index]) {
        m_inputs3ad0[index] = XG_NEW MainSystemPad;
        int pad = index;
        int arg = 1;
        if (m_session7c.GetLocalIndex() == index) {
            pad = GetInputPad(Common::InputMgr::GetInstancePtr(), 0);
            arg = 0;
        } else if (!m_session7c.m_split2c && !m_session7c.m_value40) {
            if (m_session7c.IsTimeStopMode()) {
                pad = 99;
                arg = 0;
            } else if (m_session7c.m_value44) {
                pad = -1;
                arg = 0;
            }
        } else if (m_session7c.GetLocalIndex() != index) {
            pad = GetInputPad(Common::InputMgr::GetInstancePtr(), 1);
            arg = 0;
        }
        m_inputs3ad0[index]->SetConfig(0, index);
        if (m_session7c.GetLocalIndex() == index) m_inputs3ad0[index]->SetConfig(6, index);
        m_inputs3ad0[index]->sub_1401fb790(pad, index, arg, nullptr);
    } else {
        static_cast<MainSystemPad*>(m_inputs3ad0[index])->sub_1401fbe80();
    }
    if (!m_controls3b40[index]) {
        m_controls3b40[index] = reinterpret_cast<MainSystemControl*>(XG_NEW MainSystemCommand(m_inputs3ad0[index]));
    } else {
        m_controls3b40[index]->vf01();
    }
    {
        Mob* mob = m_players3a58[index];
        MainSystemControl* control = m_controls3b40[index];
        mob->m_state4e8 = reinterpret_cast<MobState4E8*>(control);
        if (control) control->m_mob08 = mob;
    }
    switch (m_players3a58[index]->GetControlKind()) {
    case 1:
    case 3:
        reinterpret_cast<MainSystemCommand*>(m_controls3b40[index])->m_remote14 = 1;
        break;
    }
    MainSystemBattleAI* ai = XG_NEW MainSystemBattleAI(m_players3a58[index]);
    SetBattleAI(m_players3a58[index]->m_bad_status, ai);
    m_players3a58[index]->SetSlot27cc(param->m_owner4c);
    m_players3a58[index]->SetCharacterFiles(files);

    // The motions the others need for a fighter who takes over their skills.
    for (int i = 0; i < 14; ++i) {
        if (index == i || !FORM_FILES(i, 0)) continue;
        MobBody* body = m_players3a58[index]->m_body4d8;
        MobCharacterFiles* from = FORM_FILES(i, 0);
        Mob* other = m_players3a58[i];
        if (other && (other->m_stats0b0.m_flags00 & 0x40)) {
            from = FORM_FILES(i, other->GetFormValue320() + 1);
            if (!from) from = FORM_FILES(i, 0);
        }
        if (FILES_CHARA(from)) body->vf24(i + 25, sub_140298090(FILES_CHARA(from), 5));
        if (withOthers) {
            m_players3a58[index]->SetUltMotions(reinterpret_cast<MobPlayerSetup*>(setup), files, i,
                                                reinterpret_cast<MobPlayerSetup*>(&m_session7c.m_players64[i]), FORM_FILES(i, 0));
        }
    }
    if (m_session7c.IsTimeStopMode() == 1) {
        for (int i = 0; i < 14; ++i) {
            if (!GetMob(i) || !GetFiles(i, 0)) continue;
            MobBody* body = m_players3a58[index]->m_body4d8;
            void* motion = sub_140298090(FILES_CHARA(FORM_FILES(i, 0)), 0x28);
            if (motion) body->vf24(0x28, motion);
        }
    }
    if (g_14157fd80 && g_14157fd80->m_factory08) SetRelation(m_players3a58[index]->m_bad_status, g_14157fd80->m_factory08->Create());
    m_players3a58[index]->vf16(1, 1);
    m_players3a58[index]->Func0D9E10();

    MobStatsB0 stats = m_players3a58[index]->m_stats0b0;
    stats.Func118470(setup->m_level20, &m_session7c, PARTY->sub_140092930(index));
    const int flag = reinterpret_cast<int&>(setup->m_flags1c) & 0x40;
    const bool online = reinterpret_cast<MainSystemOnlineRoom*>(g_141568310->GetRoom())->IsOnline();
    MainSystemSetupResources* resources = SETUP_RESOURCES;
    resources->sub_140295890(&stats, setup, &m_session7c, flag, online, 0, PARTY->sub_140092930(index));
    if (!(stats.m_flags00 & 1) && g_14157f2b8->m_mode14 != 1 && !m_session7c.m_value58 && !setup->m_valuec8 && setup->m_valueb4 == -1) {
        setup->m_valueb4 = reinterpret_cast<const int*>(&stats)[0x2f0 / 4];
        setup->m_valueb8 = reinterpret_cast<const int*>(&stats)[0x2f0 / 4];
        if ((m_session7c.m_value40 || m_session7c.m_value44) && g_141568188 && !(stats.m_flags00 & 1) && g_141568188->sub_140278550(index)) {
            setup->m_valueb4 = -1;
            setup->m_valueb8 = -1;
        }
    }
    m_players3a58[index]->m_stats0b0 = stats;

    for (int i = 0; i < 9; ++i) m_players3a58[index]->LoadSkill(i, setup->m_skills34[i]);
    if (withOthers) {
        for (int i = 0; i < 14; ++i) {
            if (index == i || !GetFiles(i, 0)) continue;
            m_players3a58[index]->SetBorrowedUltimates(reinterpret_cast<MobPlayerSetup*>(setup), files, i,
                                                       reinterpret_cast<MobPlayerSetup*>(&m_session7c.m_players64[i]), GetFiles(i, 0));
        }
    }
    m_players3a58[index]->Func0D18B0();
    for (int i = 0; i < 14; ++i) {
        if (index == i || !GetFiles(i, 0)) continue;
        m_players3a58[index]->Func0D18A0(i, reinterpret_cast<MobPlayerSetup*>(&m_session7c.m_players64[i]));
    }
    if (setup->m_partSet10 >= 0) m_players3a58[index]->StartForm(setup->m_partSet10, 1, -1, 0, 0, 0, 0.0f);

    Eva::EmVector pos = param->m_pos20;
    if (g_14157f2b8->m_mode14 == 1) {
        MainSystemQuest* quest = g_1415681b8;
        if (quest && quest->m_list960 && index < Quest::GetPlayerCount()) {
            MainSystemNewCast* cast = QUEST_CASTS(quest)->sub_1407e33f0(index);
            if (cast && !(cast->m_flags2f8 & 0x100000)) {
                MainSystemQuestNames* names = *reinterpret_cast<MainSystemQuestNames**>(reinterpret_cast<unsigned char*>(quest) + 0x920);
                if (names) {
                    if (!(cast->m_flags2f8 & 0x8000000)) {
                        const std::string name = names->sub_140801ed0(cast->GetPlayerIndex(), cast->GetNameKind());
                        cast->SetName(name.c_str(), 1);
                    }
                    pos = reinterpret_cast<const Eva::EmVector&>(cast->m_pos320);
                }
            }
        }
    }
    m_players3a58[index]->SetPos(&pos, 0);
    m_players3a58[index]->SetDir(&param->m_dir30, 1);
    if (param->m_value44) m_players3a58[index]->SetAirborne();
    m_players3a58[index]->ChangeState(param->m_value40);
    if (GetHook(m_players3a58[index])) GetHook(m_players3a58[index])->sub_140070070(setup->m_skincc);
    if (g_14157f2b8->m_mode14 == 1) {
        MainSystemQuest* quest = g_1415681b8;
        if (quest->m_list960 && index < Quest::GetPlayerCount()) {
            MainSystemNewCast* cast = QUEST_CASTS(quest)->sub_1407e33f0(index);
            if (cast) {
                cast->m_player34c = index;
                cast->SetMob(m_players3a58[index], setup);
                m_players3a58[index]->vf63();
            }
        }
    }
    m_players3a58[index]->ApplyLevel(1);
    if (!m_loading6ec4[index]) m_loading6ec4[index] = 2;
}

struct MainSystemCostume {
    Common::ModelPartResource* sub_14029d2a0(int part);
    int sub_14029d1f0(std::list<Common::AttachResource*>* attachments);
};
MainSystemCostume* sub_140298150(Common::CharaUnk30* chara, int costume);
struct MainSystemHudKind {
    void sub_1401b6c30(const char* path, int kind);
};

// The kind of scouter a part is, by its flags (GUESS).
static __forceinline int GetPartKind(unsigned int flags) {
    if (flags & 8) return 1;
    if (flags & 0x10) return 2;
    if (flags & 0x20) return 3;
    if (flags & 0x40) return 4;
    if (flags & 0x200) return 5;
    return 0;
}

static __forceinline void FindAttachmentKind(const std::list<Common::AttachResource*>& attachments, int& kind) {
    for (std::list<Common::AttachResource*>::const_iterator it = attachments.begin(); it != attachments.end(); ++it) {
        if (!*it) continue;
        kind = GetPartKind((*it)->GetFlags());
        if (kind) break;
    }
}

static __forceinline int GetCostumeKind(MainSystemCostume* costume) {
    int kind = 0;
    for (int i = 14; i > 4; --i) {
        Common::ModelPartResource* part = costume->sub_14029d2a0(i % 10);
        if (!part) continue;
        kind = GetPartKind(part->GetFlags());
        {
            std::list<Common::AttachResource*> attachments;
            part->GetAttachments(&attachments);
            FindAttachmentKind(attachments, kind);
        }
        if (kind) return kind;
    }
    std::list<Common::AttachResource*> attachments;
    costume->sub_14029d1f0(&attachments);
    FindAttachmentKind(attachments, kind);
    return kind;
}

// Job: looks up which scouter each fighter wears and loads the picture for this player's one (GUESS).
void MainSystem::Job1685B0(Job::HandlePrefix* job) {
    int local = 0;
    if (NETWORK->sub_1401fda40()) local = MainSystemNetworkStart::sub_1401fd6d0();
    if (!(m_flags24 & 2)) {
        for (int i = 0; i < 14; ++i) {
            int kind = 0;
            MobCharacterFiles* files = GetFiles(i, 0);
            if (files) {
                Common::CharaUnk30* chara = FILES_CHARA(files);
                if (chara) {
                    MainSystemCostume* costume = sub_140298150(chara, chara->m_unkd4);
                    if (costume) kind = GetCostumeKind(costume);
                }
            }
            m_kindsd5a4[i] = kind;
            if (i == local && m_hud4a58) reinterpret_cast<MainSystemHudKind*>(m_hud4a58)->sub_1401b6c30("data/ui", kind);
        }
    }
    NEXT_JOB(2, Job1689A0);
}

// What JobFrame uses of the other parts. GUESS: all names; a name with an address was not looked into.
#define XG_FRAME_SLOTS4(n) virtual void n##0(); virtual void n##1(); virtual void n##2(); virtual void n##3();
#define XG_FRAME_SLOTS8(n) XG_FRAME_SLOTS4(n) virtual void n##4(); virtual void n##5(); virtual void n##6(); virtual void n##7();
#define XG_FRAME_SLOTS16(n) XG_FRAME_SLOTS8(n##a) XG_FRAME_SLOTS8(n##b)

struct FrameRules {
    XG_FRAME_SLOTS16(u0) XG_FRAME_SLOTS4(u1)
    virtual int vf20(int fighter);
    virtual int vf21(int fighter);
    virtual float vf22(int fighter);
};
struct FrameMode {
    XG_FRAME_SLOTS16(u0) virtual void vf16(); virtual void vf17();
    virtual int GetRule();
};
struct FrameEscort {
    XG_FRAME_SLOTS16(u0) XG_FRAME_SLOTS4(u1) virtual void vf20();
    virtual int GetKind();
};
// A fighter of a quest.
struct FrameCast {
    XG_FRAME_SLOTS16(u0) XG_FRAME_SLOTS16(u1)
    XG_FRAME_SLOTS4(u2) virtual void vf36();
    virtual Mob* GetMob();
    virtual void vf38(); virtual void vf39();
    XG_FRAME_SLOTS16(u4) XG_FRAME_SLOTS16(u5) XG_FRAME_SLOTS8(u7) XG_FRAME_SLOTS4(u8)
    virtual void vf84(); virtual void vf85(); virtual void vf86();
    virtual int GetStage();

    int GetPlayerIndex();                      // 0x1407de420
    int IsLocalTurn();                         // 0x1407de9b0

    unsigned char unk008[0x30];
    const char* m_data38;                      // the name is at +8
    unsigned char unk040[0x29c];
    int m_changesStage2dc;
    unsigned char unk2e0[0x18];
    unsigned int m_flags2f8;
    unsigned char unk2fc[0x08];
    unsigned int m_flags304;
    float m_health308;
    unsigned char unk30c[0x08];
    float m_maxHealth314;
    unsigned char unk318[0x40];
    int m_state358;
};
struct FrameQuest {
    int GetLeader(int side);                   // 0x1401183f0
    FrameCast* FindCast(int event);            // 0x14006a7a0
    int sub_14080f550(int stage);
    int sub_14080f310(int fighter);            // can be revived
    Mob* sub_140813f80(int fighter);
};
#define FRAME_QUEST(quest) (reinterpret_cast<FrameQuest*>(quest))
FrameCast* sub_1408147f0(Mob* mob);
int sub_140816c90();                           // whether a quest runs
int sub_140816f80();
int sub_140817db0();
int sub_140818a20(int player);
int sub_140818df0(int feature);
int sub_14080ab20(const char* code);
int sub_14080ab50(const char* code);
const wchar_t* sub_1408199b0(int stage, int side);
const wchar_t* sub_140815640(wchar_t* buffer, int count);
void sub_140618390(std::wstring* name, int chara, int costume, int fighter, int arg);

struct FrameTarget {
    XG_FRAME_SLOTS8(u0) virtual void vf08(); virtual void vf09(); virtual void vf10();
    virtual const Eva::EmVector* GetPosition();
    virtual void vf12();
    virtual const Eva::EmVector* GetDirection();
    virtual int IsActive();
};
struct FrameGiant {
    int sub_1400bae70();
    int sub_1400bae80();
    int sub_1400baea0();
};
struct FrameArea {
    int IsChanging();                          // 0x1407ca470
};
struct FrameRoom {
    int sub_1408063d0(int fighter);
};
struct FrameErode {
    struct Subject {
        unsigned char unk00[0x30];
        int m_level30;
    };
    Subject* GetSubject();                     // 0x1402510f0
};
struct FrameBosses {
    FrameCast* sub_14081d950(int part);
};
struct FrameBreakables {                       // the same for two kinds of battle
    int sub_1401a50f0(int part, std::wstring* name, float* value, float* maximum);
    int sub_14024cca0(int part, std::wstring* name, float* value, float* maximum);
};
struct FrameBreakableOwner {
    FrameBreakables* Get();                    // 0x140361260
};

// The name in a quest event of one that is met on the stage.
struct FrameQuestChara {
    unsigned char unk00[0xa8];
    int m_isKeya8;
    std::string m_nameb0;
};
struct FrameMobSpec {
    int GetResult();                           // 0x140046ee0
    FrameQuestChara* GetQuestChara();          // 0x1407e6100
};
// A thing that a quest puts on the stage: an item, a character or a ball.
struct FrameObject {
    int GetState();                            // 0x14021c260; 0 item, 1 character, 2 ball, 3 goal
    const Eva::EmVector* GetPosition();        // 0x1403d0e40
    int IsVisible();                           // 0x1407c1d60
    int GetCastType();                         // 0x1407c1c30
    struct Chara {
        unsigned char unk00[0x18];
        int m_chara18;
        int m_costume1c;
    };
    unsigned char unk00[0x90];
    int m_ball90;
    unsigned char unk94[0x10];
    int m_casta4;
    unsigned char unka8[0x20];
    Chara* m_charac8;
    int m_isShownd0;
};
struct FrameObjects {
    FrameObject* sub_1408015c0(int index);
    int sub_1408010f0();
    int sub_1408010c0(int index);
    int GetCount() const { return static_cast<int>(m_objects08.size()); }
    void* unk00;
    std::vector<FrameObject*> m_objects08;
};

struct FrameTexts {
    const wchar_t* sub_140678360(int chara, int costume);  // name of a character
    const wchar_t* sub_1406786f0(const wchar_t* key);
    const wchar_t* sub_140678ed0(int stage);               // name of a stage
};
struct FrameMenu {
    FrameTexts* sub_140668cb0();
};
extern FrameMenu* g_1415681d0;

// The gates between the stages.
struct FrameGate {
    const char* m_name00;
};
struct FrameGates {
    FrameGate* sub_14014af70(int stage, int target);
    int sub_14014b080(int stage, int target);
};
struct FrameMapObject {
    unsigned char unk00[0xd0];
    Eva::EmVector m_posd0;
};
struct FrameMap {
    FrameMapObject* sub_140345d30(const char* name) const;
};
struct FrameStage {
    const void* sub_140269890(int marker);
    unsigned char unk000[0xaa0];
    std::vector<int> m_partsaa0;               // that can be broken and are shown
};
int sub_140337480(const void* marker);

// What the result counts.
struct FrameResultItem {
    int m_kind00;
    int m_id04;
    int m_count08;
    int unk0c[2];
};
struct FrameResultEntry {
    unsigned char unk00[0x30];
};
struct FrameResult {
    unsigned char unk000[0xd0];
    std::vector<FrameResultItem> m_itemsd0;
    std::vector<FrameResultItem> m_itemse8;
    unsigned char unk100[0x18];
    std::vector<FrameResultEntry> m_entries118;
    std::vector<FrameResultEntry> m_entries130;
};
struct FrameResultManager {
    FrameResult* GetData();                    // 0x140231450
};

struct FrameTimer {
    float sub_14017aa90();                     // the whole time
    float sub_14017aaa0();                     // the time that went by
};
struct FramePoints {
    int sub_1401a1e80(int side);
    int sub_1401a1e30();
    int sub_1401a1e10(int fighter);
    int sub_1401a1530(int fighter);
    void sub_1401a3a10();
};
#define FRAME_POINTS (reinterpret_cast<FramePoints*>(&m_subd5e0))
struct FrameGrabs {
    int sub_14014fc40(int fighter);
};
struct FrameTraining {
    void sub_1401014e0(int state, int action, int receiver, unsigned int conditions, unsigned int flags, unsigned int states,
                       unsigned int buttons, int bacId);
};
struct FrameCharaImage {
    int sub_1402a13b0(int chara, int costume, int form, int arg);
};
struct FrameBall {
    unsigned char unk00[8];
    int m_owner08;
    int m_place0c;
    unsigned char unk10[0x10];
    Eva::EmVector m_pos20;
};
struct FrameBalls {
    FrameBall* sub_1401f3ba0(int ball);
};

// The marks of the gates, the characters and the items on the screen.
struct FrameMarks {
    void sub_1401e1110(int gate, int isShown);
    void sub_1401e1130(int gate, const wchar_t* name, int state, int arg, const Eva::EmVector* position, const Eva::EmMatrix* projection,
                       const Eva::EmMatrix* view);
    void sub_1401e1a80(int chara, int isNear);
    void sub_1401e1aa0(int chara, const wchar_t* name, int kind, int isFar, const Eva::EmVector* position, const Eva::EmMatrix* projection,
                       const Eva::EmMatrix* view, int isActive);
    void sub_1401e1710(int item, int isNear);
    void sub_1401e1730(int item, int isFar, const Eva::EmVector* position, const Eva::EmMatrix* projection, const Eva::EmMatrix* view);
    void sub_1401e1be0(int value, int isOff);
    float sub_1401e0b30();
    float sub_1401e0b20();
};
// Who is shown on a screen, with the buttons that can be pressed.
struct FrameHudCast {
    int GetValueC4();                          // 0x140155d90
    void sub_1401c0130(int direction);
};
struct FrameHudLine {
    void sub_14017ab30(int flags, int on);
};
struct FrameHudSwitch {
    int sub_1401aed50(int arg);
};
struct FrameHud {
    void sub_1401b8d90(float time);
    void sub_1401b8d80(int own, int other);
    void sub_1401b8e30(int points);
    void sub_1401b8080(float own, float other);
    void sub_1401b8090(float own, float other);
    void sub_1401b81e0(int form, int state, int action, int receiver, int changes, unsigned int conditions, unsigned int flags,
                       unsigned int states, unsigned int buttons, int isNi2, int isBusy, int isHit, unsigned __int64 code);
    void sub_1401b81f0(int state, int combo, int action, int receiver, unsigned int conditions, unsigned int flags, unsigned int states,
                       unsigned int buttons, int skillType, int bacId);
    const wchar_t* sub_1401b50f0(int group, const char* key);
    FrameHudCast* sub_1401b4e20(int screen);
    FrameHudLine* sub_1401b5160(int index);

    unsigned char unk00000[0x1ba70];
    FrameMarks m_marks1ba70;
    unsigned char unk1ba71[0x1ea60 - 0x1ba71];
    Eva::EmVector m_pos1ea60;
    unsigned char unk1ea70[0x1fd90 - 0x1ea70];
    FrameHudSwitch m_switch1fd90;
    unsigned char unk1fd91[0x1feb0 - 0x1fd91];
    unsigned char m_stages1feb0[0x21c60 - 0x1feb0];
    unsigned char m_target21c60[0x10];
};
#define FRAME_HUD (reinterpret_cast<FrameHud*>(m_hud4a58))
#define FRAME_COCKPIT (reinterpret_cast<HudCockpit*>(m_hud4a58))

struct FrameButton {
    XG_FRAME_SLOTS4(u0) virtual void vf04();
    virtual int IsHeld();
    virtual int IsPressed();
};
struct FrameSystem {
    virtual void vf00(); virtual void vf01(); virtual void vf02();
    virtual int vf03();
};
struct FramePad {
    FrameButton* m_buttons00[23];
};
struct FrameInput {
    struct Device {
        int m_kind00;
        int unk04[4];
    };
    unsigned char unk000[0x8d0];
    Device m_devices8d0[3];
};
#define FRAME_INPUT (reinterpret_cast<FrameInput*>(Common::InputMgr::GetInstancePtr()))

void sub_1408564f0(int index, int* first, int* second);
int sub_1408566d0(int index);

// An item on the stage, the nearest one comes first.
struct FrameItem {
    Eva::EmVector m_pos00;
    float m_distance10;
    int m_isNear14;
    int m_isFar18;
};
inline bool IsNearer(const FrameItem& a, const FrameItem& b) { return a.m_distance10 < b.m_distance10; }

inline Eva::EmVector FrameSubtract(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_sub_ps(a.v, b.v);
    return a;
}
inline float FrameDot(const Eva::EmVector& a) { return a.y * a.y + a.x * a.x + a.z * a.z; }
// The place that a matrix moves the origin to.
inline Eva::EmVector FrameTransform(const Eva::EmMatrix& matrix) {
    const Eva::EmVector zero = Eva::EmMathConst::vZero;
    const __m128* rows = reinterpret_cast<const __m128*>(&matrix);
    Eva::EmVector out;
    out.v = _mm_add_ps(rows[3], _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(zero.v, zero.v, 0x00), rows[0]),
                                                      _mm_mul_ps(_mm_shuffle_ps(zero.v, zero.v, 0x55), rows[1])),
                                           _mm_mul_ps(_mm_shuffle_ps(zero.v, zero.v, 0xaa), rows[2])));
    return out;
}
// An angle from 0 to a whole turn.
inline float FrameTurn(float angle) {
    float steps = angle * 10430.378f;
    steps = steps >= 0.0f ? steps + 0.5f : steps - 0.5f;
    steps = static_cast<float>(static_cast<int>(steps));
    return static_cast<float>(static_cast<unsigned short>(static_cast<int>(steps))) * 9.58738019e-05f;
}
inline bool IsLocalKind(int kind) { return (kind & ~2) == 0; }
inline int FindPart(int part) {
    FrameStage* stage = reinterpret_cast<FrameStage*>(dat_1415827e8);
    if (!stage) return -1;
    for (unsigned int i = 0; i < static_cast<unsigned int>(stage->m_partsaa0.size()); ++i) {
        if (stage->m_partsaa0[i] == part) return i;
    }
    return -1;
}
inline int GetEscorted(MainSystemQuest* quest, int fighter) {
    if (!sub_140816f80()) return 0;
    MainSystemQuestPart* part = quest->m_part990;
    if (!part) part = quest->m_part998;
    if (!part) part = quest->m_part9a0;
    return part ? part->vf18(fighter) : 0;
}

// Job: gives the display over the picture what it shows in this frame. It runs in section 19, after the fighters have moved and thought,
// and before JobHud moves the display in section 20. The order of a frame is in AddUpdateJobs, AddMobJobs and AddDrawJobs.
void MainSystem::JobFrame(Job::HandlePrefix* job) {
    if ((!&m_sub58 || m_sub58.Func0431E0() == -1) && !sub_140155dd0() && (m_flags24 & 1)) return;
    if (!m_hud4a58) return;
    CameraManager* manager = CameraManager::GetInstancePtr();
    Eva::EmCamera* camera = manager->GetCamera();
    if (!camera) return;
    const int cameraIndex = manager->GetIndex(nullptr);
    int isDivided = 0;  // two fighters are shown
    const int local = m_session7c.GetLocalIndex();
    if (static_cast<unsigned int>(local) >= 14) return;
    Mob* localMob = m_players3a58[local];
    if (!localMob) return;
    Mob* subject = manager->GetSubject();  // the one that the camera follows
    if (!subject) {
        if (m_session7c.IsTimeStopMode() != 1) return;
        subject = m_players3a58[0];
        if (!subject) return;
    }

    // The two fighters that are shown.
    int first = subject->m_index44;
    int second = -1;
    if (m_session7c.m_split2c) {
        isDivided = 1;
        const Mob* target = manager->GetTarget();
        if (target) second = target->m_index44;
    } else if (m_session7c.m_online30) {
        MainSystemRoom* room = g_141568310->GetRoom();
        if (first != local) {
            // This player only watches the two that fight.
            isDivided = 1;
            Mob* other = nullptr;
            for (int i = 0; i < 14; ++i) {
                switch (room->GetMemberKind(i)) {
                case 1:
                    subject = GetPlayer(static_cast<unsigned int>(i));
                    first = -1;
                    if (subject) {
                        Mob* partner = subject->m_stats0b0.GetPartner();
                        if (partner) subject = partner;
                        first = subject->m_index44;
                    }
                    break;
                case 2:
                    other = GetPlayer(static_cast<unsigned int>(i));
                    second = -1;
                    if (other) {
                        Mob* partner = other->m_stats0b0.GetPartner();
                        if (partner) other = partner;
                        second = other->m_index44;
                    }
                    break;
                }
            }
            if (!subject) {
                subject = other;
                first = second;
                second = -1;
            }
        }
    }
    FRAME_COCKPIT->ChangeValueB74(0, first);
    FRAME_COCKPIT->ChangeValueB74(1, second);

    // The time and the points of the sides.
    FrameTimer* timer = reinterpret_cast<FrameTimer*>(&m_sub58);
    FRAME_COCKPIT->SetFlags23a44(4, static_cast<int>(timer->sub_14017aa90()) <= 0);
    const float whole = timer->sub_14017aa90();
    FRAME_HUD->sub_1401b8d90(whole - timer->sub_14017aaa0());
    const int hasSides = m_session7c.Func0928D0();
    FRAME_COCKPIT->SetFlags23a44(0x40, hasSides);
    if (hasSides) {
        const int side = m_session7c.m_players64[local].m_side18;
        const int otherSide = (side != 2 ? 1 : 0) + 1;
        const int own = FRAME_POINTS->sub_1401a1e80(side);
        const int others = FRAME_POINTS->sub_1401a1e80(otherSide);
        const int points = FRAME_POINTS->sub_1401a1e30();
        FRAME_HUD->sub_1401b8d80(own, others);
        FRAME_HUD->sub_1401b8e30(points);
        float ownMax = 0.0f;
        float otherMax = 0.0f;
        float ownHealth = 0.0f;
        float otherHealth = 0.0f;
        FrameQuest* leaders = FRAME_QUEST(g_1415681b8);
        const int ownLeader = leaders->GetLeader(side);
        const int otherLeader = leaders->GetLeader(otherSide);
        const FrameCast* cast = leaders->FindCast(ownLeader);
        if (cast) {
            ownMax = cast->m_maxHealth314;
            ownHealth = cast->m_health308;
        }
        cast = leaders->FindCast(otherLeader);
        if (cast) {
            otherMax = cast->m_maxHealth314;
            otherHealth = cast->m_health308;
        }
        FRAME_HUD->sub_1401b8080(ownMax, otherMax);
        FRAME_HUD->sub_1401b8090(ownHealth, otherHealth);
    }

    // Where the camera looks, for the radar.
    const Eva::EmMatrix* projection = &camera->GetProjectionMatrix();
    const Eva::EmMatrix* view = &camera->GetViewMatrix();
    const Eva::EmVector& position = camera->GetPosition();
    const Eva::EmVector look = FrameSubtract(camera->GetInterest(), position);
    FRAME_COCKPIT->SetValueB90(FrameTurn(atan2f(look.x, look.z)));
    if (m_session7c.m_split2c) FRAME_COCKPIT->SetFlags23a40(4, 0);
    int counts[2] = {0, 0};  // fighters of the two sides
    const int stage = reinterpret_cast<MainSystemStageJobs*>(m_stage4a68)->m_id928;
    if (manager->GetIndex(nullptr) == 1) {
        const int isOff = manager->GetValue98() == 0 ? 1 : 0;
        FRAME_HUD->m_marks1ba70.sub_1401e1be0(manager->GetValue9c(), isOff);
    }

    MainSystemQuest* quest = g_1415681b8;
    FrameObjects* objects = nullptr;
    int isHidden = 0;  // the display of the stages is over the controls (GUESS)

    // The stages of a quest, the gates between them, and what stands on this one.
    if (m_session7c.m_mode04 == 1) {
        const int kind = m_session7c.m_value14;
        const int number = m_session7c.m_value18;
        HudSub_29* map = reinterpret_cast<HudSub_29*>(FRAME_HUD->m_stages1feb0);
        FrameMarks* marks = &FRAME_HUD->m_marks1ba70;
        map->SetModeText(kind, number);
        if (kind == 16) {
            map->ShowText9(kind, number);
        } else {
            map->ShowText1(kind, number);
            map->ShowText4(kind, number);
        }

        std::vector<int> stages;
        if (sub_140816c90()) {
            const short* ids = quest->m_stages468;
            if (ids) {
                for (unsigned int i = 0; i < 16; ++i) {
                    const int id = ids[i];
                    if (id >= 0 && stages.size() <= 4) stages.push_back(id);
                }
            }
        } else {
            stages.push_back(stage);
        }
        int isSpecial = 0;  // a rule of the quest shows a stage of its own
        if (g_14157f2b8->m_mode14 == 1) {
            const int fighter = localMob->m_index44;
            MainSystemQuest* rules = g_1415681b8;
            if (rules && rules->IsPartKind3() && !rules->Func1561A0(fighter) &&
                !(rules->m_rulesA08 && rules->m_rulesA08->vf21(fighter)) && rules->m_rulesA08) {
                isSpecial = rules->m_rulesA08->vf20(fighter);
            }
        }
        std::vector<HudSub_29::GroupInput> groups;
        groups.reserve(4);
        int count = 1;
        if (isSpecial) {
            HudSub_29::GroupInput group;
            group.id = -1;
            group.links.reserve(4);
            group.id = 99;
            groups.push_back(group);
            stages.clear();
            stages.push_back(99);
        } else {
            count = static_cast<int>(stages.size());
            for (int i = 0; i < count; ++i) {
                HudSub_29::GroupInput group;
                group.id = -1;
                group.links.reserve(4);
                group.id = stages[i];
                for (int j = 0; j < count; ++j) {
                    FrameGates* gates = reinterpret_cast<FrameGates*>(&m_sub6f38);
                    const FrameGate* gate = gates->sub_14014af70(stages[i], stages[j]);
                    const int lock = gates->sub_14014b080(stages[i], stages[j]);
                    if (gate && !lock) group.links.push_back(stages[j]);
                }
                groups.push_back(group);
            }
        }
        map->SetGroups(groups);

        // What was found so far. Only the counts are shown.
        int found[4] = {0, 0, 0, 0};
        const FrameResult* result = reinterpret_cast<FrameResultManager*>(m_result4a88)->GetData();
        for (unsigned int i = 0; i < result->m_itemsd0.size(); ++i) {
            const FrameResultItem& item = result->m_itemsd0[i];
            if (item.m_kind00 < 0) continue;
            if (item.m_kind00 <= 5) found[1] += item.m_count08;
            else if (item.m_kind00 == 6) found[3] += item.m_count08;
            else if (item.m_kind00 == 8) found[2] += item.m_count08;
        }
        for (unsigned int i = 0; i < result->m_itemse8.size(); ++i) {
            const FrameResultItem& item = result->m_itemse8[i];
            if (item.m_kind00 < 0) continue;
            if (item.m_kind00 <= 5) found[1] += item.m_count08;
            else if (item.m_kind00 == 6) found[3] += item.m_count08;
            else if (item.m_kind00 == 8) found[2] += item.m_count08;
        }
        found[0] = static_cast<int>(result->m_entries118.size()) + static_cast<int>(result->m_entries130.size());
        const wchar_t* names[4];
        names[0] = FRAME_HUD->sub_1401b50f0(0, "BHD_STR_00_000");
        names[1] = FRAME_HUD->sub_1401b50f0(0, "BHD_STR_00_003");
        names[2] = FRAME_HUD->sub_1401b50f0(0, "BHD_STR_00_001");
        names[3] = FRAME_HUD->sub_1401b50f0(0, "BHD_STR_00_002");
        if (kind != 16) {
            for (int i = 0; i < 4; ++i) {
                map->SetGroupName(i, names[i]);
                map->SetGroupNumber(i, found[i]);
            }
        }
        isHidden = map->HasFlags(1) ? 0 : 1;

        // The gates of this stage.
        for (int i = 0; i < 4; ++i) marks->sub_1401e1110(i, 0);
        for (int i = 0; i < 5; ++i) {
            const Eva::EmVector zero = Eva::EmMathConst::vZero;
            FRAME_COCKPIT->SetPosition42a0(i, 0, 0, &zero);
        }
        int gateCount = 0;
        for (int i = 0; i < count; ++i) {
            HudSub_29::GroupInput group;
            group.id = -1;
            group.links.reserve(4);
            group.id = stages[i];
            int shown = 0;
            for (int j = 0; j < count; ++j) {
                const int target = stages[j];
                FrameGates* gates = reinterpret_cast<FrameGates*>(&m_sub6f38);
                const FrameGate* gate = gates->sub_14014af70(group.id, target);
                if (!gate) continue;
                int state = 0;
                const int lock = gates->sub_14014b080(group.id, target);
                switch (lock) {
                case 1:
                    state = 1;
                    break;
                case 2:
                    state = 2;
                    break;
                }
                map->SetRelation(group.id, target, state);
                if (group.id != stage || group.id == target) continue;
                const FrameMap* world = static_cast<int>(g_141587a58.size()) > 0 ? static_cast<const FrameMap*>(g_141587a58[0]) : nullptr;
                const FrameMapObject* object = world->sub_140345d30(gate->m_name00);
                if (!object) continue;
                const int mark = shown++;
                if (shown >= 4) continue;
                int wait = 0;
                if (lock == 2) wait = FRAME_QUEST(quest)->sub_14080f550(target);
                const Eva::EmVector* position = &object->m_posd0;
                marks->sub_1401e1110(mark, 1);
                const wchar_t* name = g_1415681d0->sub_140668cb0()->sub_140678ed0(target);
                if (m_session7c.Func0928D0()) name = sub_1408199b0(target, m_session7c.m_players64[local].m_side18);
                marks->sub_1401e1130(mark, name, wait, 0, position, projection, view);
                if (lock == 2) {
                    const Eva::EmVector pos = *position;
                    FRAME_COCKPIT->SetPosition42a0(gateCount, 1, wait, &pos);
                }
                ++gateCount;
            }
        }

        // The characters and the items of the quest.
        for (int i = 0; i < 6; ++i) marks->sub_1401e1a80(i, 0);
        objects = quest->m_objects918;
        if (objects) {
            std::vector<FrameItem> items;
            int charaCount = 0;
            for (int i = 0; i < objects->GetCount(); ++i) {
                FrameObject* object = objects->sub_1408015c0(i);
                if (!object) continue;
                Eva::EmVector pos = *object->GetPosition();
                const float distance = FrameDot(FrameSubtract(pos, localMob->m_pos1a70));
                const float farRange = marks->sub_1401e0b30();
                const int isFar = distance > farRange * farRange ? 1 : 0;
                const float nearRange = marks->sub_1401e0b20();
                const int isNear = distance > nearRange * nearRange ? 0 : 1;
                switch (object->GetState()) {
                case 1: {
                    const int mark = charaCount++;
                    if (charaCount >= 6 || !object->IsVisible()) break;
                    const int costume = object->m_charac8 ? object->m_charac8->m_costume1c : 0;
                    const int chara = object->m_charac8 ? object->m_charac8->m_chara18 : -1;
                    const wchar_t* name = g_1415681d0->sub_140668cb0()->sub_140678360(chara, costume);
                    wchar_t buffer[64];
                    if (sub_1402900c0(object->m_charac8 ? object->m_charac8->m_chara18 : -1)) {
                        // A character that a player made: the event has its name.
                        unsigned char* cast = static_cast<unsigned char*>(g_1415681b8->GetListEntry(object->m_casta4));
                        if (cast) {
                            FrameMobSpec* spec = reinterpret_cast<FrameMobSpec*>(cast + 0x40);
                            if (spec->GetResult() >= 0) {
                                const FrameQuestChara* data = spec->GetQuestChara();
                                if (data && !data->m_nameb0.empty()) {
                                    const std::string text(data->m_nameb0.c_str());
                                    mbstowcs(buffer, text.c_str(), 64);
                                    name = data->m_isKeya8 ? g_1415681d0->sub_140668cb0()->sub_1406786f0(buffer) : buffer;
                                }
                            }
                        }
                    }
                    pos.y += 1.0f;
                    const int type = object->GetCastType();
                    int isActive = 1;
                    const FrameCast* cast = static_cast<const FrameCast*>(g_1415681b8->GetListEntry(object->m_casta4));
                    if (cast) isActive = static_cast<unsigned int>(cast->m_state358 - 5) > 1 ? 1 : 0;
                    marks->sub_1401e1a80(mark, isNear);
                    marks->sub_1401e1aa0(mark, name, type, isFar, &pos, projection, view, isActive);
                    break;
                }
                case 0: {
                    pos.y += 0.5f;
                    FrameItem item;
                    item.m_distance10 = FrameDot(FrameSubtract(pos, FRAME_HUD->m_pos1ea60));
                    item.m_isNear14 = isNear;
                    item.m_isFar18 = isFar;
                    item.m_pos00 = pos;
                    items.push_back(item);
                    break;
                }
                }
            }
            std::sort(items.begin(), items.end(), IsNearer);
            int itemCount = 0;
            for (std::vector<FrameItem>::iterator it = items.begin(); it != items.end(); ++it) {
                const int mark = itemCount++;
                if (itemCount >= 6) continue;
                marks->sub_1401e1710(mark, it->m_isNear14);
                marks->sub_1401e1730(mark, it->m_isFar18, &it->m_pos00, projection, view);
            }
        }
    }

    // For each screen the buttons that do something now.
    int isShown = 0;
    for (int i = 0; i < 3; ++i) {
        int isOtherLocal = 0;
        if (m_session7c.m_value40 || m_session7c.m_value44) {
            Mob* other = GetScreenMob(1);
            if (other && other->GetControlKind() == 0) isOtherLocal = 1;
        }
        Mob* mob;
        if (i == 1) {
            if (!m_session7c.m_split2c && !m_session7c.m_value40 && !m_session7c.m_value44) continue;
            mob = GetScreenMob(1);
        } else {
            mob = localMob;
            if (isDivided) mob = subject;
        }
        if (!mob) continue;
        if (m_session7c.m_online30 && !mob->IsLocalPlayer()) {
            // Another player is watched.
            const int screen = manager->GetSubject() != subject ? 1 : 0;
            FRAME_COCKPIT->Start8200(screen, 4, 0, cameraIndex == 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, -1, -1, -1, -1, -1);
            FRAME_COCKPIT->Start8e40(screen, local, -1, nullptr, nullptr, nullptr, nullptr);
            continue;
        }
        FramePad* pad = static_cast<FramePad*>(mob->GetPad());
        if (!pad) continue;
        FrameHudCast* cast = FRAME_HUD->sub_1401b4e20(i);
        if (!cast) continue;
        int isPressed1 = 0;
        int isPressed2 = 0;
        int isPressed5 = 0;
        int isPressed0 = 0;
        if (pad->m_buttons00[1]) isPressed1 = pad->m_buttons00[1]->IsPressed();
        if (pad->m_buttons00[2]) isPressed2 = pad->m_buttons00[2]->IsPressed();
        if (pad->m_buttons00[5]) isPressed5 = pad->m_buttons00[5]->IsPressed();
        if (pad->m_buttons00[0]) isPressed0 = pad->m_buttons00[0]->IsPressed();
        pad->m_buttons00[3]->IsHeld();
        int canChoose = 1;
        if (g_14157f2b8->m_mode14 == 1) canChoose = sub_140817db0();

        const int state = cast->GetValueC4();
        if (state == 1 || state == 2 || isHidden) {
            isShown = 1;
        } else if (!isDivided && !m_session7c.m_value40 && !m_session7c.m_value44 && canChoose && mob->vf62()) {
            // It is beaten and can be helped or can choose what to do.
            int isSameSide = 0;
            const Mob* aimed = mob->GetAimed();
            if (aimed) isSameSide = sub_140156480(mob->m_index44, aimed->m_index44);
            FRAME_COCKPIT->Start8200(i, 3, 0, isDivided, isSameSide, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, -1, -1, -1, -1, -1);
            isShown = 1;
            if (isPressed1) cast->sub_1401c0130(0);
            else if (isPressed2) cast->sub_1401c0130(1);
            else if (isPressed5) cast->sub_1401c0130(2);
            else if (isPressed0) cast->sub_1401c0130(3);
        } else if (m_session7c.m_value40 && !isOtherLocal && i == 1) {
            FRAME_COCKPIT->Start8200(1, -1, 0, isDivided, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, -1, -1, -1, -1, -1);
        } else if (m_session7c.m_value44 && (isOtherLocal ? i == 0 : i == 1)) {
            FRAME_COCKPIT->Start8200(i, -1, 0, isDivided, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, -1, -1, -1, -1, -1);
        } else {
            FrameButton* skills = pad->m_buttons00[3];
            FrameButton* keys = pad->m_buttons00[22];  // the same with a keyboard (GUESS)
            const int canAct = !((mob->m_flags78 >> 4) & 1);
            int isKeyboard = 0;
            if (canAct && !isDivided && !reinterpret_cast<FrameSystem*>(ao::System::GetInstance())->vf03() &&
                ((skills && skills->IsHeld()) || (keys && keys->IsHeld() && Common::InputMgr::GetInstancePtr()->GetControlType() == 2))) {
                if (skills && skills->IsHeld() && keys && keys->IsHeld()) {
                    isKeyboard = Common::InputMgr::GetInstancePtr()->GetControlType() != 2 ? 1 : 0;
                }
                if (keys && keys->IsHeld() && Common::InputMgr::GetInstancePtr()->GetControlType() == 2) isKeyboard = 1;
                const int hasSkill = mob->GetSkillType() != -1 ? 1 : 0;
                int can[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
                if (!(mob->m_flags78 & 0x20) && FRAME_HUD->m_switch1fd90.sub_1401aed50(1)) {
                    can[0] = mob->CanUseSkill(0, 0);
                    can[1] = mob->CanUseSkill(1, 0);
                    can[2] = mob->CanUseSkill(2, 0);
                    can[3] = mob->CanUseSkill(3, 0);
                    can[4] = mob->CanUseSkill(4, 0);
                    can[5] = mob->CanUseSkill(5, 0);
                    can[6] = mob->CanUseSkill(6, 0);
                    can[7] = mob->CanUseSkill(8, 0);
                    can[8] = mob->CanUseSkill(8, 1);
                }
                int uses[7] = {-1, -1, -1, -1, -1, -1, -1};
                if (g_14157f0b8) {
                    const BtlStatsRecord* record = reinterpret_cast<BtlStats*>(g_14157f0b8)->GetRecord(mob->m_index44);
                    uses[0] = record->m_super908[0];
                    uses[1] = record->m_super908[1];
                    uses[2] = record->m_super908[2];
                    uses[3] = record->m_super908[3];
                    uses[4] = record->m_ultimate918[0];
                    uses[5] = record->m_ultimate918[1];
                    uses[6] = record->m_evasive920;
                }
                FRAME_COCKPIT->Start8200(i, 0, isKeyboard, isOtherLocal, hasSkill, can[0], can[1], can[2], can[3], can[4], can[5], can[6],
                                         can[7], can[8], uses[0], uses[1], uses[2], uses[3], uses[4], uses[5], uses[6]);
                isShown = 1;
            } else if (canAct && isDivided &&
                       ((skills && skills->IsHeld()) || (keys && keys->IsHeld() && FRAME_INPUT->m_devices8d0[i].m_kind00 == 8))) {
                if (skills && skills->IsHeld() && keys && keys->IsHeld()) {
                    isKeyboard = FRAME_INPUT->m_devices8d0[i].m_kind00 != 8 ? 1 : 0;
                }
                if (keys && keys->IsHeld() && FRAME_INPUT->m_devices8d0[i].m_kind00 == 8) isKeyboard = 1;
                const int hasSkill = mob->GetSkillType() != -1 ? 1 : 0;
                int can[8] = {0, 0, 0, 0, 0, 0, 0, 0};
                if (!(mob->m_flags78 & 0x20) && FRAME_HUD->m_switch1fd90.sub_1401aed50(1)) {
                    can[0] = mob->CanUseSkill(0, 0);
                    can[1] = mob->CanUseSkill(1, 0);
                    can[2] = mob->CanUseSkill(2, 0);
                    can[3] = mob->CanUseSkill(3, 0);
                    can[4] = mob->CanUseSkill(4, 0);
                    can[5] = mob->CanUseSkill(5, 0);
                    can[6] = mob->CanUseSkill(6, 0);
                    can[7] = mob->CanUseSkill(8, 0);
                }
                int uses[7] = {-1, -1, -1, -1, -1, -1, -1};
                if (g_14157f0b8) {
                    const BtlStatsRecord* record = reinterpret_cast<BtlStats*>(g_14157f0b8)->GetRecord(mob->m_index44);
                    uses[0] = record->m_super908[0];
                    uses[1] = record->m_super908[1];
                    uses[2] = record->m_super908[2];
                    uses[3] = record->m_super908[3];
                    uses[4] = record->m_ultimate918[0];
                    uses[5] = record->m_ultimate918[1];
                    uses[6] = record->m_evasive920;
                }
                // The game leaves out CanUseSkill(8, 1) here, so that the counts are one place too early.
                FRAME_COCKPIT->Start8200(i, 0, isKeyboard, isDivided, hasSkill, can[0], can[1], can[2], can[3], can[4], can[5], can[6],
                                         can[7], uses[0], uses[1], uses[2], uses[3], uses[4], uses[5], uses[6], -1);
                isShown = 1;
            } else {
                FRAME_COCKPIT->Start8200(i, -1, 0, isDivided, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, -1, -1, -1, -1, -1);
            }
        }

        // The skills, how often each was used, and the form it can change into.
        const int fighter = mob->m_index44;
        int form = -1;
        std::vector<int> ids(9);
        std::vector<int> isKind2(9);
        for (int slot = 0; slot < 9; ++slot) {
            int id = -1;
            const MobStatsB0::SkillData* skill = mob->m_stats0b0.GetSkills()[slot].m_data00;
            if (skill) id = static_cast<short>(skill->m_id08);
            ids[slot] = id;
            isKind2[slot] = mob->GetSkillKind(slot) == 2 ? 1 : 0;
            if (slot != 8 || !skill) continue;

            // The awoken skill: the highest form that there is enough ki for.
            bool isStepwise = false;
            int costs[3] = {300, 400, 500};
            switch (id) {
            case 25005:
                costs[1] = 300;
                costs[0] = 100;
                break;
            case 25040:
                costs[1] = -1;
                costs[0] = 100;
                break;
            case 25800:
            case 26350:
                isStepwise = true;
                costs[0] = 500;
                costs[1] = 500;
                break;
            }
            const int count = skill->m_count3c;
            const int current = MobStateUtil::GetAuraKind(mob);
            if (count > 0) {
                if (current + 1 >= count) {
                    form = -1;
                } else {
                    for (int level = count - 1; level >= 0; --level) {
                        if (static_cast<unsigned int>(level) >= 3) {
                            form = -1;
                            break;
                        }
                        if (costs[level] != -1 && mob->HasKi(static_cast<float>(costs[level]))) {
                            form = level;
                            if (!isStepwise || level <= current + 1) break;
                        }
                    }
                    if (form == -1 && current == -1) form = 0;
                    if (form >= count) form = count - 1;
                    if (form <= current) form = -1;
                }
            }
            const unsigned int isAwoken = mob->m_stats0b0.m_flags00 & 0x10;
            if (isAwoken && id == 25005 && static_cast<unsigned int>(mob->GetFormKind() - 4) > 2) form = -1;
            if (isAwoken && id == 27260) {
                if (current >= 0) form = -1;
            } else if (id == 27320 || id == 27321) {
                if (current == -1) {
                    form = 0;
                } else if (isAwoken) {
                    switch (current) {
                    case 0:
                        form = 1;
                        break;
                    case 1:
                        form = 1;
                        break;
                    case 2:
                        form = 2;
                        break;
                    default:
                        form = -1;
                        break;
                    }
                }
            }
        }
        std::vector<int> values(8);
        for (int j = 0; j < 8; ++j) values[j] = sub_1408566d0(j);
        std::vector<int> amounts(4);
        for (int j = 0; j < 4; ++j) {
            int item = -1;
            int amount = -1;
            if (!(m_flags24 & 0x4000)) sub_1408564f0(j, &item, &amount);
            amounts[j] = amount;
        }
        FRAME_COCKPIT->Start8e40(i, fighter, form, &ids, &isKind2, &values, &amounts);
    }

    // The balls and the goals on the radar.
    {
        int count = 0;
        int isBall[7] = {0, 0, 0, 0, 0, 0, 0};
        if (objects) {
            for (int i = 0; i < objects->GetCount(); ++i) {
                FrameObject* object = objects->sub_1408015c0(i);
                if (!object) continue;
                switch (object->GetState()) {
                case 2:
                    if (object->m_isShownd0) {
                        const int ball = object->m_ball90;
                        if (ball >= 0 && ball < 7) isBall[ball] = 1;
                        ++count;
                    }
                    break;
                case 3: {
                    const Eva::EmVector pos = *object->GetPosition();
                    const Eva::EmVector offset = Eva::EmMathConst::vZero;
                    FRAME_COCKPIT->SetRadarTarget(&pos, &offset);
                    break;
                }
                }
            }
            const int marked = objects->sub_1408010f0();
            if (marked > 0) {
                count += marked;
                for (int i = 0; i < marked; ++i) FRAME_COCKPIT->SetRowMark(i, objects->sub_1408010c0(i), 1);
            }
        }
        int isRowShown = 0;
        if (count > 0 && m_db4a70) {
            isRowShown = isShown == 0 ? 1 : 0;
            FrameBalls* balls = static_cast<FrameBalls*>(m_db4a70);
            int owned[14] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
            for (unsigned int i = 0; i < 7; ++i) {
                if (!isBall[i]) continue;
                const FrameBall* ball = balls->sub_1401f3ba0(i);
                if (ball && static_cast<unsigned int>(ball->m_owner08) <= 13) ++owned[ball->m_owner08];
            }
            for (unsigned int i = 0; i < 7; ++i) {
                const Eva::EmVector* pos = nullptr;
                Eva::EmVector offset = Eva::EmMathConst::vZero;
                if (isBall[i]) {
                    const FrameBall* ball = balls->sub_1401f3ba0(i);
                    if (ball) {
                        pos = &ball->m_pos20;
                        // Several balls of one fighter are shown side by side.
                        if (static_cast<unsigned int>(ball->m_owner08) <= 13 && owned[ball->m_owner08] >= 2) {
                            offset.x += (static_cast<float>(ball->m_place0c) - 0.5f) * 8.0f;
                        }
                    }
                }
                FRAME_COCKPIT->SetRadarOther(i, pos, &offset);
            }
        }
        FRAME_COCKPIT->SetRow(isRowShown, count);
    }
    if (m_session7c.m_online30 && !m_session7c.IsPlaying() &&
        g_141568310->GetRoom()->GetMemberKind(m_session7c.GetLocalIndex()) == 3) {
        GetScreenMob(0);
        GetScreenMob(1);
    }

    // The lines of the fighters. A partner is shown in the place of its owner.
    const int isFree = m_session7c.m_mode04 == 1 && m_session7c.m_value14 == 1 ? 1 : 0;
    const int isStory = m_session7c.m_mode04 == 1 && m_session7c.m_value14 == 0 ? 1 : 0;
    int isStopped = 0;  // time stands still for a fighter
    int order[14];      // the fighter in each place
    for (int i = 0; i < 14; ++i) order[i] = i;
    for (int i = 0; i < 14; ++i) {
        const Mob* mob = m_players3a58[i];
        if (mob && static_cast<unsigned int>(mob->m_stats0b0.m_partner300) <= 13) order[i] = mob->m_stats0b0.m_partner300;
    }
    if (isStory && order[0] != first) {
        order[first] = order[0];
        order[0] = first;
    }

    // How far the fighter that has to reach something still has to go, in percent (GUESS).
    {
        int kind = 0;
        if (sub_140816f80()) {
            if (quest->m_part990) kind = reinterpret_cast<FrameEscort*>(quest->m_part990)->GetKind();
            else if (quest->m_part998) kind = reinterpret_cast<FrameEscort*>(quest->m_part998)->GetKind();
        }
        int isFound = 0;
        float rate = 0.0f;
        if (kind) {
            int fighter = 0;
            for (; fighter < 14; ++fighter) {
                if (GetEscorted(quest, fighter)) break;
            }
            Mob* mob = fighter < 14 ? m_players3a58[fighter] : nullptr;
            if (mob) {
                FrameTarget* target = fighter < 8 ? reinterpret_cast<FrameTarget*>(m_objectsd140[fighter]) : nullptr;
                if (target && !target->IsActive()) target = nullptr;
                isFound = 1;
                if (target) {
                    Eva::EmVector hit = Eva::EmMathConst::vZero;
                    Eva::EmVector normal = Eva::EmMathConst::vZero;
                    float fraction = 0.0f;
                    const Eva::EmVector from = mob->m_pos1a70;
                    const Eva::EmVector pos = *target->GetPosition();
                    Eva::EmVector dir = FrameSubtract(*target->GetPosition(), from);
                    const float length = sqrtf(FrameDot(dir));
                    if (length != 0.0f) dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(1.0f / length));
                    Eva::EmVector to;
                    to.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(999.9f), dir.v), target->GetPosition()->v);
                    float offset = 5.3f;
                    CastSphere(offset, &pos, &to, 30, &hit, &normal, &fraction);
                    if (target->GetDirection()->y <= 0.0f) offset = -5.3f;
                    const float whole = sqrtf(FrameDot(FrameSubtract(from, hit)));
                    rate = (sqrtf(FrameDot(FrameSubtract(pos, hit))) + offset) / whole * 100.0f;
                }
            }
        }
        FRAME_COCKPIT->SetSwitch3ae0(kind, isFound, rate);
    }

    // The action of the fighter that is looked at, and the command it came from (GUESS: for training).
    {
        int isOwn = 0;
        Mob* mob = nullptr;
        if (m_session7c.m_value40 || m_session7c.m_value44) {
            isOwn = 1;
            mob = GetScreenMob(0);
        } else {
            const int id = reinterpret_cast<HudSub_34*>(FRAME_HUD->m_target21c60)->GetId();
            if (static_cast<unsigned int>(id) <= 13) mob = m_players3a58[id];
        }
        if (mob) {
            const Mob* aimed = mob->GetAimed();
            const BcmEntry* command = &mob->GetCommand()->m_bufferedResultEA0.m_resolvedEntry20;
            const int skillType = mob->GetSkillType();
            mob->GetRunningSkillIndex();
            int isNi2 = mob->m_stats0b0.m_model0c == sub_140290000("NI2") ? 1 : 0;
            if (mob->GetFormKind() == 0x1a) isNi2 = 1;
            int isBusy = 0;
            MainSystem* battle = MainSystem::GetInstancePtr();
            if (battle && reinterpret_cast<FrameGrabs*>(&battle->m_sub4d78)->sub_14014fc40(mob->m_index44)) isBusy = 1;
            int isHit = 0;
            if (mob->m_flags60 & 0x20000) {
                isHit = 1;
                mob->m_flags60 &= ~0x20000u;
            }
            if (isOwn) {
                if ((mob->m_flags5c & 0x10) && mob->HasSkillTelemetry()) {
                    const BcmEntry* used = reinterpret_cast<const BcmEntry*>(mob->GetOverride());
                    const int state = mob->m_sub11d0.m_state3f0;
                    const unsigned __int64 code = mob->GetOverrideValue1f0();
                    const int action = used->m_bacId20;
                    FRAME_HUD->sub_1401b81e0(mob->GetFormKind(), state, action, used->m_receiverType4c, 0, used->m_activatorConditions18,
                                             used->m_flags68, used->m_activatorState1c, used->m_buttonMask08, isNi2, isBusy, isHit, code);
                } else {
                    const int state = mob->m_sub11d0.m_state3f0;
                    const unsigned __int64 code = reinterpret_cast<unsigned __int64>(mob->Action().GetActiveSkillData());
                    const int changes = mob->Action().GetActionChangeCount();
                    const int action = command->m_bacId20;
                    FRAME_HUD->sub_1401b81e0(mob->GetFormKind(), state, action, command->m_receiverType4c, changes,
                                             command->m_activatorConditions18, command->m_flags68, command->m_activatorState1c,
                                             command->m_buttonMask08, isNi2, isBusy, isHit, code);
                }
            } else if (aimed) {
                if ((mob->m_flags5c & 0x10) && mob->HasSkillTelemetry()) {
                    const BcmEntry* used = reinterpret_cast<const BcmEntry*>(mob->GetOverride());
                    const int combo = aimed->m_comboCount1e8c;
                    const int state = mob->m_sub11d0.m_state3f0;
                    const int action = used->m_bacId20;
                    const int type = mob->GetSkillSlotType(mob->GetOverrideSlot());
                    FRAME_HUD->sub_1401b81f0(state, combo, used->m_bacId20, used->m_receiverType4c, used->m_activatorConditions18,
                                             used->m_flags68, used->m_activatorState1c, used->m_buttonMask08, type, action);
                } else {
                    FRAME_HUD->sub_1401b81f0(mob->m_sub11d0.m_state3f0, aimed->m_comboCount1e8c, command->m_bacId20,
                                             command->m_receiverType4c, command->m_activatorConditions18, command->m_flags68,
                                             command->m_activatorState1c, command->m_buttonMask08, skillType, mob->m_sub11d0.m_bacId0b8);
                }
            }
        }
        FRAME_COCKPIT->SetFlags23a40(0x400, m_session7c.m_value40 || m_session7c.m_value44);
        Mob* player = GetLocalMob();
        if (player) {
            const BcmEntry* command = &player->GetCommand()->m_bufferedResultEA0.m_resolvedEntry20;
            reinterpret_cast<FrameTraining*>(m_object3bb0)
                ->sub_1401014e0(player->m_sub11d0.m_state3f0, command->m_bacId20, command->m_receiverType4c,
                                command->m_activatorConditions18, command->m_flags68, command->m_activatorState1c,
                                command->m_buttonMask08, player->m_sub11d0.m_bacId0b8);
        }
    }

    // The line of a fighter: its bars, its name, what it aims at and what holds it back.
    for (int number = 0; number < 14; ++number) {
        int index = number;
        for (int i = 0; i < 14; ++i) {
            if (order[i] == number) {
                index = i;
                break;
            }
        }
        Mob* mob = m_players3a58[index];
        if (!mob) {
            FRAME_COCKPIT->SetFighterValue00(index, 0);
            continue;
        }
        int isLineShown = 1;
        if (mob->vf65()) {
            isLineShown = 0;
            if (isFree && IsLocalKind(mob->GetControlKind())) isLineShown = 1;
        }
        if (g_14157f2b8->m_mode14 == 1 && quest) {
            FrameCast* cast = sub_1408147f0(mob);
            if (cast) {
                if (!(cast->m_flags2f8 & 0x200000)) isLineShown = 0;
                else if (cast->m_flags2f8 & 0x2000) isLineShown = 1;
                else isLineShown = cast->IsLocalTurn() ? 1 : 0;
                if (m_session7c.Func0928D0() && !cast->m_state358) isLineShown = 1;
            }
        }
        FRAME_COCKPIT->SetFighterValue00(index, isLineShown);

        // Where the marks of the fighter go.
        MobStatsB0* stats = &mob->m_stats0b0;
        MobBody* body = mob->m_body4d8;
        Eva::EmMatrix matrix;
        body->vf72(matrix, 1);
        const Eva::EmVector foot = FrameTransform(matrix);
        Eva::EmMatrix headMatrix;
        body->vf72(headMatrix, 2);
        Eva::EmVector head = FrameTransform(headMatrix);
        if (mob->m_flags68 & 1) {
            mob->m_body4d8->vf66(&head, 0);
            head.y += 1.0f;
        }
        const Eva::EmVector center = mob->GetCenterPos();

        // The bars.
        float health = 0.0f;
        float ki = 0.0f;
        float gauge = 0.0f;
        float gaugeMax;
        float staminaMax = mob->GetBoostedFactor();
        float stamina = mob->GetStaminaRate() * staminaMax;
        const float* giant = nullptr;
        const float* giant2 = nullptr;
        const float* giant3 = nullptr;
        // Of the class of the mode.
        const float* rest = reinterpret_cast<const float*>(reinterpret_cast<const unsigned char*>(mob) + 0x66e0);
        if (mob->m_mode40 == 1) {
            FRAME_COCKPIT->SetFighterValueC0(index, 1);
            giant = rest;
            gaugeMax = giant[0x12];
        } else if (mob->m_mode40 == 2) {
            FRAME_COCKPIT->SetFighterValueC0(index, 1);
            giant2 = rest;
            gaugeMax = giant2[0x12];
            if (mob->Func0BC3B0()) FRAME_COCKPIT->SetFighterValueF4(index, 1);
            else FRAME_COCKPIT->SetFighterValueF4(index, 0);
        } else if (mob->m_mode40 == 3) {
            giant3 = rest;
            gaugeMax = giant3[0];
            FRAME_COCKPIT->SetFighterValueF4(index, 0);
            const int third = reinterpret_cast<FrameGiant*>(mob)->sub_1400bae80();
            const int second = reinterpret_cast<FrameGiant*>(mob)->sub_1400bae70();
            FRAME_COCKPIT->SetFighterValuesF8(index, reinterpret_cast<FrameGiant*>(mob)->sub_1400baea0(), second, third);
        } else {
            FRAME_COCKPIT->SetFighterValueC0(index, 0);
            gaugeMax = stats->m_factor0c0;
        }

        // The times of what makes it stronger or weaker: -1 lasts for good, 180 when no time is given.
        float time0 = 0.0f;
        float time1 = 0.0f;
        float time2 = 0.0f;
        int level2 = 0;
        float timeA = 0.0f;
        float timeB = 0.0f;
        float timeC = 0.0f;
        if (!mob->vf62()) {
            health = stats->m_value50;
            ki = stats->m_ki05c;
            if (giant) gauge = giant[0x13];
            else if (giant2) gauge = giant2[0x13];
            else if (giant3) gauge = giant3[1];
            else gauge = stats->m_hp0bc;
            if (g_14157f2b8->m_mode14 == 1) {
                FrameCast* cast = sub_1408147f0(mob);
                if (cast && cast->m_changesStage2dc == 1 && m_stage6f20 != cast->GetStage()) health = cast->m_health308;
            }
            MobObj11A8* effects = mob->m_bad_status.m_obj1f8;
            if (effects) {
                for (int i = 0; i < 13; ++i) {
                    int isOn = 0;
                    int level = 0;
                    float time = 0.0f;
                    effects->Func11CAC0(i, &isOn, &level, &time);
                    switch (i) {
                    case 0:
                        if (isOn) time0 = time;
                        break;
                    case 1:
                        if (isOn) time1 = time;
                        break;
                    case 2:
                        if (isOn) {
                            time2 = time;
                            level2 = level;
                        }
                        break;
                    case 3:
                        if (isOn) {
                            timeA = time;
                            if (timeA == 0.0f) timeA = 180.0f;
                        }
                        break;
                    case 4:
                        if (isOn) timeA = -1.0f;
                        break;
                    case 5:
                        if (isOn) {
                            timeB = time;
                            if (timeB == 0.0f) timeB = 180.0f;
                        }
                        break;
                    case 6:
                        if (isOn) timeB = -1.0f;
                        break;
                    case 7:
                        if (isOn) timeC = 180.0f;
                        break;
                    case 8:
                        if (isOn) timeC = -1.0f;
                        break;
                    }
                }
            }
            if (!(health > 0.0f)) health = 1.0f;
        }

        // What it aims at.
        int targetIndex = -1;
        int isMarker = 0;
        int isChara = 0;
        int isItem = 0;
        int isObject = 0;
        MobTarget* targeting = &mob->m_sub1fd0;
        const Mob* aimed = mob->GetAimed();
        const MobLockOnTarget* marker = targeting->GetMarker();
        FrameObject* object = reinterpret_cast<FrameObject*>(targeting->GetQuestObject());
        const void* point = targeting->GetPoint();
        if (index == m_session7c.GetLocalIndex()) FRAME_COCKPIT->SetValueB8c(-1);
        if (IsLocalKind(mob->GetControlKind())) {
            // Only one of them counts for a fighter of this machine.
            switch (targeting->GetKind()) {
            case 0:
            case 1:
                marker = nullptr;
                object = nullptr;
                point = nullptr;
                break;
            case 2:
                aimed = nullptr;
                object = nullptr;
                point = nullptr;
                break;
            case 3:
                aimed = nullptr;
                marker = nullptr;
                point = nullptr;
                break;
            case 4:
                aimed = nullptr;
                marker = nullptr;
                object = nullptr;
                break;
            }
        }
        if (aimed) {
            targetIndex = aimed->m_index44;
            if (mob->vf62() && sub_140156480(mob->m_index44, aimed->m_index44)) targetIndex = aimed->m_index44;
        } else if (marker) {
            for (unsigned int i = 0; i < 9; ++i) {
                const void* other = reinterpret_cast<FrameStage*>(m_stage4a68)->sub_140269890(i);
                if (other && marker == other) {
                    targetIndex = i;
                    break;
                }
            }
            isMarker = 1;
            if (targetIndex < 0) {
                // A part of the stage that can be broken.
                targetIndex = sub_140337480(marker);
                isMarker = 0;
                isObject = 1;
                if (index == m_session7c.GetLocalIndex()) {
                    std::wstring name(L"");
                    if (quest) {
                        FrameCast* boss = quest->m_bossesA10 ? quest->m_bossesA10->sub_14081d950(targetIndex) : nullptr;
                        if (boss) {
                            if (dat_1415827e8) {
                                const int part = FindPart(targetIndex);
                                name = g_1415681d0->sub_140668cb0()->sub_1406786f0(L"chara_event_000");
                                if (part >= 0) {
                                    FRAME_COCKPIT->SetValueB8c(part);
                                    FRAME_COCKPIT->SetText3b20(part, name.c_str(), boss->m_health308, boss->m_maxHealth314);
                                }
                            }
                        } else {
                            float value = 0.0f;
                            float maximum = 0.0f;
                            int isNamed = 0;
                            if (m_session7c.Func0928D0()) {
                                FrameBreakables* parts =
                                    reinterpret_cast<FrameBreakables*>(reinterpret_cast<unsigned char*>(this) + 0xf2b0);
                                if (parts) isNamed = parts->sub_1401a50f0(targetIndex, &name, &value, &maximum);
                            } else if (quest->m_partA00 && reinterpret_cast<FrameMode*>(quest->m_partA00)->GetRule() == 6) {
                                FrameBreakables* parts =
                                    quest->m_partA00 ? reinterpret_cast<FrameBreakableOwner*>(quest->m_partA00)->Get() : nullptr;
                                if (parts) isNamed = parts->sub_14024cca0(targetIndex, &name, &value, &maximum);
                            }
                            if (isNamed) {
                                const int part = FindPart(targetIndex);
                                if (part >= 0) {
                                    FRAME_COCKPIT->SetValueB8c(part);
                                    FRAME_COCKPIT->SetText3b20(part, name.c_str(), value, maximum);
                                }
                            }
                        }
                    }
                }
            }
        } else if (object) {
            if (objects) {
                for (int i = 0; i < objects->GetCount(); ++i) {
                    if (object == objects->sub_1408015c0(i)) {
                        targetIndex = i;
                        break;
                    }
                }
            }
            switch (object->GetState()) {
            case 0:
                isItem = 1;
                break;
            case 1:
                isChara = 1;
                break;
            default:
                continue;  // the rest of the line stays as it was
            }
        } else if (point) {
            for (int i = 0; i < 8; ++i) {
                const void* other = static_cast<unsigned int>(i) < 8 ? m_objectsd140[i] : nullptr;
                if (point == other) {
                    targetIndex = i;
                    isObject = 1;
                    break;
                }
            }
        }

        // The name. Two fighters in one body have that of their own one.
        const int input = targeting->m_input1d4;
        int chara = stats->m_model0c;
        int costume = stats->m_value10;
        int nameIndex = index;
        std::wstring name(L"");
        Mob* partner = stats->GetPartner();
        Mob* owner = partner ? partner : mob;
        const int ownerIndex = owner->m_index44;
        if (isStory) {
            FrameCast* own = nullptr;
            if (quest && quest->m_list960) {
                for (int i = 0; i < quest->m_list960->GetCount(); ++i) {
                    FrameCast* cast = static_cast<FrameCast*>(quest->m_list960->Get(i));
                    if (cast->GetPlayerIndex() == mob->GetEventId() &&
                        (sub_14080ab50(cast->m_data38 + 8) || sub_14080ab20(cast->m_data38 + 8))) {
                        own = cast;
                    }
                }
            }
            if (own && own->GetMob() == mob) {
                wchar_t buffer[64];
                memset(buffer, 0, sizeof(buffer));
                name = sub_140815640(buffer, 64);
            } else {
                sub_140618390(&name, owner->m_stats0b0.m_model0c, owner->m_stats0b0.m_value10, ownerIndex, 0);
            }
        } else {
            if (partner) {
                chara = owner->m_stats0b0.m_model0c;
                costume = owner->m_stats0b0.m_value10;
                nameIndex = ownerIndex;
            }
            sub_140618390(&name, chara, costume, nameIndex, 1);
        }
        if (g_14157f2b8->m_mode14 == 1 && partner) {
            FrameHudLine* line = FRAME_HUD->sub_1401b5160(0);
            if (line) line->sub_14017ab30(8, 1);
        }

        // Its place in the list of its side.
        const int side = m_session7c.m_players64[index].m_side18;
        int who = 0;  // 1: another machine or the computer controls it, 2: the second player (GUESS)
        if (mob->GetControlKind() == 1 || mob->GetControlKind() == 3) {
            who = 1;
        } else if (m_session7c.m_online30) {
            if (g_141568310->GetRoom()->GetMemberKind(ownerIndex) == 2) who = 2;
        } else if ((m_session7c.m_value40 || m_session7c.m_value44) && side != 1) {
            who = 2;
        }
        int place = 0;
        if (g_14157f2b8->m_mode14 == 1) {
            if (index < 14) place = index;
            else if (side == 1) place = counts[0]++ + 7;
            else if (side == 2) place = counts[1]++;
        } else if (!(m_session7c.m_online30 && mob->IsFlag78Bit18()) && !(mob->vf65() && who == 1)) {
            if (side == 1) place = counts[0]++;
            else if (side == 2) place = counts[1]++;
        }
        std::vector<int> skills(9);
        for (int i = 0; i < 9; ++i) {
            const MobStatsB0::SkillData* skill = stats->GetSkills()[i].m_data00;
            skills[i] = skill ? static_cast<short>(skill->m_id08) : -1;
        }
        int portrait = -1;
        int basePortrait = -1;
        if (m_charaImage4ab0) {
            FrameCharaImage* images = reinterpret_cast<FrameCharaImage*>(m_charaImage4ab0);
            portrait = images->sub_1402a13b0(chara, costume, mob->GetFormKind(), 1);
            basePortrait = images->sub_1402a13b0(chara, costume, -1, 1);
        }

        // What the rules of a quest say about it.
        int isOut = 0;
        int ruleValue = 0;
        float ruleTime = 0.0f;
        if (g_14157f2b8->m_mode14 == 1) {
            if (quest && quest->m_partA00 && reinterpret_cast<FrameMode*>(quest->m_partA00)->GetRule() == 3) {
                if (!GetEscorted(quest, number)) {
                    if (quest->m_rulesA08 && quest->m_rulesA08->vf21(number)) {
                        isOut = 1;
                    } else {
                        ruleValue = quest->m_rulesA08 ? quest->m_rulesA08->vf20(number) : 0;
                        ruleTime = quest->m_rulesA08 ? quest->m_rulesA08->vf22(number) : 0.0f;
                    }
                }
            } else if (sub_140818df0(12) || sub_140818df0(13)) {
                if (mob->m_sub11d0.m_state3f0 == 0x51) isOut = 1;
            }
        }
        int level = m_session7c.m_players64[index].m_level20;
        int isBoss = 0;
        int flag304 = 0;
        int playerValue = 0;
        int hasPoints = 0;
        int isRevivable = 0;
        int isAway = 0;
        if (quest) {
            if (m_session7c.m_mode04 == 1) {
                const int kind = m_session7c.m_value14;
                if (kind == 5) {
                    // The level of the dragon that is fought.
                    isBoss = GetEscorted(quest, index);
                    if (isBoss || (index == 6 && mob->GetQuestCastValue() != 0x34)) {
                        const FrameErode::Subject* dragon = quest->m_erode938 ? quest->m_erode938->GetSubject() : nullptr;
                        level = dragon ? dragon->m_level30 + 1 : 0;
                    }
                } else if (kind == 14) {
                    isBoss = GetEscorted(quest, index);
                    if (isBoss || ((index == 5 || index == 6) && mob->GetQuestCastValue() != 0x34)) {
                        const FrameErode::Subject* dragon = quest->m_erode938 ? quest->m_erode938->GetSubject() : nullptr;
                        level = dragon ? dragon->m_level30 + 1 : 0;
                    }
                } else if (kind == 12 || kind == 13) {
                    MainSystem* battle = MainSystem::GetInstancePtr();
                    Mob* other = battle ? battle->GetPlayer(static_cast<unsigned int>(index)) : nullptr;
                    if (other) {
                        const FrameCast* cast = FRAME_QUEST(quest)->FindCast(other->GetEventId());
                        if (cast) flag304 = (cast->m_flags304 >> 7) & 1;
                    }
                } else if (kind == 16) {
                    MainSystem* battle = MainSystem::GetInstancePtr();
                    Mob* other = battle ? battle->GetPlayer(static_cast<unsigned int>(index)) : nullptr;
                    if (other) {
                        FrameCast* cast = FRAME_QUEST(quest)->FindCast(other->GetEventId());
                        if (cast) playerValue = sub_140818a20(cast->GetPlayerIndex());
                    }
                    hasPoints = 1;
                }
            }
            isRevivable = FRAME_QUEST(quest)->sub_14080f310(number);
            int isChanging = 0;
            Mob* other = FRAME_QUEST(quest)->sub_140813f80(index);
            if (other) {
                if (IsLocalKind(other->GetControlKind())) isChanging = quest->m_room930->sub_1408063d0(index);
                else isChanging = reinterpret_cast<FrameArea*>(quest->m_demo908)->IsChanging();
            }
            const int isDemo = quest->m_demo908 && quest->m_demo908->Func771DD0() ? 1 : 0;
            isAway = isDemo | isChanging;
        }
        int isBroken;
        if (mob->m_mode40 == 2) isBroken = mob->Func0BC3B0();
        else if (mob->m_mode40 == 3) isBroken = mob->Func0BAE60();
        else isBroken = mob->Func0CFFE0();
        const int isMode3 = mob->m_mode40 == 3 ? 1 : 0;
        int points = 0;
        int pointRank = 0;
        if (hasPoints) {
            points = FRAME_POINTS->sub_1401a1e10(index);
            pointRank = FRAME_POINTS->sub_1401a1530(index);
        }
        if (g_14157f2b8->m_mode14 == 1 && m_session7c.Func0928D0()) {
            // The bar shows how long the way back to the stage takes.
            isRevivable = 0;
            stamina = 0.0f;
            staminaMax = 0.0f;
            if (mob->IsStageReturning()) {
                isRevivable = 1;
                stamina = mob->GetStageReturnTime();
                staminaMax = mob->GetStageReturnTotal();
            }
        }
        int isWaiting = 0;
        if (g_14157f2b8->m_mode14 == 1) {
            const FrameCast* cast = sub_1408147f0(mob);
            if (cast && !cast->m_state358) isWaiting = 1;
        }
        const int isForm40 = MobStateUtil::IsInForm40Or41(mob);
        float healthMax = stats->m_factor054;
        float kiMax = stats->m_maxKi060;
        if (BattleUtil::IsLocalRule7(mob)) {
            healthMax += BattleUtil::GetAllstarBuff(0);
            kiMax += BattleUtil::GetAllstarBuff(2);
            gaugeMax = BattleUtil::GetAllstarBuff(3) + gaugeMax;
        }
        if (!(timeC > 0.0f)) timeC = MobStateUtil::HidesTarget(mob) ? 0.1f : 0.0f;
        const int castValue = mob->GetQuestCastValue();
        const Eva::EmVector& targetPos = targeting->GetPos();
        FRAME_COCKPIT->SetFighter(index, stats->m_flags00 & 1, stats->m_model0c, portrait, basePortrait, stats->m_value10, chara,
                                  ownerIndex, name.c_str(), &center, &head, &foot, &targetPos, mob->m_motion1cb0[0], level, health,
                                  healthMax, ruleTime, stamina, staminaMax, ki, kiMax, gauge, gaugeMax, isAway, isBroken, isOut,
                                  ruleValue, isRevivable, side, place, who, reinterpret_cast<const HudSub_00::List*>(&skills), isMarker,
                                  isChara, isItem, isObject, targetIndex, -1, input, m_session7c.m_players64[index].m_flags1c & 0x20,
                                  isBoss, flag304, playerValue, mob->m_comboCount1e8c, castValue, time0, time1, time2, level2, timeC,
                                  timeA, timeB, mob->m_flags60 & 1, hasPoints, pointRank, points, isWaiting, isForm40, isMode3);
        if (Func156120(mob)) isStopped = 1;

        // The name of the skill it uses.
        int isHeld = 0;
        const char* running = static_cast<const char*>(mob->Action().GetActiveSkillData());
        if (running) {
            const std::string code(running);
            const std::string hpe("HPE");
            const std::string hpc("HPC");
            if (code == hpe || code == hpc) isHeld = 1;
        }
        const int state = mob->m_sub11d0.m_state3f0;
        if (mob->GetSkillType() == 1 && state != 0x34 && static_cast<unsigned int>(state - 0x2b) > 2) {
            // Of a fighter of another machine only what goes on from the last state that came.
            if (mob->IsLocal() || (mob->IsRemote() && mob->m_net2740.m_state19 == mob->m_net277c.m_state19 &&
                                   (mob->m_net2740.m_actions1a - mob->m_net277c.m_actions1a <= 1 || isHeld))) {
                const char* data = static_cast<const char*>(mob->Action().GetActiveSkillData());
                const int action = mob->GetCommand()->m_bufferedResultEA0.m_resolvedEntry20.m_bacId20;
                bool isSkillShown = true;
                if (data) {
                    // Some skills only count with some of their actions.
                    const std::string ckd("CKD");
                    const std::string ord("ORD");
                    const std::string dds("DDS");
                    const std::string gcc("GCC");
                    const std::string hze("HZE");
                    const std::string cfl("CFL");
                    const std::string bdkk("BDKK");
                    const std::string cxt("CXT");
                    const std::string cxk("CXK");
                    const std::string code(data);
                    isSkillShown = !(ckd == code);
                    if (ord == code) isSkillShown = false;
                    if (dds == code) isSkillShown = action % 100 == 0 ? isSkillShown : false;
                    if (gcc == code) isSkillShown = static_cast<unsigned int>(action % 100) <= 2 ? isSkillShown : false;
                    if (hze == code) isSkillShown = action % 100 == 0 ? isSkillShown : false;
                    if (cfl == code) isSkillShown = action % 100 == 0 ? isSkillShown : false;
                    if (bdkk == code) isSkillShown = static_cast<unsigned int>(action % 100) <= 1 ? isSkillShown : false;
                    if (cxt == code) isSkillShown = static_cast<unsigned int>(action % 100) <= 2 ? isSkillShown : false;
                    if (cxk == code) isSkillShown = static_cast<unsigned int>(action % 100) <= 2 ? isSkillShown : false;
                }
                if (isSkillShown) FRAME_COCKPIT->SetFighterValues110(index, 1, MobStateUtil::IsInCombiSkill(mob));
            }
        }
        const int step = MobStateUtil::GetFormStep(mob);
        const int third = owner->GetPortraitC(step);
        const int second = mob->GetPortraitB(step);
        FRAME_COCKPIT->SetPortraits(index, mob->GetPortraitA(step), second, third);
    }

    FRAME_COCKPIT->SetFlags23a44(2, isStopped);
    if (g_14157f2b8->m_mode14 == 1) FRAME_COCKPIT->SetValue23a54(sub_140817db0() == 0 ? 1 : 0);
    MainSystemQuestDemo* demo = g_1415681b8->m_demo908;
    FRAME_COCKPIT->SetFlags23a44(0x10, demo && demo->Func771DD0() ? 1 : 0);
    UpdateGuide();

    // The skills of the enemies that can be used again.
    if (m_hud4a58) {
        for (int i = 0; i < 14; ++i) {
            Mob* mob = m_players3a58[i];
            if (!mob || mob->vf62() || mob->GetControlKind() != 0) continue;
            if (!m_session7c.m_split2c) {
                const int player = m_session7c.GetLocalIndex();
                if (static_cast<unsigned int>(player) >= 14) continue;
                const Mob* localMob = m_players3a58[player];
                if (!localMob) continue;
                if (localMob != mob) {
                    if (!m_session7c.m_value44 && !m_session7c.m_value40) continue;
                    const Mob* aimed = localMob->GetAimed();
                    if (!aimed || aimed != mob) continue;
                }
            }
            const MobSkillSeal* seal = mob->m_bad_status.m_seal210;
            if (!seal) break;
            for (int slot = 0; slot < 9; ++slot) {
                if (!seal->HasJustEnded(slot)) continue;
                const int id = seal->GetId(slot);
                if (id >= 0) FRAME_COCKPIT->ShowGaugeText(mob->m_index44, id);
            }
        }
    }

    if (m_session7c.Func0928D0()) FRAME_POINTS->sub_1401a3a10();
}

}  // namespace Core
}  // namespace Battle
}  // namespace Game
}  // namespace XG
