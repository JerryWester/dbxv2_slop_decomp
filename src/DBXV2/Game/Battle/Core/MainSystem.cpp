#include "Game/Battle/Core/MainSystem.h"
#include "Eva/EmMath.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/EventFriendShipResource.h"
#include "Game/Battle/Hit.h"
#include "Game/Battle/HitCheck.h"
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/QTEControl.h"
#include "Game/Battle/SceneCtrl.h"
#include "Game/Battle/Shot/Manager.h"
#include "Game/Common/CSoundPlay.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GrassActionResourceLoader.h"
#include "Game/Common/InputMgr.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SceneResourceManager.h"
#include "Game/Common/ScrFade.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include "Job/Functor.h"
#include "Job/Helper.h"
#include "XG/Heap.h"
#include "ao/System.h"
#include "render_pass_x64/XG/SingletonObj.h"
#include <algorithm>

// The game passes methods of a fighter together with an adjustment of the object.
// This comes after Mob.h, where Mob has one base class.
namespace XG {
namespace Game {
namespace Battle {
class __multiple_inheritance Mob;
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
extern void sub_140154140(MainSystem* self);
extern void sub_1401646c0(MainSystem* self);

// Whether time goes on for a fighter.
__forceinline int MainSystem::IsMoving(Mob* mob) {
    return m_moving4af8 == mob || (m_moving4b00 & (1u << mob->m_index44)) != 0 || (!mob->GetFpfValue() && (m_flags24 & 0x100) == 0);
}

MainSystem::~MainSystem() {
    g_141580ca4 = 0;
    m_flags24 &= ~2u;
    sub_140154140(this);
    if (m_owned28 != nullptr) {
        delete m_owned28;
        m_owned28 = nullptr;
    }
}

// A frame of the fighters: they move, the hits are settled, then they are drawn up for the next frame.
void MainSystem::UpdateMobs() {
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
    sub_1401646c0(this);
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
        param.m_pos10 = *reinterpret_cast<const Eva::EmVector*>(entry->m_hitPos00);
        param.m_dir20 = *reinterpret_cast<const Eva::EmVector*>(entry->m_hitDir10);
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
    unsigned char unk3e8[0x908 - 0x3e8];
    MainSystemQuestDemo* m_demo908;
    unsigned char unk910[0x960 - 0x910];
    MainSystemQuestList* m_list960;
    unsigned char unk968[0x990 - 0x968];
    MainSystemQuestPart* m_part990;
    MainSystemQuestPart* m_part998;
    MainSystemQuestPart* m_part9a0;
    unsigned char unk9a8[0xa00 - 0x9a8];
    MainSystemQuestPart* m_partA00;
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
    unsigned char unk48[0x10];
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
    void sub_14020d850();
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
    void sub_140066e20();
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
    void sub_140146d90(float dt);
    void sub_140147890();
};
struct MainSystemSubCBD8View {
    void sub_140171540(float dt);
};
struct MainSystemStageB50 {
    void sub_140276cd0();
};
struct IMainSystemStage {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void* vf03();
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
        MainSystemHit* hit = reinterpret_cast<MainSystemHit*>(Hit::GetInstancePtr());
        if (hit) {
            hit->sub_140146d90(dt);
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
    m_count4a44 = 0;
    m_count4a54 = 0;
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
    m_objectd180 = nullptr;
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
                ReleaseBgm();
                Common::CSoundPlay::GetInstancePtr()->FadeOut(500);
                return;
            }
            if (list == 0) {
                quest->Func810150();
                ReleaseBgm();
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

void MainSystem::UpdateEffects(IMainSystemStage* stage) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    const float dt = Common::GetFrameDelta();
    if (dt > 0.0f && !(m_flags24 & 0x100)) {
        MainSystemSubD5E0* effects = static_cast<MainSystemSubD5E0*>(stage->vf03());
        if (effects) effects->sub_1401a2e50(dt);
    }
}

void MainSystem::UpdateStage(IMainSystemStage* stage) {
    if (!sub_140155dd0() && (m_flags24 & 1)) return;
    const float dt = Common::GetFrameDelta();
    if (dt > 0.0f && !(m_flags24 & 0x100)) {
        MainSystemStage* object = static_cast<MainSystemStage*>(stage->vf03());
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
    m_portraits4ab8->sub_140066e20();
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
    Func164830();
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
    memset(&m_files3bf8, 0, sizeof(m_files3bf8));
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
    Func164830();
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
    Func164830();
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
        LoadMob(i);
    }
    LoadCommon();
    LoadStage();
    if (m_session7c.Func0928D0()) m_subd5e0.sub_1401a2d20();
    GetJobs()->RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(2)), this,
                           &MainSystem::JobLoad, nullptr);
}

void MainSystem::Retry() {
    ResetBattle({&Mob::vf22, &Mob::vf24});
    if (m_hud4a58) {
        m_hud4a58->sub_1401b8e10(0x400, 1);
        m_hud4a58->sub_1401b8e10(0x200, 1);
        m_hud4a58->sub_1401b8e10(0x100, 1);
        if (m_hud4a58) reinterpret_cast<MainSystemHud19C30*>(reinterpret_cast<unsigned char*>(m_hud4a58) + 0x19c30)->sub_14020d850();
    }
}

void MainSystem::Reload() {
    if (!(m_flags24 & 0x40)) return;
    m_flags24 = (m_flags24 & 0xfffd7fbf) | 2;
    sub_140154140(this);
    Init(m_world6f00, m_arg6f08, &m_first1c18);
}

void MainSystem::SetFileState(int state) {
    m_fileStated568 = state;
    for (int i = 0; i < 14; ++i) {
        for (int k = 0; k < 16; ++k) {
            MainSystemFile* file = m_files3bf8.m_players000[i].m_files80[k];
            if (file) file->vf04(state);
        }
    }
    for (int k = 0; k < 8; ++k) {
        MainSystemFile* file = m_files3bf8.m_commone00[k];
        if (file) file->vf04(state);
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

}  // namespace Core
}  // namespace Battle
}  // namespace Game
}  // namespace XG
