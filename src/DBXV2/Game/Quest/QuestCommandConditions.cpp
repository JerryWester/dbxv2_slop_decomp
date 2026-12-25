// The conditions of the quest scripts that have a function of their own, and
// the questions about the quest that condition 55 needs. The switch with the
// other conditions is in QuestCommands.cpp.
#include "Game/Quest/QuestCommandViews.h"

#include <string.h>
#include <unordered_set>

#include "Eva/EmDrawContext.h"
#include "Game/Battle/CameraInternal.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/MobStateShareBase.h"
#include "Game/Battle/MobStateUtil.h"

namespace XG {
namespace Game {
namespace Quest {

int IsGateOpen(int stage, int target);  // 0x140817950

// What the conditions see of a fighter (Battle::Mob).
struct ConditionMob {
    unsigned char m_unknown0000[0x430];
    Eva::EmVector m_position430;
    unsigned char m_unknown0440[0x15c0 - 0x440];
    int m_state15c0;  // a MOB_STATE
    unsigned char m_unknown15c4[0x1a70 - 0x15c4];
    Eva::EmVector m_position1a70;
};

inline ConditionMob* GetConditionMob(EventCast* cast) { return reinterpret_cast<ConditionMob*>(cast->vf37()); }

// The slot is named after the character, but it gives the stage of the cast.
inline int GetStage(EventCast* cast) { return cast->GetStage(); }

// The kinds of quests with a boss for many players: HLQ, RBQ, PRB, PRD, RBD and GBB.
inline int IsBossKind(int kind) {
    switch (kind) {
    case 4:
    case 5:
    case 12:
    case 13:
    case 14:
    case 16:
        return 1;
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 15:
    case 17:
    case 18:
        return 0;
    }
    return 0;
}

int IsBossQuest() { return IsBossKind(g_1415681b8->GetKind()); }

int IsBossDown() {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandCate* cate = quest->m_cate968;
        if (cate != nullptr) {
            return cate->m_isDown08;
        }
    }
    return 0;
}

int IsBossTransformed() {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandCate* cate = quest->m_cate968;
        if (cate != nullptr) {
            return cate->m_isTransformed08;
        }
    }
    return 0;
}

int IsStyleActive() {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandStyleFlags* style = reinterpret_cast<CommandStyleFlags*>(quest->m_stylea00);
        if (style != nullptr) {
            return style->m_isActive08;
        }
    }
    return 0;
}

int HasStyleGuards() {
    CommandQuest* quest = g_1415681b8;
    if (IsBossKind(quest->GetKind())) {
        CommandStyleFlags* style = reinterpret_cast<CommandStyleFlags*>(quest->m_stylea00);
        if (style != nullptr) {
            return !style->m_isRunning08 ? style->m_hasGuards08 : 0;
        }
    }
    return 0;
}

// Styles 4 and 5: whether the guard of this stage is still in the battle.
int IsGuardActive(int stage) {
    if (g_1415681b8 != nullptr && g_1415681b8->m_stylea10 != nullptr) {
        EventCast* guard = g_1415681b8->m_stylea10->FindGuard(stage);
        if (guard != nullptr && (guard->m_flagWord2f8 & 0x2000)) {
            return !guard->IsActionDone();
        }
    }
    return 0;
}

// The stage that the style of the battle is about, -1 without one: where the
// hypnotist (style 3) or the boss of the scattered battle (4 and 5) is.
int CommandQuest::GetStyleStage() {
    if (m_stylea00 != nullptr) {
        switch (m_stylea00->GetType()) {
        case 3:
            return m_stylea08->GetStage();
        case 4:
        case 5:
            return m_stylea10->GetStage();
        }
    }
    return -1;
}

inline int CountCasts(CommandQuest* quest) {
    if (quest->m_casts960 == nullptr) {
        return 0;
    }
    return quest->m_casts960->GetCount();
}

// Conditions 10 and 13 (char[4] character, count, costume or below 0 for any):
// the casts with this character were defeated at least so often.
int TestCharaDefeats(QuestScript* script, EventContext* context) {
    struct Args {
        char m_code00[4];
        int m_count04;
        int m_costume08;
    };
    const Args* args = reinterpret_cast<const Args*>(GetArgs(script, context));
    CommandQuest* quest = g_1415681b8;
    int total = 0;
    for (int i = 0; i < CountCasts(quest); i++) {
        EventCast* cast = quest->GetCast(i);
        if (cast == nullptr || !cast->m_flags2f8.b5) {
            continue;
        }
        const char* code = cast->m_spec40.GetCode();
        int costume = cast->m_spec40.GetCostume();
        if (strcmp(args->m_code00, code) != 0) {
            continue;
        }
        if (args->m_costume08 >= 0 && costume != args->m_costume08) {
            continue;
        }
        CommandStats* stats = g_14157f958;
        if (stats != nullptr) {
            total += stats->GetEntry(cast->GetPlayerIndex())->m_value00;
        }
        if (total >= args->m_count04) {
            ScriptLog(script, 0, "%s,%d,%d, bn %d", args->m_code00, args->m_count04, args->m_costume08, total);
            return 1;
        }
    }
    return 0;
}

inline void AddDefeats(EventCast* cast, int stage, int* total) {
    if (cast != nullptr && cast->m_flags2f8.b5 && (stage == -1 || stage == GetStage(cast))) {
        CommandStats* stats = g_14157f958;
        if (stats != nullptr) {
            *total += stats->GetEntry(cast->GetPlayerIndex())->m_value00;
        }
    }
}

// Condition 28 (count; 0 all, 1 own side, 2 the other side; stage or -1): the
// casts of a side, there now, were defeated at least so often.
int TestTeamDefeats(QuestScript* script, EventContext* context) {
    const QuestArg* args = GetArgs(script, context);
    CommandQuest* quest = g_1415681b8;
    int total = 0;
    int stage = args[2].i;
    if (args[1].i == 1 || args[1].i == 0) {
        for (unsigned int i = 0; i < quest->GetSideCount(); i++) {
            AddDefeats(quest->GetSideCast(i), stage, &total);
        }
        for (unsigned int i = 0; i < quest->GetCast3Count(); i++) {
            AddDefeats(quest->GetCast3(i), stage, &total);
        }
    }
    if (args[1].i == 2 || args[1].i == 0) {
        for (unsigned int i = 0; i < quest->GetMobCount(); i++) {
            AddDefeats(quest->GetMob(i), stage, &total);
        }
    }
    return total >= args[0].i;
}

inline Eva::EmVector Unit(const Eva::EmVector& v) {
    Eva::EmVector unit = v;
    const float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) {
        unit.v = _mm_mul_ps(unit.v, _mm_set1_ps(1.0f / length));
    }
    return unit;
}

// Condition 50 (cast): the cast is inside the picture of the player and lies in
// the direction of view, seen from the fighter of the player.
int TestCastOnScreen(QuestScript* script, EventContext* context) {
    CommandQuest* quest = g_1415681b8;
    EventCast* cast = quest->GetCast(GetArgs(script, context)[0].i);
    if (cast == nullptr) {
        return 0;
    }
    EventCast* host = quest->GetHost();
    if (host == nullptr) {
        return 0;
    }
    Battle::CameraManager* manager = Battle::CameraManager::GetInstancePtr();
    if (manager == nullptr) {
        return 0;
    }
    ConditionMob* mob = GetConditionMob(cast);
    if (mob == nullptr) {
        return 0;
    }
    ConditionMob* player = GetConditionMob(host);
    if (player == nullptr || manager->GetIndex(nullptr) != 1) {
        return 0;
    }
    Eva::EmCamera* camera = manager->GetCamera();
    Eva::EmGeDeviceContext* device = Eva::EmDraw::GetInstance()->GetGeDeviceContext(0);
    Eva::EmViewportRange viewport;
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = 0;
    viewport.height = 0;
    viewport.min_z = 0.0f;
    viewport.max_z = 0.0f;
    device->GetViewport(viewport);
    Eva::EmVector screen = mob->m_position1a70;
    screen = Battle::ProjectToScreen(screen, camera);
    if (screen.x < 0.0f || screen.y < 0.0f || screen.x > static_cast<float>(viewport.width) ||
        screen.y > static_cast<float>(viewport.height) || screen.z < 0.0f) {
        return 0;
    }
    const Eva::EmVector& position = camera->GetPosition();
    const Eva::EmVector& interest = camera->GetInterest();
    Eva::EmVector offset = Battle::Sub(player->m_position430, mob->m_position1a70);
    Eva::EmVector view = Battle::Sub(interest, position);
    view = Unit(view);
    Eva::EmVector away = Unit(offset);
    if (Battle::Dot(away, view) > 0.0f) {
        return 0;
    }
    return 1;
}

// Condition 55 (cast, question, 1 for the opposite): see the enum CastQuestion.
int TestCastStatus(QuestScript* script, EventContext* context) {
    const QuestArg* args = GetArgs(script, context);
    CommandQuest* quest = g_1415681b8;
    int question = args[1].i;
    int is_not = args[2].i;
    if (quest == nullptr) {
        return 1;
    }
    EventCast* cast = QmlIdToEventCast(args[0].i);
    if (cast == nullptr) {
        return 1;
    }
    switch (question) {
    case kCastEntersStyleStage: {
        int stage = quest->GetStyleStage();
        if (stage < 0 || quest->IsDemoRunning()) {
            return 0;
        }
        if (!is_not) {
            if (GetStage(cast) != stage || cast->m_previousStage360 == stage) {
                return 0;
            }
            return 1;
        }
        if (GetStage(cast) == stage || cast->m_previousStage360 != stage) {
            return 0;
        }
        return 1;
    }
    case kCastHypnoStarts:
        if (quest->m_stylea00 == nullptr || quest->m_stylea00->GetType() != 3) {
            return 0;
        }
        if (is_not) {
            return !cast->m_flags2fc.b12;
        }
        return cast->m_flags2fc.b12;
    case kCastHypnoEnds:
        if (quest->m_stylea00 == nullptr || quest->m_stylea00->GetType() != 3) {
            return 0;
        }
        if (!is_not) {
            return cast->m_flags2fc.b13;
        }
        return !cast->m_flags2fc.b13;
    case kCastHypnotized:
        if (quest->m_stylea00 == nullptr || quest->m_stylea00->GetType() != 3) {
            return 0;
        }
        if (!is_not) {
            return cast->m_flags2f8.b19;
        }
        return !cast->m_flags2f8.b19;
    case kCastBossDown: {
        if (!IsBossQuest() || quest->m_cate968 == nullptr) {
            return 0;
        }
        int is_down = IsBossDown();
        if (is_not) {
            return !is_down;
        }
        return is_down;
    }
    case kCastReceives: {
        if (!IsBossQuest()) {
            return 0;
        }
        ConditionMob* mob = GetConditionMob(cast);
        if (mob == nullptr) {
            return 0;
        }
        if (!is_not) {
            return mob->m_state15c0 == Battle::MOB_STATE_RECEIVE;
        }
        return mob->m_state15c0 != Battle::MOB_STATE_RECEIVE;
    }
    case kCastBossTransformed: {
        if (!IsBossQuest() || quest->m_cate968 == nullptr) {
            return 0;
        }
        int is_transformed = IsBossTransformed();
        if (is_not) {
            return !is_transformed;
        }
        return is_transformed;
    }
    case kCastGuardActive: {
        QuestStyleInterface* style = quest->m_stylea00;
        if (style == nullptr || (style->GetType() != 4 && style->GetType() != 5)) {
            return 0;
        }
        if (IsGuardActive(GetStage(cast))) {
            return !cast->vf67();
        }
        return is_not ? 1 : IsGuardActive(GetStage(cast));
    }
    case kCastWayOpen: {
        QuestStyleInterface* style = quest->m_stylea00;
        if (style == nullptr || !IsStyleActive() || (style->GetType() != 4 && style->GetType() != 5)) {
            return 0;
        }
        if (!IsGuardActive(GetStage(cast))) {
            if (is_not) {
                return 0;
            }
            int target = quest->GetStyleStage();
            return IsGateOpen(GetStage(cast), target);
        }
        if (is_not) {
            return 1;
        }
        return 0;
    }
    case kCastGuardsGone: {
        QuestStyleInterface* style = quest->m_stylea00;
        if (style == nullptr || !IsStyleActive() || (style->GetType() != 4 && style->GetType() != 5)) {
            return 0;
        }
        int is_up = HasStyleGuards();
        if (!is_not) {
            return !is_up;
        }
        return is_up;
    }
    case kCastCombiStarter: {
        Battle::Mob* mob = cast->vf37();
        if (mob == nullptr || !Battle::MobStateUtil::IsCombiStarter(mob)) {
            return 0;
        }
        return 1;
    }
    case kCastCombiPartner: {
        Battle::Mob* mob = cast->vf37();
        if (mob == nullptr || !Battle::MobStateUtil::IsCombiPartner(mob)) {
            return 0;
        }
        return 1;
    }
    case kCastCombiEnded: {
        Battle::Mob* mob = cast->vf37();
        if (mob == nullptr || !Battle::MobStateUtil::WasInCombiSkill(mob) || Battle::MobStateUtil::IsInCombiSkill(mob)) {
            return 0;
        }
        return 1;
    }
    }
    return 0;
}

// Condition 72 (15 casts as bytes, count as a byte): these casts, each counted
// once, were defeated at least so often together.
int TestCastsDefeats(QuestScript* script, EventContext* context) {
    struct Args {
        unsigned char m_casts00[15];
        unsigned char m_count0f;
    };
    const Args* args = reinterpret_cast<const Args*>(GetArgs(script, context));
    if (args == nullptr) {
        return 0;
    }
    CommandQuest* quest = g_1415681b8;
    if (quest == nullptr) {
        return 0;
    }
    CommandStats* stats = g_14157f958;
    if (stats == nullptr) {
        return 0;
    }
    int count = args->m_count0f;
    int total = 0;
    std::unordered_set<int> seen;
    seen.reserve(15);
    for (int i = 0; i < 15; i++) {
        int index = args->m_casts00[i];
        if (seen.find(index) != seen.end()) {
            continue;
        }
        seen.emplace(index);
        EventCast* cast = quest->GetCast(index);
        if (cast != nullptr && cast->m_flags2f8.b5) {
            total += stats->GetEntry(cast->GetPlayerIndex())->m_value00;
        }
    }
    return count <= total;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
