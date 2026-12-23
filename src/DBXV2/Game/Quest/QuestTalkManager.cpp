#include "XG/Heap.h"
#include "Game/Quest/QuestTalkManager.h"
#include "Game/Battle/HudCockpit.h"
#include "Game/Common/CharaNames.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/ScrFade.h"
#include "Game/Quest/QuestAutoTalk.h"
#include "Game/Quest/QuestBattleTalk.h"
#include "Game/Quest/QuestCommonTalk.h"
#include "Game/Quest/QuestDialogueTalk.h"

namespace XG {
namespace Game {
namespace Quest {

struct TalkScene;

// Views of the two globals, only what this file uses.
struct TalkQuestSystem {
    unsigned char m_unknown000[0x908];
    TalkScene* m_scene908;
};

struct TalkBattleSystem {
    unsigned char m_unknown0000[0x4a58];
    Battle::HudCockpit* m_cockpit4a58;
};

extern TalkQuestSystem* g_1415681b8;
extern TalkBattleSystem* g_1415681c0;
extern Common::ScrFade* g_141568230;

int sub_14001fa10();  // folded, always 1
int sub_140771dd0(TalkScene* scene);
int sub_140817d90();  // the information window is there and ready
int sub_140817400();  // the quest has dialogues between characters
int sub_140817470();  // the quest has remarks of characters
void sub_140183ff0(const char* format, ...);  // debug print

inline QuestBattleTalk* QuestTalkManager::GetBattleTalk() {
    if (!m_battleTalk) {
        m_battleTalk = XG_NEW QuestBattleTalk();
    }
    return m_battleTalk;
}

QuestTalkManager::QuestTalkManager()
    : m_commonTalk(nullptr), m_dialogueTalk(nullptr), m_autoTalk(nullptr),
      m_freeTime(0.0f), m_maxAge(3.0f), m_remarkGap(1.0f), m_autoTalkStarted(0) {
    m_requests.clear();
    m_commonTalk = XG_NEW QuestCommonTalk();
    m_dialogueTalk = XG_NEW QuestDialogueTalk();
    m_autoTalk = XG_NEW QuestAutoTalk();
    m_battleTalk = nullptr;
    m_current.Reset();
}

inline QuestTalkManager::~QuestTalkManager() {
    m_requests.clear();
    if (m_battleTalk) {
        delete m_battleTalk;
        m_battleTalk = nullptr;
    }
    if (m_commonTalk) {
        delete m_commonTalk;
        m_commonTalk = nullptr;
    }
    if (m_dialogueTalk) {
        delete m_dialogueTalk;
        m_dialogueTalk = nullptr;
    }
    if (m_autoTalk) {
        delete m_autoTalk;
        m_autoTalk = nullptr;
    }
    m_current.Reset();
}

void QuestTalkManager::StopAll() {
    ClearRequests();
    ClearAutoTalk();
    if (m_battleTalk) {
        m_battleTalk->Stop(0, 1);
    }
}

void QuestTalkManager::ClearAutoTalk() {
    if (m_autoTalk) {
        m_autoTalk->Clear();
    }
}

void QuestTalkManager::ClearRequests() {
    if (m_requests.size() == 0) {
        return;
    }
    for (std::list<TalkRequest>::iterator it = m_requests.begin(); it != m_requests.end(); ++it) {
        if (!it->remark && !it->dialogue) {
            sub_140183ff0("Talk Delete Reserv Talk[%s,%d]", GetCharacterCode(it->speaker),
                          it->line);
            m_battleTalk->AddFinishedTalk(it->line);
        }
    }
    m_requests.clear();
}

int QuestTalkManager::IsFree() {
    return GetBattleTalk()->IsFree() ? 1 : 0;
}

int QuestTalkManager::IsTalkFinished(int talk) {
    if (GetBattleTalk()->GetState() == 0 || GetBattleTalk()->GetState() == 5 ||
        GetBattleTalk()->GetState() == 1 || GetBattleTalk()->GetState() == 2 ||
        GetBattleTalk()->GetState() == 6) {
        if (GetBattleTalk()->IsTalkFinished(talk)) {
            return 1;
        }
        if (talk < 0 && m_requests.size() == 0 && GetBattleTalk()->IsFree()) {
            return 1;
        }
    }
    return 0;
}

int QuestTalkManager::IsChoiceMade(int talk) {
    if (GetBattleTalk()->GetState() == 2 && GetBattleTalk()->IsChoiceMade(talk)) {
        return 1;
    }
    return 0;
}

int QuestTalkManager::IsStockLineFinished(int line) {
    return GetBattleTalk()->IsStockLineFinished(line) ? 1 : 0;
}

void QuestTalkManager::StartGreeting(int cast) {
    if (GetBattleTalk()) {
        ClearRequests();
        GetBattleTalk()->StartGreeting(cast);
    }
}

void QuestTalkManager::StartNpcTalk(int talk, int cast, int value) {
    if (GetBattleTalk()) {
        ClearRequests();
        GetBattleTalk()->StartNpcTalk(talk, -1, cast, value);
    }
}

void QuestTalkManager::Request(int table, int line, int priority, int speaker, int state,
                               int reserve, int wait, int costume, int face, int cast, int value) {
    TalkRequest request;
    request.Reset();
    MonitorLock lock(m_monitor);
    if (table == 0xc) {
        request.remark = 0;
    } else if (table == 0xf) {
        request.dialogue = 1;
    }
    if (!wait) {
        if (m_requests.size() > 0) {
            for (std::list<TalkRequest>::iterator it = m_requests.begin(); it != m_requests.end();) {
                if (it->remark || it->dialogue) {
                    sub_140183ff0("Talk Delete Common Talk[%s,%d]", GetCharacterCode(it->speaker),
                                  it->line);
                    it = m_requests.erase(it);
                } else {
                    ++it;
                }
            }
        }
        m_battleTalk->Stop(0, 1);
        request.table = table;
        request.line = line;
        request.priority = priority;
        request.speaker = speaker;
        request.state = state;
        request.reserve = reserve;
        request.wait = wait;
        request.costume = costume;
        request.face = face;
        request.cast = cast;
        request.value = value;
        m_requests.push_front(request);
    } else if (m_requests.size() > 0) {
        std::list<TalkRequest>::iterator it = m_requests.begin();
        for (; it != m_requests.end(); ++it) {
            if (it->priority > priority) {
                return;
            }
        }
        request.table = table;
        request.line = line;
        request.priority = priority;
        request.speaker = speaker;
        request.state = state;
        request.reserve = reserve;
        request.wait = wait;
        request.costume = costume;
        request.face = face;
        request.cast = cast;
        request.value = value;
        // The search above always ends at the end of the list, so nothing is
        // deleted here.
        while (it != m_requests.end()) {
            sub_140183ff0("Talk Delete[%s,%d]", GetCharacterCode(it->speaker), it->line);
            it = m_requests.erase(it);
        }
        m_requests.push_back(request);
    } else {
        request.table = table;
        request.line = line;
        request.priority = priority;
        request.speaker = speaker;
        request.state = state;
        request.reserve = reserve;
        request.wait = wait;
        request.costume = costume;
        request.face = face;
        request.cast = cast;
        request.value = value;
        m_requests.push_back(request);
    }
}

void QuestTalkManager::StartStockLine(int line) {
    if (GetBattleTalk()) {
        ClearRequests();
        GetBattleTalk()->StartStockLine(line);
    }
}

void QuestTalkManager::LoadAutoTalk() {
    if (m_autoTalk) {
        m_autoTalk->Load();
    }
}

void QuestTalkManager::StartNext(int reserve) {
    std::list<TalkRequest>::iterator next = m_requests.begin();
    if (reserve >= 0) {
        for (std::list<TalkRequest>::iterator it = m_requests.begin(); it != m_requests.end();
             ++it) {
            if (it->reserve == reserve) {
                next = it;
                break;
            }
        }
    }
    if (m_requests.size() == 0) {
        return;
    }
    if (next->state != 3 && g_141568230 && g_141568230->IsDrawable()) {
        return;
    }
    if (GetBattleTalk() && GetBattleTalk()->IsFree()) {
        int table = next->table;
        if (table == 0xc) {
            GetBattleTalk()->Start(table, next->line, next->state, -1, next->speaker, next->costume,
                        next->face, next->cast, next->value, 0);
        } else {
            GetBattleTalk()->Start(table, 0, next->state, next->line, next->speaker, next->costume,
                        next->face, next->cast, next->value, 0);
        }
        m_current = *next;
        m_requests.erase(next);
    }
    m_freeTime = 0.0f;
}

void QuestTalkManager::Update() {
    if (g_1415681b8 && g_1415681b8->m_scene908 && sub_140771dd0(g_1415681b8->m_scene908)) {
        StopAll();
        ClearAutoTalk();
        return;
    }
    if (m_autoTalk) {
        m_autoTalk->Update();
        m_autoTalkStarted = 1;
    }
    if (!sub_140817d90()) {
        return;
    }
    if (GetBattleTalk()->IsFree()) {
        m_freeTime += Common::GetFrameDelta();
    }
    if (m_requests.size() > 0) {
        std::list<TalkRequest>::iterator first = m_requests.begin();
        if (!first->remark || first->dialogue || m_freeTime >= m_remarkGap) {
            StartNext(-1);
        }
        for (std::list<TalkRequest>::iterator it = m_requests.begin(); it != m_requests.end();) {
            if (it->remark && !it->dialogue) {
                it->age += Common::GetFrameDelta();
                if (it->age >= m_maxAge) {
                    sub_140183ff0("Talk Time Delete[%s,%d]", GetCharacterCode(it->speaker),
                                  it->line);
                    it = m_requests.erase(it);
                    continue;
                }
            }
            ++it;
        }
    }
    Battle::HudCockpit* cockpit = g_1415681c0->m_cockpit4a58;
    if (cockpit) {
        if (!sub_14001fa10()) {
            cockpit->SetFlags23a44(8, 1);
        } else {
            cockpit->SetFlags23a44(8, 0);
        }
    }
    if (sub_140817400() && m_dialogueTalk) {
        m_dialogueTalk->Update();
    }
    if (sub_140817470() && m_commonTalk) {
        m_commonTalk->Update();
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
