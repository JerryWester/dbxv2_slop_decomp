#include "XG/Heap.h"
#include "Game/Quest/QuestAutoTalk.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Quest/Cast/EventCast.h"
#include "Game/Quest/QuestInfomation.h"
#include "Game/Quest/QuestTalkFile.h"

namespace XG {
namespace Game {
namespace Quest {
using Cast::EventCast;

// Views of the quest, only what this file uses.
struct AutoTalkCasts {
    int GetCount();                   // 0x1407e2eb0
    EventCast* Get(int index);        // 0x1407e2e30
    EventCast* GetPlayer();           // 0x1407e3290
    int GetCount4();                  // 0x1407e3080
    EventCast* Get4(int index);       // 0x1407e3000
    int GetCount3();                  // 0x1407e3210
    EventCast* Get3(int index);       // 0x1407e3190
    int GetCount2();                  // 0x1407e33d0
    EventCast* Get2(int index);       // 0x1407e3350
};
struct AutoTalkFiles {
    const QuestTalkFile* GetTalkFile();  // 0x1407fd620
};
struct AutoTalkQuest {
    EventCast* GetCast(int index) {
        if (m_casts960 == nullptr) return nullptr;
        if (index < 0 || index >= m_casts960->GetCount()) return nullptr;
        return m_casts960->Get(index);
    }
    EventCast* GetPlayer() { return m_casts960 ? m_casts960->GetPlayer() : nullptr; }
    EventCast* GetCast2(int index) { return m_casts960 ? m_casts960->Get2(index) : nullptr; }
    EventCast* GetCast3(int index) { return m_casts960 ? m_casts960->Get3(index) : nullptr; }
    EventCast* GetCast4(int index) { return m_casts960 ? m_casts960->Get4(index) : nullptr; }
    int GetCastCount2() { return m_casts960 == nullptr ? 0 : m_casts960->GetCount2(); }
    int GetCastCount3() { return m_casts960 == nullptr ? 0 : m_casts960->GetCount3(); }
    int GetCastCount4() { return m_casts960 == nullptr ? 0 : m_casts960->GetCount4(); }

    unsigned char m_unknown000[0x900];
    AutoTalkFiles* m_files900;
    unsigned char m_unknown908[0x960 - 0x908];
    AutoTalkCasts* m_casts960;
};

extern AutoTalkQuest* g_1415681b8;

int sub_1408190e0();
// Asks QuestTalkManager for a line.
void sub_140819930(int table, int line, int priority, int speaker, int state, int reserve, int wait, int costume,
                   int face, int cast, int value);

// Questions about the quest; those with a name are in QuestCommandConditions.cpp and
// QuestTalkConditions.cpp.
int IsBossShotOut();
int IsBossShotOutChanged(int changed);
int IsBossHitByShot();
int IsBossShotUnbroken();
int IsBossShotUnbrokenChanged(int changed);
int IsBossHitByShotChanged(int changed);
int HasStyleGuards();
int HasStyleGuardsChanged(int changed);
int GetRisanStage();
int IsGuardActive(int stage);
int IsGuardActiveChanged(int stage, int changed);

// Conditions that do not depend on a member: they are tested once, on the player.
extern const int g_isGlobalAutoTalk[QuestAutoTalk::kConditionNum] = {0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 1, 1, 1, 1, 0};

QuestAutoTalk::QuestAutoTalk()
    : m_conditions08(30),
      m_pending20(30),
      m_last58(-1),
      m_monitor(0) {
    m_tests38[kTestBecameTrue] = &QuestAutoTalk::TestBecameTrue;
    m_tests38[kTestBecameFalse] = &QuestAutoTalk::TestBecameFalse;
    m_tests38[kTestMore] = &QuestAutoTalk::TestMore;
    m_tests38[kTestLess] = &QuestAutoTalk::TestLess;
}

QuestAutoTalk::~QuestAutoTalk() {
    m_pending20.clear();
    CloseInfomation();
    std::vector<Condition>().swap(m_conditions08);
    std::vector<Pending>().swap(m_pending20);
}

void QuestAutoTalk::Load() {
    if (g_1415681b8 == nullptr || g_1415681b8->m_files900 == nullptr) return;
    const QuestTalkFile* file = g_1415681b8->m_files900->GetTalkFile();
    if (file == nullptr) return;
    m_pending20.clear();
    CloseInfomation();
    const unsigned int num = file->GetAutoTalkCount();
    for (unsigned int i = 0; i < num; ++i) {
        const QuestTalkFile::AutoTalk* talk = file->GetAutoTalk(i);
        if (talk == nullptr) continue;
        Condition condition;
        condition.index = i;
        condition.done = 0;
        condition.count = 0;
        condition.action = talk->m_action0c;
        condition.times = talk->m_times10;
        condition.test = talk->m_test18;
        condition.kind = talk->m_condition14;
        condition.number = talk->m_number1c;
        condition.stage = talk->m_stage20;
        condition.group = talk->m_group24;
        condition.cast = talk->m_cast28;
        condition.delay = talk->m_delay2c;
        condition.flags = talk->m_flags30;
        if (static_cast<unsigned int>(condition.kind) <= kConditionNum - 1 && g_isGlobalAutoTalk[condition.kind]) {
            condition.group = kGroupPlayer;
        }
        m_conditions08.push_back(condition);
    }
}

int QuestAutoTalk::IsFlagChanged2fc(EventCast* cast, unsigned int mask, int set) {
    if (set) {
        if (!(cast->m_snapFlags46c & mask) && (cast->m_flagWord2fc & mask) == mask) return 1;
    } else {
        if ((cast->m_snapFlags46c & mask) && (cast->m_flagWord2fc & mask) != mask) return 1;
    }
    return 0;
}

int QuestAutoTalk::IsFlagChanged2f8(EventCast* cast, unsigned int mask, int set) {
    if (set) {
        if (!(cast->m_snapFlags468 & mask) && (cast->m_flagWord2f8 & mask) == mask) return 1;
    } else {
        if ((cast->m_snapFlags468 & mask) && (cast->m_flagWord2f8 & mask) != mask) return 1;
    }
    return 0;
}

void QuestAutoTalk::Queue(const Condition& condition, EventCast* cast) {
    if (condition.flags & 1) {
        if (m_last58 == condition.index) return;
        const unsigned int num = static_cast<unsigned int>(m_pending20.size());
        for (unsigned int i = 0; i < num; ++i) {
            if (m_pending20[i].index == condition.index) return;
        }
    }
    Pending pending;
    pending.time = 0.0f;
    pending.index = condition.index;
    pending.player = cast ? cast->GetPlayerIndex() : -1;
    pending.action = condition.action;
    pending.delay = condition.delay * (1.0f / 60.0f);
    m_pending20.push_back(pending);
}

void QuestAutoTalk::Update() {
    int is_ready = 0;
    if (IsInfomationReady() && sub_1408190e0()) {
        m_last58 = -1;
        is_ready = 1;
    }
    const unsigned int num = static_cast<unsigned int>(m_conditions08.size());
    for (unsigned int i = 0; i < num; ++i) {
        Condition& condition = m_conditions08[i];
        const int count = condition.count + 1;
        int act = 1;
        if (condition.times > 0 && condition.times != count) act = 0;
        if (static_cast<unsigned int>(condition.test) <= kTestNum - 1) {
            TestFunc test = m_tests38[condition.test];
            if (test && (this->*test)(condition, act)) {
                ++condition.count;
                if (act) ++condition.done;
            }
        }
    }
    if (!is_ready) return;

    MonitorLock lock(m_monitor);
    const float delta = Common::GetFrameDelta();
    for (std::vector<Pending>::iterator it = m_pending20.begin(), end = m_pending20.end(); it != end; ++it) {
        it->time += delta;
        if (it->time > it->delay) {
            if (g_1415681b8 != nullptr && g_1415681b8->m_files900 != nullptr) {
                if (const QuestTalkFile* file = g_1415681b8->m_files900->GetTalkFile()) {
                    if (const QuestTalkFile::Entry* entry = file->GetAutoTalkEntry(it->index)) {
                        switch (it->action) {
                        case kActionInfomationAlone:
                            AddInfomation(it->index, it->player, 1);
                            break;
                        case kActionInfomation:
                            AddInfomation(it->index, it->player, 0);
                            break;
                        case kActionTalk: {
                            const int line = file->GetAutoTalkNumber(it->index);
                            sub_140819930(0xc, line, 1000, -1, entry->m_state08, -1, 1, -1, -1, -1, 0);
                            break;
                        }
                        }
                        m_last58 = it->index;
                    }
                }
            }
            m_pending20.erase(it);
            break;
        }
    }
}

int QuestAutoTalk::TestBecameTrue(const Condition& condition, int act) { return TestChange(condition, act, 1); }
int QuestAutoTalk::TestLess(const Condition& condition, int act) { return TestCount(condition, act, 0); }

EventCast* QuestAutoTalk::GetMember(int group, const Condition& condition, int index) {
    if (group < 0 || group >= kGroupNum) return nullptr;
    AutoTalkQuest* quest = g_1415681b8;
    if (quest == nullptr) return nullptr;
    switch (group) {
    case kGroupOne:
        return quest->GetCast(condition.cast);
    case kGroupPlayer:
        return quest->GetPlayer();
    case kGroup2:
        return quest->GetCast2(index);
    case kGroup3:
        return quest->GetCast3(index);
    case kGroup4:
        return quest->GetCast4(index);
    }
    return nullptr;
}

// What EventCast.h calls the character code and the master is the stage of a member.
int QuestAutoTalk::HasChanged(const Condition& condition, EventCast* cast, int set) {
    if (cast == nullptr) return 0;
    if (static_cast<unsigned int>(condition.kind) > kConditionNum - 1) return 0;
    int result = 0;
    switch (condition.kind) {
    case kFlag1:
        return IsFlagChanged2f8(cast, 1 << 1, set);
    case kFlag14:
        return IsFlagChanged2fc(cast, 1 << 14, set);
    case kFlag19:
        return IsFlagChanged2f8(cast, 1 << 19, set);
    case kFlag12:
        if (set) {
            result = !(cast->m_snapFlags46c & 1 << 12) && (cast->m_flagWord2fc & 1 << 12);
        } else {
            result = !(cast->m_snapFlags46c & 1 << 13) && (cast->m_flagWord2fc & 1 << 13);
        }
        break;
    case kBossShotOut:
        return IsBossShotOutChanged(set);
    case kBossHitByShot:
        return IsBossHitByShotChanged(set);
    case kBossShotUnbroken:
        return IsBossShotUnbrokenChanged(set);
    case kFlag16:
        if (set) {
            result = !(cast->m_snapFlags46c & 1 << 16) && (cast->m_flagWord2fc & 1 << 16);
        } else {
            result = (cast->m_snapFlags46c & 1 << 16) && !(cast->m_flagWord2fc & 1 << 16);
        }
        break;
    case kBossStage:
        if (!HasStyleGuardsChanged(!set)) return 0;
        {
            const int stage = cast->GetStage();
            result = GetRisanStage() == stage;
        }
        break;
    case kOtherStage:
        if (!HasStyleGuardsChanged(!set)) return 0;
        {
            const int stage = cast->GetStage();
            result = GetRisanStage() != stage;
        }
        break;
    case kStageState:
        return IsGuardActiveChanged(cast->GetStage(), set);
    case kNotFlag19:
        return IsFlagChanged2f8(cast, 1 << 19, !set);
    case kFlag17:
        if (set) {
            result = !(cast->m_snapFlags46c & 1 << 17) && (cast->m_flagWord2fc & 1 << 17);
        } else {
            result = (cast->m_snapFlags46c & 1 << 17) && !(cast->m_flagWord2fc & 1 << 17);
        }
        break;
    case kOnStage:
        if (cast->GetStage() == cast->m_chara3a8) return 0;
        if (cast->GetStage() != condition.stage && cast->m_previousStage360 != condition.stage) return 0;
        result = cast->GetStage() == condition.stage;
        if (!set) result ^= 1;
        break;
    default:
        return 0;
    }
    return result;
}

int QuestAutoTalk::TestBecameFalse(const Condition& condition, int act) { return TestChange(condition, act, 0); }

int QuestAutoTalk::TestChange(const Condition& condition, int act, int set) {
    if (condition.group < 0) return 0;
    if (condition.group >= kGroupNum || g_1415681b8 == nullptr) return 0;
    AutoTalkQuest* quest = g_1415681b8;
    int result = 0;
    int num;
    switch (condition.group) {
    case kGroupOne:
    case kGroupPlayer:
        num = 1;
        break;
    case kGroup2:
        num = quest->GetCastCount2();
        break;
    case kGroup3:
        num = quest->GetCastCount3();
        break;
    case kGroup4:
        num = quest->GetCastCount4();
        break;
    default:
        num = 0;
        break;
    }
    for (int i = 0; i < num; ++i) {
        EventCast* cast = GetMember(condition.group, condition, i);
        if (cast && cast->m_flags2f8.b5 && HasChanged(condition, cast, set)) {
            if (act) Queue(condition, cast);
            result = 1;
        }
    }
    return result;
}

int QuestAutoTalk::TestCount(const Condition& condition, int act, int more) {
    int count = 0;
    if (condition.group >= 0 && condition.group < kGroupNum && g_1415681b8 != nullptr) {
        AutoTalkQuest* quest = g_1415681b8;
        int num;
        switch (condition.group) {
        case kGroupOne:
        case kGroupPlayer:
            num = 1;
            break;
        case kGroup2:
            num = quest->GetCastCount2();
            break;
        case kGroup3:
            num = quest->GetCastCount3();
            break;
        case kGroup4:
            num = quest->GetCastCount4();
            break;
        default:
            num = 0;
            break;
        }
        for (int i = 0; i < num; ++i) {
            EventCast* cast = GetMember(condition.group, condition, i);
            if (cast == nullptr || !cast->m_flags2f8.b5) continue;
            int holds;
            switch (condition.kind) {
            case kAlways:
                holds = 1;
                break;
            case kFlag1:
                holds = cast->m_flags2f8.b1;
                break;
            case kFlag14:
                holds = cast->m_flags2fc.b14;
                break;
            case kFlag19:
                holds = cast->m_flags2f8.b19;
                break;
            case kFlag12:
                holds = cast->m_flags2fc.b12;
                break;
            case kBossShotOut:
                holds = IsBossShotOut();
                break;
            case kBossHitByShot:
                holds = IsBossHitByShot();
                break;
            case kBossShotUnbroken:
                holds = IsBossShotUnbroken();
                break;
            case kFlag16:
                holds = cast->m_flags2fc.b16;
                break;
            case kNotFlag19:
                holds = !cast->m_flags2f8.b19;
                break;
            case kBossStage:
                holds = 0;
                if (!HasStyleGuards()) {
                    const int stage = cast->GetStage();
                    holds = GetRisanStage() == stage;
                }
                break;
            case kOtherStage:
                holds = 0;
                if (!HasStyleGuards()) {
                    const int stage = cast->GetStage();
                    holds = GetRisanStage() != stage;
                }
                break;
            case kFlag17:
                holds = cast->m_flags2fc.b17;
                break;
            case kStageState:
                holds = IsGuardActive(cast->GetStage());
                break;
            case kOnStage:
                holds = cast->GetStage() == condition.stage;
                break;
            default:
                holds = 0;
                break;
            }
            if (holds) ++count;
        }
    }
    if (more) {
        if (count <= condition.number) return 0;
    } else {
        if (count >= condition.number) return 0;
    }
    if (act) Queue(condition, nullptr);
    return 1;
}

int QuestAutoTalk::TestMore(const Condition& condition, int act) { return TestCount(condition, act, 1); }

}  // namespace Quest
}  // namespace Game
}  // namespace XG
