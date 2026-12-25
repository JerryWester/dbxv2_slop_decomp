// More commands of the quest scripts that have a function of their own. The
// switch is in QuestCommands.cpp, the names of the numbers in QuestCommands.h.
#include "Game/Quest/QuestCommandViews.h"

#include "Game/Battle/AllstarBuffSetting.h"
#include "Game/Battle/AllstarHUD.h"
#include "Game/Battle/Mob.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Menu/TitleMenu.h"
#include "Game/Vfx/Manager.h"
#include "XG/MapObject.h"

namespace XG {
namespace Game {
namespace Quest {

void sub_140032a20(char* output, const char* format, ...);  // a sprintf
void sub_1401e0a00(void* part);                              // of the HUD, +0x1ba70
int IsTutorialSkipped();                                    // 0x140817550. GUESS
const char* GetVarText(EventVars* vars, int index);         // 0x1407e94a0
int GetCastTeam(QuestScript* script, int cast);             // 0x1407ef9b0. GUESS: the place of its fighter
void SayRemark(CommandQuest* quest, Battle::Mob* mob, int kind, int a, int b, int c);  // 0x1407efd30

namespace {

// More of the systems than QuestCommandViews.h has. GUESS: names.
struct ActionFlow {
    int IsReady(int flag, int wait);  // 0x1408066b0
};
struct ActionDemo {
    void SetActorMotion(int actor, int cast);  // 0x1407e8970
    void Setup(int kind, int id, int stage, int flags, float speed, const char* name);  // 0x1407e8980
    // The callers pass a seventh number; EventDemo.h has six, it does not use it.
    void SetTalk(int cast, int kind, int talk, int voice, int time, int wait, int unused);  // 0x1407e89a0
    void SetTalkId(int table);        // 0x1407e89b0
    void Start(int lock, int force);  // 0x1407e88c0

    void* m_vtable;
    int m_active08;
};
struct ActionBattleState {
    int IsDemoFinished();  // 0x140182530
    void PlayDemo(int kind, int id, int flags, int actor0, int actor1, int actor2, int actor3, int actor4,
                  int actor5, int actor6, float speed, const char* name);  // 0x140184510
};
struct ActionBattle : CommandBattle {
    void SetReplace(int a, int b, int c);  // 0x1401565a0
    void SetFlag20Off(int on);             // 0x140157ce0
    ActionBattleState* GetState() { return reinterpret_cast<ActionBattleState*>(m_state4a80); }
};
// The parts of Quest::Style::StyleAllstarBattle that action 146 uses.
struct ActionAllstar {
    void ResetHUD();                              // 0x14081bca0
    void IncrementCount24();                      // 0x14081bc40
    void SetCount20(int value);                   // 0x140069cf0, folded
    struct ActionBuffs* GetSetting();             // 0x1402510f0, folded
    struct ActionAllstarHUD* GetHud();            // 0x140361260, folded
};
struct ActionBuff {
    unsigned short m_part00;
    unsigned short m_pad02;
    float m_value04;
};
struct ActionBuffs : Battle::AllstarBuffSetting {
    short PickBuff(int group);                                    // 0x1400916c0. GUESS
    void GetRecord(int id, Battle::AllstarHUDRecord* record);     // 0x140091b40
    const ActionBuff* GetBuff(int index);                         // 0x140091970
};
struct ActionAllstarHUD : Battle::AllstarHUD {
    int TestState(int mask);  // 0x14008f630
};
struct ActionObjects {
    int IsUsed(int object);  // 0x140800c30
};
struct ActionObjectList {
    void Place(int object, const char* place);  // 0x140801bb0
};
struct ActionShenron {
    void SetPoints(const std::string& first, const std::string& second, int enable);  // 0x1408214b0
};
struct ActionQuest : CommandQuest {
    int IsStageReady(int stage, int player);  // 0x14080f6b0

        ActionDemo* GetDemo() { return reinterpret_cast<ActionDemo*>(m_eventDemo910); }
    ActionObjects* GetObjects() { return reinterpret_cast<ActionObjects*>(m_objects918); }
    ActionObjectList* GetObjectList() { return reinterpret_cast<ActionObjectList*>(m_objectList920); }

    void SetDemoActor(int actor, int cast) {
        if (GetDemo() != nullptr) {
            GetDemo()->SetActorMotion(actor, cast);
        }
    }
    void SetDemoTalk(int cast, int talk, int voice) {
        if (GetDemo() != nullptr) {
            GetDemo()->SetTalk(cast, 0, talk, voice, 1000, 1, 0);
        }
    }
    void SetDemoTalkTable(int table) {
        if (GetDemo() != nullptr) {
            GetDemo()->SetTalkId(table);
        }
    }
    void SetupDemo(int id, int stage, int flags, const char* name) {
        if (GetDemo() != nullptr) {
            GetDemo()->Setup(0, id, stage, flags, 0.0f, name);
        }
    }
    void StartDemo() {
        if (GetDemo() != nullptr) {
            GetDemo()->Start(1, 0);
        }
    }
    int IsDemoActive() { return GetDemo() != nullptr && GetDemo()->m_active08 != 0; }

    int IsStyleType(int type) { return m_stylea00->GetType() == type; }
    int IsType(int type) {
        int is_type;
        if (m_stylea00 != nullptr) {
            is_type = IsStyleType(type);
        } else {
            is_type = 0;
        }
        return is_type;
    }
    int IsAllstarStyle() { return IsType(7); }
    ActionBuffs* GetAllstarSetting() { return IsAllstarStyle() ? m_allstara20->GetSetting() : nullptr; }
    ActionAllstarHUD* GetAllstarHud() { return IsAllstarStyle() ? m_allstara20->GetHud() : nullptr; }

    ActionAllstar* m_allstara20;
};
struct ActionScript : QuestScript {
    Menu::TitleTutorial*& GetTutorial() { return reinterpret_cast<Menu::TitleTutorial*&>(m_unknown30[0]); }
};
struct ActionTutorial {
    int IsSuspended();                         // 0x14066d5a0
    void Tick(float elapsed);                  // 0x1406141b0
    void SubmitDrawJob(int kind, int order);   // 0x1402c7560
};
struct ActionHud {
    int GetPart();                // 0x1401b51b0. GUESS
    void SetPart(int value);      // 0x1401b4240
    void SetFlags(int flag, int on);  // 0x1401b8430
};
struct ActionMob : CommandMob {
    int IsNotDefeated();    // 0x1400cf7a0
    int GetValue2304();     // 0x1400d0310
    void Func0D6F70();      // 0x1400d6f70
};
struct ActionStage {
    XG::MapObject* FindObject(const char* name);  // 0x140269980
    void FindEffects(XG::MapObject* object, std::vector<Vfx::IVfxOwner*>* effects);  // 0x140269880
};

inline ActionQuest* GetQuest() { return static_cast<ActionQuest*>(g_1415681b8); }
inline ActionBattle* GetBattle() { return static_cast<ActionBattle*>(g_1415681c0); }
// The number that action 58 sets to the new stage; EventCast.h has another name.
inline int GetStage(EventCast* cast) { return cast->GetCharaCode(); }

inline int IsOnStage(EventCast* cast, int stage) { return GetStage(cast) == stage; }
inline void LockSkill(EventCast* cast, unsigned int skill, int is_allowed) {
    if (is_allowed) {
        cast->m_value388 &= ~skill;
    } else {
        cast->m_value388 |= skill;
    }
}
inline unsigned int NextRandom(EventContext* context, int index) {
    return context->m_work != nullptr ? GetRandom(context->m_work, index) : 0;
}

// Whether all players are on the stage of this cast.
inline int ArePlayersReady(int cast_id) {
    EventCast* cast = QmlIdToEventCast(cast_id);
    if (cast != nullptr) {
        int stage = GetStage(cast);
        if (GetQuest() == nullptr || !GetQuest()->IsStageReady(stage, -1)) {
            return 0;
        }
    }
    return 1;
}
}  // namespace

extern ActionStage* g_1415827e8;

void ResetCastMotion(EventCast* cast);

// Action 62 (cast; slot 0-6; 0 off, else on): one skill of a cast.
int sub_1407f0230(QuestScript* script, EventContext* context) {
    const QuestArg* args = GetArgs(script, context);
    EventCast* cast = QmlIdToEventCast(args[0].i);
    if (cast != nullptr) {
        const char* slot = "";
        switch (args[1].i) {
        case 0:
            slot = "sp1";
            LockSkill(cast, 1, args[2].i);
            break;
        case 1:
            slot = "sp2";
            LockSkill(cast, 2, args[2].i);
            break;
        case 2:
            slot = "sp3";
            LockSkill(cast, 4, args[2].i);
            break;
        case 3:
            slot = "sp4";
            LockSkill(cast, 8, args[2].i);
            break;
        case 4:
            slot = "ssp1";
            LockSkill(cast, 0x10, args[2].i);
            break;
        case 5:
            slot = "ssp2";
            LockSkill(cast, 0x20, args[2].i);
            break;
        case 6:
            slot = "esc";
            LockSkill(cast, 0x40, args[2].i);
            break;
        }
        ScriptLog(script, 0, "%s:%s", cast->m_spec40.GetCode(), slot, args[2].i ? "TRUE" : "FALSE");
    }
    return 1;
}

// Action 146 (number; short[4] kinds of effects; int percent; short[4] more
// kinds): lets the player of an All-Star battle choose between two sets of
// effects, the second one only with this chance. Ends when the choice is made.
int sub_1407f0410(QuestScript* script, EventContext* context) {
    struct Args {
        int m_value00;
        short m_first04[4];
        int m_percent0c;
        short m_second10[4];
    };
    enum { kStart = 0, kWait = 7 };
    const Args* args = reinterpret_cast<const Args*>(GetArgs(script, context));
    ActionQuest* quest = GetQuest();
    if (quest == nullptr || !quest->IsAllstarStyle()) {
        return 1;
    }
    ActionBuffs* setting = quest->GetAllstarSetting();
    if (setting == nullptr) {
        return 1;
    }
    ActionAllstarHUD* hud = quest->GetAllstarHud();
    if (hud == nullptr) {
        return 1;
    }
    Battle::AllstarHUDData data;
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 12; j++) {
            data.m_profiles08[0][i][j] = 0.0f;
            data.m_profiles08[1][i][j] = 0.0f;
        }
        data.m_ids1e8[0][i] = -1;
        data.m_ids1e8[1][i] = -1;
    }
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    switch (work->GetState()) {
    case kStart: {
        if (quest->IsAllstarStyle()) {
            quest->m_allstara20->IncrementCount24();
        }
        data.m_value00 = args->m_value00;
        int value = args->m_value00;
        if (quest->IsAllstarStyle()) {
            quest->m_allstara20->SetCount20(value);
        }
        data.m_ids1e8[0][0] = setting->PickBuff(args->m_first04[0]);
        data.m_ids1e8[0][1] = setting->PickBuff(args->m_first04[1]);
        data.m_ids1e8[0][2] = setting->PickBuff(args->m_first04[2]);
        data.m_ids1e8[0][3] = setting->PickBuff(args->m_first04[3]);
        for (int i = 0; i < 5; i++) {
            if (data.m_ids1e8[0][i] != -1) {
                setting->GetRecord(data.m_ids1e8[0][i], &data.m_records1fc[0][i]);
                std::vector<unsigned short> buffs;
                setting->Func091A40(data.m_ids1e8[0][i], &buffs);
                for (int j = 0; j < buffs.size(); j++) {
                    const ActionBuff* buff = setting->GetBuff(buffs.at(j));
                    data.m_profiles08[0][i][buff->m_part00] = buff->m_value04;
                }
            }
        }
        int percent = args->m_percent0c;
        if (static_cast<int>(NextRandom(context, 0) % 100) < percent) {
            data.m_value04 = 1;
            data.m_ids1e8[1][0] = setting->PickBuff(args->m_second10[0]);
            data.m_ids1e8[1][1] = setting->PickBuff(args->m_second10[1]);
            data.m_ids1e8[1][2] = setting->PickBuff(args->m_second10[2]);
            data.m_ids1e8[1][3] = setting->PickBuff(args->m_second10[3]);
            for (int i = 0; i < 5; i++) {
                if (data.m_ids1e8[1][i] != -1) {
                    setting->GetRecord(data.m_ids1e8[1][i], &data.m_records1fc[1][i]);
                    std::vector<unsigned short> buffs;
                    setting->Func091A40(data.m_ids1e8[1][i], &buffs);
                    for (int j = 0; j < buffs.size(); j++) {
                        const ActionBuff* buff = setting->GetBuff(buffs.at(j));
                        data.m_profiles08[1][i][buff->m_part00] = buff->m_value04;
                    }
                }
            }
        }
        hud->ApplyData(&data);
        if (GetBattle() != nullptr) {
            GetBattle()->SetReplace(1, 0, 0);
            quest->SetFlag(0x200000000, 1);
        }
        work->SetState(kWait);
        break;
    }
    case kWait:
        if (!hud->IsSuspended()) {
            break;
        }
        if (GetBattle() != nullptr) {
            GetBattle()->SetReplace(0, 0, 0);
            quest->SetFlag(0x200000000, 0);
            quest->SetFlag(0x20000, 1);
        }
        if (!hud->TestState(0x100)) {
            break;
        }
        if (quest->IsAllstarStyle()) {
            quest->m_allstara20->ResetHUD();
        }
        quest->SetFlag(0x20000, 0);
        return 1;
    }
    return 0;
}

// Action 65 (place or below 0; object or below 0; first place; end of the
// places): puts a Dragon Ball on a place of the map. Below 0: a random place
// from the first one to the one before the end, or a random ball that is
// not in use.
int sub_1407f0d10(QuestScript* script, EventContext* context) {
    const QuestArg* args = GetArgs(script, context);
    ActionObjectList* list = GetQuest()->GetObjectList();
    if (list != nullptr) {
        ActionObjects* objects = GetQuest()->GetObjects();
        if (objects != nullptr) {
            int place = args[0].i;
            if (place < 0) {
                int first = args[2].i;
                int end = args[3].i;
                place = NextRandom(context, 0) % (end - first) + args[2].i;
            }
            char name[0x100];
            sub_140032a20(name, "QUEST_DB_POS_%02d", place);
            int object = args[1].i;
            if (object < 0) {
                std::vector<int> unused;
                for (int i = 0; static_cast<unsigned int>(i) < 7; i++) {
                    if (!objects->IsUsed(i)) {
                        unused.push_back(i);
                    }
                }
                size_t count = unused.size();
                if (count != 0) {
                    int index = NextRandom(context, 1) % count;
                    object = unused.at(index);
                }
            }
            list->Place(object, name);
        }
    }
    return 1;
}

// Actions 14 and 18 (cast; 1 on, else off): lets a cast that waits take part
// in the fight, or takes it out ("EnemyDraw").
int sub_1407f1810(QuestScript* script, EventContext* context) {
    const QuestArg* args = GetArgs(script, context);
    CommandQuest* quest = g_1415681b8;
    if (!reinterpret_cast<ActionFlow*>(quest->m_flow930)->IsReady(0x20, 0)) {
        xv2p_DprintfPatched2("eventExec_EnemyDraw wait....");
        return 0;
    }
    int on = args[1].i;
    EventCast* cast = QmlIdToEventCast(args[0].i);
    if (cast != nullptr) {
        if (on == 1) {
            cast->JoinAlly();
            ActionMob* mob = reinterpret_cast<ActionMob*>(cast->vf37());
            if (mob != nullptr && mob->IsNotDefeated() == 1) {
                mob->ChangeState(1);
                mob->PlayAction(0);
            }
        } else {
            cast->vf22();
        }
    }
    ScriptLog(script, 0, "%s:%s", GetCastCode(args[0].i), args[1].i ? "TRUE" : "FALSE");
    return 1;
}

// Actions 13 and 17 (char[20] place; cast; 1 fights at once, else waits;
// fade): a cast comes to a place of the map ("SetReplaceCharaLoad"). If it is
// on the present stage the picture is hidden while it loads.
int sub_1407f1920(QuestScript* script, EventContext* context) {
    struct Args {
        char m_place00[0x14];
        int m_cast14;
        int m_on18;
        int m_fade1c;
    };
    enum { kStart = 0, kWait = 4 };
    const Args* args = reinterpret_cast<const Args*>(GetArgs(script, context));
    EventCommandWork* work = context->m_work;
    CommandBattle* battle = g_1415681c0;
    CommandQuest* quest = g_1415681b8;
    if (work == nullptr) {
        return 1;
    }
    if (quest->HasState(0x13)) {
        xv2p_DprintfPatched2("SetReplaceCharaLoad wait....");
        return 0;
    }
    if (quest->m_areaChange908 != nullptr && quest->m_areaChange908->IsInEnd()) {
        return 0;
    }
    int on = args->m_on18;
    EventCast* cast = QmlIdToEventCast(args->m_cast14);
    if (cast == nullptr) {
        return 0;
    }
    switch (work->GetState()) {
    case kStart: {
        int fade = args->m_fade1c;
        int has_fade;
        if (quest->GetKind() == 0 || quest->GetKind() == 8 || quest->GetKind() == 10) {
            has_fade = 1;
            int load;
            switch (fade) {
            case 1:
                load = 2;
                break;
            case 2:
                load = 0;
                break;
            default:
                load = 1;
                break;
            }
            if (g_1415681b8->m_areaChange908 == nullptr || g_1415681b8->m_areaChange908->NeedLoad(load)) {
                AreaChange* change = g_1415681b8->m_areaChange908;
                if (change != nullptr) {
                    change->CloseLoad();
                    if (!change->IsLoadSuspended()) {
                        break;
                    }
                }
            }
        } else {
            has_fade = 0;
        }
        cast->Appear();
        if (on == 1) {
            cast->JoinAlly();
        } else {
            cast->vf22();
        }
        int stage = battle->m_stage6f20;
        if (stage != GetStage(cast)) {
            return 1;
        }
        if (has_fade) {
            char name[16] = {};
            FadeOutForChange(script, fade, name, 0, 0);
            cast->m_spec40.GetCode();
        }
        work->SetState(kWait);
        break;
    }
    case kWait:
        if (cast->m_flags2f8.b4) {
            break;
        }
        cast->SetName(args->m_place00, 1);
        if (g_1415681b8->m_areaChange908 != nullptr) {
            g_1415681b8->m_areaChange908->SetLoadWait(10, -1);
        }
        if (on == 1) {
            cast->JoinAlly();
        } else {
            cast->vf22();
        }
        ScriptLog(script, 0, "%s:%s", cast->m_spec40.GetCode(), args->m_place00);
        return 1;
    }
    return 0;
}

// Actions 12 and 16 (cast; 1 also resets the motion of those linked to it):
// takes a cast off the stage for good.
int sub_1407f1b80(QuestScript* script, EventContext* context) {
    const QuestArg* args = GetArgs(script, context);
    int reset = args[1].i;
    EventCast* cast = QmlIdToEventCast(args[0].i);
    if (cast != nullptr) {
        if (reset == 1) {
            cast->ForEach(ResetCastMotion);
        }
        cast->vf18();
        // Takes back that the cast is to come, and tells the other players.
        cast->m_flags2f8.b2 = 0;
        if (cast->IsSpawned() && !(cast->m_flagWord2fc & 0x80000)) {
            cast->PlayEffect(0, 0, 0);
        }
        cast->vf36(1);
    }
    return 1;
}

// Action 46 (cast; flags of the cutscene; line; cutscene; 1 for good, else to
// another stage; stage or -1 for its own): a cast leaves with a cutscene
// ("ExitDemo"), which is left out if the cast is on another stage.
int sub_1407f1c20(QuestScript* script, EventContext* context) {
    enum { kStart = 0, kWait = 7 };
    const QuestArg* args = GetArgs(script, context);
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    ActionQuest* quest = GetQuest();
    CommandBattle* battle = g_1415681c0;
    if (!reinterpret_cast<ActionFlow*>(quest->m_flow930)->IsReady(0x20, 0)) {
        xv2p_DprintfPatched2("eventExec_ExitDemo wait....");
        return 0;
    }
    int id = args[0].i;
    if (!ArePlayersReady(id)) {
        xv2p_DprintfPatched2("eventExec_ExitDemo wait player....");
        return 0;
    }
    switch (work->GetState()) {
    case kStart: {
        EventCast* cast = QmlIdToEventCast(id);
        if (cast == nullptr) {
            return 1;
        }
        if (IsOnStage(cast, battle->m_stage6f20)) {
            int flags = args[1].i;
            int talk = args[2].i;
            int demo = args[3].i;
            quest->SetDemoActor(0, cast->GetPlayerIndex());
            quest->SetDemoTalkTable(0xc);
            quest->SetDemoTalk(cast->GetPlayerIndex(), talk, demo);
            quest->SetupDemo(demo, GetStage(cast), flags, nullptr);
            quest->StartDemo();
            Battle::Mob* mob = cast->vf37();
            if (mob != nullptr && mob->vf65()) {
                mob->vf64(0);
            }
        }
        work->SetState(kWait);
        break;
    }
    case kWait: {
        EventCast* cast = QmlIdToEventCast(id);
        if (cast == nullptr) {
            return 1;
        }
        Battle::Mob* mob = cast->vf37();
        if (mob != nullptr && mob->vf65()) {
            mob->vf64(0);
        }
        if (quest->IsDemoActive()) {
            break;
        }
        cast->vf18();
        if (args[4].i != 1) {
            int stage = args[5].i;
            if (stage == -1) {
                stage = GetStage(cast);
            }
            cast->SetMasterPair(stage, GetStage(cast));
        } else {
            // Takes back that the cast is to come, and tells the other players.
            cast->m_flags2f8.b2 = 0;
            if (cast->IsSpawned() && !(cast->m_flagWord2fc & 0x80000)) {
                cast->PlayEffect(0, 0, 0);
            }
            cast->vf36(1);
        }
        return 1;
    }
    }
    return 0;
}

// Action 136 (short[7] casts; short end; cutscene; line; flags): an event
// made with the editor, with up to seven casts ("PlayEToolEvent").
int sub_1407f2620(QuestScript* script, EventContext* context) {
    struct Args {
        short m_casts00[7];
        short m_end0e;  // casts from this number less one on are left out
        int m_demo10;
        int m_talk14;
        int m_flags18;
    };
    enum { kStart = 0, kWait = 7 };
    const Args* args = reinterpret_cast<const Args*>(GetArgs(script, context));
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    ActionQuest* quest = GetQuest();
    CommandBattle* battle = g_1415681c0;
    if (!reinterpret_cast<ActionFlow*>(quest->m_flow930)->IsReady(0x20, 0)) {
        xv2p_DprintfPatched2("eventExec_PlayEToolEvent wait....");
        return 0;
    }
    if (!ArePlayersReady(args->m_casts00[0])) {
        xv2p_DprintfPatched2("eventExec_PlayEToolEvent wait player....");
        return 0;
    }
    switch (work->GetState()) {
    case kStart: {
        int demo = args->m_demo10;
        int talk = args->m_talk14;
        int flags = args->m_flags18;
        int is_set = 0;
        for (short i = 0; i < 7; i++) {
            int id = args->m_casts00[i];
            if (id < args->m_end0e - 1) {
                EventCast* cast = quest->GetCast(id);
                if (cast != nullptr && IsOnStage(cast, battle->m_stage6f20)) {
                    quest->SetDemoActor(i, cast->GetPlayerIndex());
                    quest->SetDemoTalk(cast->GetPlayerIndex(), talk, demo);
                    if (!is_set) {
                        quest->SetupDemo(demo, GetStage(cast), flags, nullptr);
                    }
                    is_set = 1;
                }
            }
        }
        if (!is_set) {
            return 1;
        }
        quest->SetDemoTalkTable(0xc);
        quest->StartDemo();
        work->SetState(kWait);
        break;
    }
    case kWait:
        if (!quest->IsDemoActive()) {
            return 1;
        }
        break;
    }
    return 0;
}

// Action 105 (char[24] name; bit 0 show, else hide; bit 1 ends its effects
// when it is hidden): an object of the map.
int sub_1407f2ae0(QuestScript* script, EventContext* context) {
    struct Args {
        char m_name00[0x18];
        int m_flags18;
    };
    const Args* args = reinterpret_cast<const Args*>(GetArgs(script, context));
    if (args == nullptr) {
        return 1;
    }
    int flags = args->m_flags18;
    int is_shown = flags & 1;
    ActionStage* stage = g_1415827e8;
    if (stage == nullptr) {
        return 1;
    }
    XG::MapObject* object = stage->FindObject(args->m_name00);
    if (object == nullptr) {
        return 1;
    }
    if (is_shown) {
        object->Wake(1, 1);
        object->ClearFlag10000(1);
    } else {
        object->sub_140337650(0, 0, 1);
        object->SetFlag10000(0);
        if (flags & 2) {
            std::vector<Vfx::IVfxOwner*> effects;
            stage->FindEffects(object, &effects);
            Vfx::Manager* manager = Vfx::Manager::GetInstancePtr();
            for (Vfx::IVfxOwner* effect : effects) {
                manager->Func963930(effect, 0xffffffff, 1);
            }
        }
    }
    return 1;
}

// Action 59 (number; seven casts): plays a cutscene of the kind 1 with these
// casts and waits for its end. Not while music of action 116 plays.
int sub_1407f3a60(QuestScript* script, EventContext* context) {
    enum { kStart = 0, kPlay = 1, kWait = 7 };
    Common::GameRenderPass* render = Common::GameRenderPass::GetInstancePtr();
    if (render != nullptr) {
        Common::GameRenderPassStateMgr* states = render->GetGRPStateMgr();
        if (states != nullptr) {
            Common::GameRenderPassState state;
            states->GetCurrentState(state);
            state.unk28 |= 2;
            states->UpdateState(state);
        }
    }
    if (g_1415681b8->HasState(0x1c)) {
        xv2p_DprintfPatched2("CustomBgm Enable. EventCancel!");
        return 1;
    }
    const QuestArg* args = GetArgs(script, context);
    EventVars* vars = context->m_vars;
    if (vars == nullptr) {
        return 1;
    }
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    ActionBattle* battle = GetBattle();
    switch (work->GetState()) {
    case kStart: {
        Battle::HudCockpit* hud = battle->m_hud4a58;
        if (hud != nullptr) {
            for (int i = 0; i < 14; i++) {
                ActionMob* mob = static_cast<ActionMob*>(battle->GetPlayer(i));
                if (mob != nullptr && mob->GetValue2304()) {
                    mob->Func0D6F70();
                }
            }
            sub_1401e0a00(reinterpret_cast<char*>(hud) + 0x1ba70);
        }
        work->SetState(kPlay);
        break;
    }
    case kPlay: {
        if (IsDialogOnline()) {
            int casts[7] = {args[1].i};
            casts[1] = args[2].i;
            casts[2] = args[3].i;
            casts[3] = args[4].i;
            casts[4] = args[5].i;
            casts[5] = args[6].i;
            casts[6] = args[7].i;
            for (int i = 0; i < 7; i++) {
                EventCast* cast = QmlIdToEventCast(casts[i]);
                if (cast != nullptr) {
                    cast->JoinAlly();
                }
            }
        }
        ActionBattleState* state = battle->GetState();
        if (state != nullptr) {
            state->PlayDemo(1, args[0].i, -1, GetCastTeam(script, args[1].i), GetCastTeam(script, args[2].i),
                            GetCastTeam(script, args[3].i), GetCastTeam(script, args[4].i),
                            GetCastTeam(script, args[5].i), GetCastTeam(script, args[6].i),
                            GetCastTeam(script, args[7].i), 0.0f, nullptr);
            if (sub_140818df0(0x12)) {
                GetBattle()->SetFlag20Off(0);
            }
        }
        ActionHud* hud = reinterpret_cast<ActionHud*>(battle->m_hud4a58);
        if (hud != nullptr) {
            vars->m_unk160 = hud->GetPart();
            hud->SetPart(2);
            hud->SetFlags(0x20, 0);
        }
        work->SetState(kWait);
        break;
    }
    case kWait: {
        ActionBattleState* state = battle->GetState();
        if (state != nullptr && state->IsDemoFinished()) {
            if (sub_140818df0(0x12)) {
                GetBattle()->SetFlag20Off(1);
            }
            return 1;
        }
        break;
    }
    }
    return 0;
}

// Action 133 (char[21] name; char[7] name; 1 on, else off): the points of the
// eroded dragon (StyleShenronBattle).
int sub_1407f3e20(QuestScript* script, EventContext* context) {
    struct Args {
        char m_first00[0x15];
        char m_second15[7];
        int m_on1c;
    };
    const Args* args = reinterpret_cast<const Args*>(GetArgs(script, context));
    if (args != nullptr) {
        ActionQuest* quest = GetQuest();
        if (quest != nullptr && quest->IsType(6)) {
            std::string second(args->m_second15);
            std::string first(args->m_first00);
            int on = args->m_on1c == 1;
            if (quest->m_shenrona18 != nullptr) {
                reinterpret_cast<ActionShenron*>(quest->m_shenrona18)->SetPoints(first, second, on);
            }
        }
    }
    return 1;
}

// Action 71 (page): opens the window of the tutorial and stops the battle
// until the player closes it.
int sub_1407f4590(QuestScript* script, EventContext* context) {
    enum { kStart = 0, kRun = 7, kEnd = 10 };
    const QuestArg* args = GetArgs(script, context);
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    Menu::TitleTutorial*& tutorial = static_cast<ActionScript*>(script)->GetTutorial();
    ActionBattle* battle = GetBattle();
    CommandQuest* quest = g_1415681b8;
    switch (work->GetState()) {
    case kStart: {
        int page = args[0].i;
        if (IsTutorialSkipped()) {
            xv2p_DprintfPatched2("Warning! Tutorial Skip!");
            return 1;
        }
        if (tutorial == nullptr) {
            Menu::TitleTutorialParam param(0);
            param.id = page;
            param.unk04 = 1;
            tutorial = new (nullptr, -1, nullptr) Menu::TitleTutorial(param);
            reinterpret_cast<ActionTutorial*>(tutorial)->SubmitDrawJob(0x17, 0x75);
        }
        battle->SetReplace(1, 0, 0);
        quest->SetFlag(0x10000, 1);
        work->SetState(kRun);
        break;
    }
    case kRun:
        if (tutorial->IsSuspended()) {
            work->SetState(kEnd);
        }
        tutorial->Update(Common::GetFrameDelta(), 0);
        reinterpret_cast<ActionTutorial*>(tutorial)->Tick(Common::GetFrameDelta());
        break;
    case kEnd:
        if (tutorial != nullptr) {
            delete tutorial;
            tutorial = nullptr;
        }
        battle->SetReplace(0, 0, 0);
        quest->SetFlag(0x10000, 0);
        return 1;
    }
    return 0;
}

// Action 115 (line; priority; stage or -1; cast): a line of dialogue of a
// cast, only if on this stage.
int sub_1407f5550(QuestScript* script, int talk, int priority, int stage, int cast) {
    if (talk >= 0 && (g_1415681c0->m_stage6f20 == stage || stage == -1)) {
        RequestTalk(0xc, talk, priority, -1, -1, -1, 1, -1, -1, cast, 0);
    }
    return 1;
}

// Actions 49 and 112 (cast; line, -2 for a remark; cutscene; 112: text
// variable of 113): fills up a value of the cast and shows how it gets
// stronger ("PowerUpDemo").
int sub_1407f55d0(QuestScript* script, EventContext* context, int id, int talk, int demo, int text) {
    enum { kStart = 0, kWait = 7 };
    ActionQuest* quest = GetQuest();
    CommandBattle* battle = g_1415681c0;
    if (!reinterpret_cast<ActionFlow*>(quest->m_flow930)->IsReady(0x20, 0)) {
        xv2p_DprintfPatched2("eventExec_PowerUpDemo wait....");
        return 0;
    }
    if (!ArePlayersReady(id)) {
        xv2p_DprintfPatched2("eventExec_PowerUpDemo wait player....");
        return 0;
    }
    EventVars* vars = context->m_vars;
    if (vars == nullptr) {
        return 1;
    }
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    switch (work->GetState()) {
    case kStart: {
        EventCast* cast = QmlIdToEventCast(id);
        if (cast == nullptr) {
            break;
        }
        cast->m_value310 = cast->m_value31c;
        cast->vf42();
        if (IsOnStage(cast, battle->m_stage6f20)) {
            const char* name = GetVarText(vars, text);
            if (talk >= 0) {
                int player = cast->GetPlayerIndex();
                if (quest->GetDemo() != nullptr) {
                    quest->GetDemo()->SetTalk(player, 0, talk, demo, 1000, 1, 0);
                }
            } else if (talk == -2) {
                SayRemark(quest, cast->vf37(), 0x11, 1, -1, 0);
            }
            quest->SetDemoActor(0, cast->GetPlayerIndex());
            quest->SetDemoTalkTable(0xc);
            quest->SetupDemo(demo, GetStage(cast), -1, name);
            quest->StartDemo();
        }
        cast->JoinAlly();
        work->SetState(kWait);
        ScriptLog(script, 0, "%s", cast->m_spec40.GetCode());
        break;
    }
    case kWait: {
        EventCast* cast = QmlIdToEventCast(id);
        if (cast != nullptr) {
            Battle::Mob* mob = cast->vf37();
            if (mob != nullptr && mob->vf65()) {
                mob->vf64(0);
            }
        }
        if (quest->IsDemoActive()) {
            break;
        }
        if (cast != nullptr) {
            cast->JoinAlly();
        }
        return 1;
    }
    }
    return 0;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
