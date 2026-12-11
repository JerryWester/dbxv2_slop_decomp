#include "Game/System/UserLog/RichPresenceServer.h"
#include "Game/Common/Message/File.h"
#include "ao/System.h"
#include "XG/Heap.h"
#include <sstream>

namespace XG {
namespace Game {
namespace System {
namespace UserLog {
namespace Detail {

extern const char* sub_1402b9940();
extern std::string ConvertUtf16ToUtf8(const std::wstring& str);

struct QuestInfo {
    unsigned char pad00[0x18];
    unsigned int id;
};
struct QuestMgr;
struct EventMgr;
struct SaveDataMgr;
struct LobbyInfo;
struct CharSlot;
struct FlowMgr;
struct SceneMgrBase {
    virtual ~SceneMgrBase();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual int GetState();  // +0x40
};

extern QuestMgr* g_quest_mgr;
extern EventMgr* g_event_mgr;
extern SaveDataMgr* g_save_mgr;
extern FlowMgr* g_flow_mgr;

extern QuestInfo* GetCurrentQuest(QuestMgr* mgr);
extern int IsEventStone(EventMgr* mgr);
extern int IsEventMilk(EventMgr* mgr);
extern LobbyInfo* GetLobbyInfo(SaveDataMgr* mgr);
extern int GetLobbyMode(LobbyInfo* info);
extern CharSlot* GetCharSlot(SaveDataMgr* mgr, int index);
extern CharSlot* GetSlotInner(CharSlot* slot);
extern unsigned int GetCharLevel(void* data);
extern int HasSceneMgr();
extern SceneMgrBase* GetSceneMgr();
extern int GetFlowState(FlowMgr* mgr);

class ISteamFriends {
public:
    virtual void vf00() = 0; virtual void vf01() = 0; virtual void vf02() = 0; virtual void vf03() = 0;
    virtual void vf04() = 0; virtual void vf05() = 0; virtual void vf06() = 0; virtual void vf07() = 0;
    virtual void vf08() = 0; virtual void vf09() = 0; virtual void vf10() = 0; virtual void vf11() = 0;
    virtual void vf12() = 0; virtual void vf13() = 0; virtual void vf14() = 0; virtual void vf15() = 0;
    virtual void vf16() = 0; virtual void vf17() = 0; virtual void vf18() = 0; virtual void vf19() = 0;
    virtual void vf20() = 0; virtual void vf21() = 0; virtual void vf22() = 0; virtual void vf23() = 0;
    virtual void vf24() = 0; virtual void vf25() = 0; virtual void vf26() = 0; virtual void vf27() = 0;
    virtual void vf28() = 0; virtual void vf29() = 0; virtual void vf30() = 0; virtual void vf31() = 0;
    virtual void vf32() = 0; virtual void vf33() = 0; virtual void vf34() = 0; virtual void vf35() = 0;
    virtual void vf36() = 0; virtual void vf37() = 0; virtual void vf38() = 0; virtual void vf39() = 0;
    virtual void vf40() = 0; virtual void vf41() = 0; virtual void vf42() = 0;
    virtual bool SetRichPresence(const char* pchKey, const char* pchValue) = 0;  // +0x158
};

static inline ISteamFriends* SteamFriends() {
    static void* s_ctx[3] = { nullptr, nullptr, nullptr };
    return *reinterpret_cast<ISteamFriends**>(SteamInternal_ContextInit(s_ctx));
}

struct Range {
    unsigned int begin;
    unsigned int end;
    Range() : begin(0xffffffffu), end(0xffffffffu) {}
    Range(unsigned int v) : begin(v), end(v + 1) {}
    Range(unsigned int b, unsigned int e) : begin(b), end(e) {}
    bool Match(unsigned int v) const {
        if (begin != 0xffffffffu && end != 0xffffffffu) {
            if (begin > v || v >= end) return false;
        }
        return true;
    }
};

struct Filter {
    Range category;
    Range action;
    Range label;
    Filter(Range c, Range a, Range l) : category(c), action(a), label(l) {}
    bool Match(const Record& r) const {
        return category.Match(r.category) && action.Match(r.action) && label.Match(r.label);
    }
};

static const Filter kFilter0(Range(0), Range(0), Range());
static const Filter kFilter1(Range(0xe), Range(1), Range());
static const Filter kFilter2(Range(6), Range(5), Range());
static const Filter kFilter3(Range(6), Range(), Range());
static const Filter kFilter4(Range(0), Range(1), Range());
static const Filter kFilter5(Range(0), Range(2), Range());
static const Filter kFilter6(Range(1), Range(0), Range());
static const Filter kFilter7(Range(2), Range(0), Range());
static const Filter kFilter8(Range(3), Range(0), Range());

static const wchar_t* const kPresenceKeys[0x1d] = {
    L"PC_R_PRESENCE_TITLE",
    L"PC_R_PRESENCE_SINGLELOBBY",
    L"PC_R_PRESENCE_MULTILOBBY",
    L"PC_R_PRESENCE_RANKMATCH",
    L"PC_R_PRESENCE_PLAYERMATCH",
    L"PC_R_PRESENCE_TENKAICHITOURNAMENT",
    L"PC_R_PRESENCE_TIMEPATROL",
    L"PC_R_PRESENCE_PARALLELQUEST",
    L"PC_R_PRESENCE_ENDLESSMATCH",
    L"PC_R_PRESENCE_FREEBATTLE",
    L"PC_R_PRESENCE_LOCALBATTLE",
    L"PC_R_PRESENCE_LOCALBATTLESECOND",
    L"PC_R_PRESENCE_TRAINING",
    L"PC_R_PRESENCE_TEACHERQUEST",
    L"PC_R_PRESENCE_EXPERTMISSION",
    L"PC_R_PRESENCE_EVENTSTONE",
    L"PC_R_PRESENCE_EVENTMILK",
    L"PC_R_PRESENCE_KAMEHOUSE",
    L"PC_R_PRESENCE_SATANHOUSE",
    L"PC_R_PRESENCE_CAPSULECORPORATION",
    L"PC_R_PRESENCE_NAMEKIANHOUSE",
    L"PC_R_PRESENCE_MAJINHOUSE",
    L"PC_R_PRESENCE_FREEZASHIP",
    L"PC_R_PRESENCE_PATROLLERSCHOOL",
    L"PC_R_PRESENCE_TOKINEST",
    L"PC_R_PRESENCE_WAITING",
    L"PC_R_PRESENCE_RAIDQUEST",
    L"PC_R_PRESENCE_MULTIRAIDQUEST",
    L"PC_R_PRESENCE_LEVEL",
};

void RichPresenceServer::Destroy() {
    UserLog::RichPresenceServer* inst = UserLog::RichPresenceServer::GetInstancePtr();
    if (inst != nullptr) {
        delete inst;
    }
}

void RichPresenceServer::Create() {
    if (UserLog::RichPresenceServer::GetInstancePtr() != nullptr) {
        return;
    }
    RichPresenceServer* inst = XG_NEW RichPresenceServer();
    if (inst == nullptr) {
        return;
    }
    inst->m_messages.resize(0x1d);
    std::string path("data/msg/system_message_");
    path += sub_1402b9940();
    path += ".msg";
    Battle::SetCharacterFile(&inst->m_file_table, 0, path.c_str(), 1, 0x80);
}

void RichPresenceServer::LoadMessages(const Common::Message::MsgData* msg) {
    for (std::size_t i = 0; i < m_messages.size(); ++i) {
        const wchar_t* text = Common::Message::MsgData::ResolveTextW(msg, kPresenceKeys[i], 0);
        std::wstring wstr(text);
        m_messages[i] = ConvertUtf16ToUtf8(wstr);
    }
}

void RichPresenceServer::OnLog(const Record& record) {
    if (kFilter0.Match(record) || kFilter1.Match(record)) {
        SetPresence(0);
        return;
    }
    if (kFilter2.Match(record) || kFilter3.Match(record)) {
        return;
    }
    if (kFilter4.Match(record)) {
        if (GetFlowState(g_flow_mgr) == 0x11) {
            SetPresence(0x18);
            return;
        }
        int mode = GetLobbyMode(GetLobbyInfo(g_save_mgr));
        CharSlot* slot = GetSlotInner(GetCharSlot(g_save_mgr, -1));
        unsigned int level = GetCharLevel(reinterpret_cast<char*>(slot) + 0xa8);
        SetLevelPresence(level);
        SetPresence((mode == 2) ? 2 : 1);
        return;
    }
    if (kFilter5.Match(record)) {
        if (HasSceneMgr() && GetSceneMgr()->GetState() == 1) {
            SetPresence(0x18);
        } else {
            SetPresence(0);
        }
        return;
    }
    if (kFilter6.Match(record)) {
        EventMgr* ev = g_event_mgr;
        if (ev != nullptr) {
            if (IsEventStone(ev)) {
                SetPresence(0xf);
                return;
            }
            if (IsEventMilk(ev)) {
                SetPresence(0x10);
                return;
            }
        }
        int mode = GetLobbyMode(GetLobbyInfo(g_save_mgr));
        switch (record.value) {
            case 2:
                SetPresence(0x12);
                break;
            case 3:
                SetPresence(0x13);
                break;
            case 4:
            case 7:
                SetPresence(0x14);
                break;
            case 5:
            case 8:
                SetPresence(0x16);
                break;
            case 6:
            case 9:
                SetPresence(0x15);
                break;
            case 10:
                SetPresence(0x18);
                break;
            case 11:
                SetPresence(0x11);
                break;
            case 12:
                SetPresence(0x17);
                break;
            default:
                SetPresence((mode == 2) ? 2 : 1);
                break;
        }
        return;
    }
    if (kFilter7.Match(record)) {
        switch (record.label) {
            case 1:
                SetPresence(6);
                break;
            case 2:
                SetPresence(7);
                break;
            case 4: {
                QuestInfo* q = GetCurrentQuest(g_quest_mgr);
                if (q->id - 0x96u <= 5u) {
                    SetPresence(0x17);
                } else {
                    SetPresence(0xd);
                }
                break;
            }
            case 5:
                SetPresence(0xe);
                break;
            case 6:
                SetPresence(0x1a);
                break;
            case 7:
                SetPresence(0x17);
                break;
            case 8:
                SetPresence(0x1b);
                break;
            case 9:
                SetPresence(4);
                break;
            case 10:
            case 17:
                SetPresence(3);
                break;
            case 11:
                SetPresence(9);
                break;
            case 12:
                SetPresence(0xa);
                break;
            case 13:
                SetPresence(8);
                break;
            case 14:
                SetPresence(5);
                break;
            case 15:
                SetPresence(0xc);
                break;
            default:
                SetPresence(0x19);
                break;
        }
        return;
    }
    if (kFilter8.Match(record)) {
        SetLevelPresence(static_cast<unsigned int>(record.value));
    }
}

void RichPresenceServer::SetLevelPresence(unsigned int level) {
    std::stringstream ss;
    ss << m_messages[28].c_str();
    ss << " ";
    ss << level;
    if (SteamFriends() != nullptr) {
        SteamFriends()->SetRichPresence("level", ss.str().c_str());
    }
}

void RichPresenceServer::SetPresence(int id) {
    if (m_unkd8 == 0) {
        Battle::OpenCharacterFilesImmediate(&m_file_table);
        const void* data = Battle::GetLoadedCharacterFile(&m_file_table, 0);
        LoadMessages(reinterpret_cast<const Common::Message::MsgData*>(data));
        m_unkd8 = 1;
    }
    std::size_t idx = static_cast<std::size_t>(id);
    if (idx < 0x1d && SteamFriends() != nullptr) {
        SteamFriends()->SetRichPresence("status", m_messages[idx].c_str());
    }
}

}  // namespace Detail
}  // namespace UserLog
}  // namespace System
}  // namespace Game
}  // namespace XG
