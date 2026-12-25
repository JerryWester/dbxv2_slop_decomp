#include "XG/Heap.h"
#include "Game/Quest/QuestInfomationWindow.h"
#include "Game/Battle/HudOverLimit.h"
#include "Game/Common/Message/File.h"
#include "Game/Common/StringUtil.h"
#include "Game/Menu/Infomation.h"
#include "Game/Quest/QuestPlayerInfomation.h"
#include "Game/Quest/QuestTalkFile.h"
#include "Game/Quest/QuestTalkManager.h"
#include <cwchar>

// Out of line in retail.
namespace std {
extern template size_t basic_string<wchar_t>::find(const wchar_t*, size_t, size_t) const noexcept;  // 0x1407be7e0
}

namespace XG {
namespace Game {
int CharCodeToId(const char* code);  // 0x140290000
int IsAvatar(int chara);             // 0x1402900c0
void sub_140183ff0(const char* format, ...);  // debug print

namespace Quest {

// Views of other quest and battle types, only what this file uses.
class InfoWindowMob {
public:
    InfoWindowMob* GetTarget() const {
        if (m_targetKind2134 >= 2) {
            return nullptr;
        }
        if (m_targetKind2134 < 0) {
            return nullptr;
        }
        return m_target2020;
    }

    unsigned char m_unknown0000[0x2020];
    InfoWindowMob* m_target2020;
    unsigned char m_unknown2028[0x2134 - 0x2028];
    int m_targetKind2134;
};

class InfoWindowHud {
public:
    Menu::Infomation* GetInfomation() {
        return reinterpret_cast<Menu::Infomation*>(reinterpret_cast<unsigned char*>(this) + 0x1f220);
    }
    Battle::HudOverLimit* GetOverLimit() {
        return reinterpret_cast<Battle::HudOverLimit*>(reinterpret_cast<unsigned char*>(this) + 0x1f6e0);
    }
};

struct InfoWindowBattle {
    unsigned char m_unknown0000[0x3a58];
    InfoWindowMob* m_mobs3a58[14];
    unsigned char m_unknown3ac8[0x4a58 - 0x3ac8];
    InfoWindowHud* m_hud4a58;
    InfoWindowMob* GetMob(int index) {
        return static_cast<unsigned int>(index) >= 14 ? nullptr : m_mobs3a58[index];
    }
};

class InfoWindowWatcher {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22();
    virtual int GetLastHit(int player);  // [23] +0xb8
};

class InfoWindowFiles {
public:
    const Common::Message::MsgData* GetMessages(int slot);  // 0x140800870
    const QuestTalkFile* GetTalkFile();                     // 0x1407fd620
};

class InfoWindowCastSpec {
public:
    const char* GetCode();  // 0x14004b9b0 (folded)
    int GetCostume();       // 0x1400433d0 (folded)
};

struct InfoWindowCast {
    unsigned char m_unknown000[0x40];
    InfoWindowCastSpec m_spec40;
    unsigned char m_unknown041[0x34c - 0x41];
    int m_player34c;
};

class InfoWindowCasts {
public:
    InfoWindowCast* GetCast(int index);  // 0x1407e2e30
    int GetCount();                      // 0x1407e2eb0
};

struct InfoWindowQuest {
    unsigned char m_unknown000[0x900];
    InfoWindowFiles* m_files900;
    unsigned char m_unknown908[0x940 - 0x908];
    QuestTalkManager* m_talks940;
    unsigned char m_unknown948[0x960 - 0x948];
    InfoWindowCasts* m_casts960;
    unsigned char m_unknown968[0xa08 - 0x968];
    InfoWindowWatcher* m_watchera08;
    int GetLastHit(int player) { return m_watchera08 ? m_watchera08->GetLastHit(player) : -1; }
};

extern InfoWindowQuest* g_1415681b8;
extern InfoWindowBattle* g_1415681c0;
// "[CHARA_NAME]", "[TARGET_NAME]", "[HYPNO_LAST_HIT]"
extern const wchar_t* g_1414c19b0[QuestInfomationWindow::kMarkCount];
const wchar_t* sub_140814c20(InfoWindowMob* mob, std::wstring* name, int flag);
void sub_140819880(int sound);  // GUESS: a sound of the battle display

QuestInfomationWindow::QuestInfomationWindow() : m_entries08(kEntryCount) {
    m_entries08.Clear();
}

QuestInfomationWindow::~QuestInfomationWindow() {}

Menu::Infomation* QuestInfomationWindow::GetWindow() {
    if (g_1415681c0 && g_1415681c0->m_hud4a58) {
        return g_1415681c0->m_hud4a58->GetInfomation();
    }
    return nullptr;
}

int QuestInfomationWindow::IsReady() {
    Menu::Infomation* window = GetWindow();
    if (window && !window->IsActive()) {
        return m_entries08.GetCount() == 0;
    }
    return 0;
}

void QuestInfomationWindow::ReplaceMark(std::wstring& out, int mark, const wchar_t* text, const wchar_t* name) {
    std::wstring source(text);
    std::size_t length = wcslen(g_1414c19b0[mark]);
    std::size_t position = source.find(g_1414c19b0[mark], 0, length);
    if (position != std::wstring::npos) {
        out = text;
        std::wstring key(g_1414c19b0[mark]);
        std::wstring value(name);
        std::wstring head(L"");
        std::wstring tail(L"");
        head = out.substr(0, position);
        tail = out.substr(position + length);
        out = head + value + tail;
    }
}

const wchar_t* QuestInfomationWindow::ReplaceNames(std::wstring& out, const wchar_t* text, int player) {
    if (!text) {
        return nullptr;
    }
    out = text;
    for (int i = 0; i < kMarkCount; ++i) {
        if (out.find(g_1414c19b0[i]) != std::wstring::npos) {
            InfoWindowBattle* battle = g_1415681c0;
            InfoWindowQuest* quest = g_1415681b8;
            std::wstring name(L"");
            switch (i) {
            case kMarkChara: {
                if (player >= GetPlayerCount() || player < 0 || !battle) {
                    return nullptr;
                }
                const wchar_t* found = sub_140814c20(battle->GetMob(player), &name, 0);
                if (!found) {
                    return nullptr;
                }
                std::wstring escaped = Common::EscapeMarkup(found);
                name = escaped.c_str();
                break;
            }
            case kMarkTarget: {
                if (player >= GetPlayerCount() || player < 0 || !battle) {
                    return nullptr;
                }
                InfoWindowMob* mob = battle->GetMob(player);
                if (!mob) {
                    return nullptr;
                }
                const wchar_t* found = sub_140814c20(mob->GetTarget(), &name, 0);
                if (!found) {
                    return nullptr;
                }
                std::wstring escaped = Common::EscapeMarkup(found);
                name = escaped.c_str();
                break;
            }
            case kMarkLastHit: {
                if (player >= GetPlayerCount() || player < 0 || !battle || !quest) {
                    return nullptr;
                }
                const int other = quest->GetLastHit(player);
                if (other >= GetPlayerCount() || other < 0) {
                    return nullptr;
                }
                const wchar_t* found = sub_140814c20(battle->GetMob(other), &name, 0);
                if (!found) {
                    return nullptr;
                }
                std::wstring escaped = Common::EscapeMarkup(found);
                name = escaped.c_str();
                break;
            }
            default:
                return nullptr;
            }
            ReplaceMark(out, i, text, name.c_str());
        }
    }
    return out.c_str();
}

void QuestInfomationWindow::Close() {
    Menu::Infomation* window = GetWindow();
    if (window) {
        window->Close();
    }
}

void QuestInfomationWindow::Add(int type, int message, int cast) {
    if (GetWindow()) {
        Entry entry;
        entry.type = type;
        entry.message = message;
        entry.cast = cast;
        m_entries08.Add(entry);
    } else {
        sub_140183ff0("Not Infomation Hud! [MSG_ID: %d][CAST_ID: %d]", message, cast);
    }
}

static inline int IsOverLimitClosed() {
    if (g_1415681c0 && g_1415681c0->m_hud4a58) {
        return !g_1415681c0->m_hud4a58->GetOverLimit()->IsActive();
    }
    return 0;
}

void QuestInfomationWindow::Update() {
    Menu::Infomation* window = GetWindow();
    if (!window) {
        return;
    }
    InfoWindowQuest* quest = g_1415681b8;
    if (window->IsActive()) {
        return;
    }
    if (quest->m_talks940 && !quest->m_talks940->IsFree()) {
        return;
    }
    if (m_entries08.GetCount() == 0) {
        return;
    }
    Entry entry = m_entries08.Pop();
    if (entry.message < 0) {
        return;
    }
    std::string name("");
    InfoWindowFiles* files = quest->m_files900;
    if (!files) {
        return;
    }
    const Common::Message::MsgData* messages = files->GetMessages(0xc);
    const QuestTalkFile* file = files->GetTalkFile();
    if (file) {
        name = file->GetTextName(file->GetAutoTalkEntry(entry.message));
    }
    if (!messages) {
        return;
    }
    int type = Menu::Infomation::WITHOUT_SPEAKER;  // stays when nobody is found
    int has_cast = 0;
    int is_avatar = 0;
    int avatar = -1;
    int player = -1;
    int chara = -1;
    int costume = -1;
    if (entry.cast >= 0 && quest->m_casts960 && entry.cast < quest->m_casts960->GetCount()) {
        InfoWindowCast* cast = quest->m_casts960->GetCast(entry.cast);
        if (cast) {
            chara = CharCodeToId(cast->m_spec40.GetCode());
            costume = cast->m_spec40.GetCostume();
            if (IsAvatar(chara)) {
                is_avatar = 1;
                avatar = cast->m_player34c;
                player = avatar;
            } else {
                player = cast->m_player34c;
            }
            has_cast = 1;
            type = entry.type;
        }
    }
    std::wstring buffer(L"");
    const wchar_t* text = ReplaceNames(
        buffer, reinterpret_cast<const wchar_t*>(Common::Message::MsgData::ResolveTextA(messages, name.c_str(), 0)), player);
    if (text && IsOverLimitClosed()) {
        sub_140819880(2);
        if (has_cast) {
            if (is_avatar) {
                GetWindow()->OpenForPlayer(type, text, avatar);
            } else {
                GetWindow()->OpenForCharacter(type, text, chara, costume);
            }
        } else {
            GetWindow()->Open(type, text);
        }
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
