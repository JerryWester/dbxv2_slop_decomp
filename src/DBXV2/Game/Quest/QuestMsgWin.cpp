#include "XG/Heap.h"
#include "Game/Quest/QuestMsgWin.h"
#include "Game/Menu/Talk.h"
#include "Game/Common/CharaNames.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/Message/File.h"
#include "Game/Common/Message/TextDraw.h"
#include "Game/Common/Message/TextDrawManager.h"
#include "Game/Common/ScrFade.h"
#include "Game/Common/StringUtil.h"
#include <cstdint>
#include <cstring>
#include <cwchar>

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);  // 0x140158980
extern template basic_string<wchar_t>::~basic_string();                                // 0x140049330
}

namespace XG {
namespace Game {
namespace Quest {
class MsgWinCast;
}
}
}

XG::Game::Quest::MsgWinCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Quest {

// Views of other quest and battle types, only what this file uses.
class MsgWinMob {
public:
    unsigned int GetPortraitC(int index) const;  // 0x1400c9410
};

class MsgWinCastSpec {
public:
    int GetChara();                 // 0x1400431a0 (folded)
    int GetCostume();               // 0x1400433d0 (folded)
};

struct MsgWinCastData {
    unsigned char m_unknown00[8];
    int m_figure08;                 // only its address goes on
};

class MsgWinCast {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27();
    virtual void vf28(); virtual void vf29(); virtual void vf30(); virtual void vf31();
    virtual void vf32(); virtual void vf33(); virtual void vf34(); virtual void vf35();
    virtual void vf36();
    virtual MsgWinMob* GetMob();    // [37] +0x128
    virtual void vf38(); virtual void vf39();
    virtual void vf40(); virtual void vf41(); virtual void vf42(); virtual void vf43();
    virtual void vf44(); virtual void vf45(); virtual void vf46(); virtual void vf47();
    virtual void vf48(); virtual void vf49(); virtual void vf50(); virtual void vf51();
    virtual void vf52(); virtual void vf53(); virtual void vf54(); virtual void vf55();
    virtual void vf56(); virtual void vf57(); virtual void vf58(); virtual void vf59();
    virtual void vf60(); virtual void vf61(); virtual void vf62(); virtual void vf63();
    virtual void vf64(); virtual void vf65(); virtual void vf66(); virtual void vf67();
    virtual void vf68(); virtual void vf69(); virtual void vf70(); virtual void vf71();
    virtual void vf72(); virtual void vf73(); virtual void vf74(); virtual void vf75();
    virtual void vf76(); virtual void vf77(); virtual void vf78(); virtual void vf79();
    virtual void vf80(); virtual void vf81(); virtual void vf82(); virtual void vf83();
    virtual void vf84(); virtual void vf85(); virtual void vf86(); virtual void vf87();
    virtual void vf88(); virtual void vf89(); virtual void vf90(); virtual void vf91();
    virtual void vf92(); virtual void vf93();
    virtual int HasMaster();        // [94] +0x2f0
    MsgWinCast* GetMaster();        // 0x1407de3e0
    int GetPlayerIndex();           // 0x1407de420
    const wchar_t* GetName();       // 0x1407de450

    unsigned char m_unknown08[0x30];
    MsgWinCastData* m_data38;
    MsgWinCastSpec m_spec40;
};

class MsgWinCastList {
public:
    MsgWinCast* GetCast(int index);  // 0x1407e2e30
    int GetCount();                  // 0x1407e2eb0
    MsgWinCast* sub_1407e2ed0();
    MsgWinCast* sub_1407e3230();
    MsgWinCast* sub_1407e3290();
};

union MsgWinColor {
    unsigned int value;
    struct {
        unsigned char b, g, r, a;
    };
};

struct MsgWinQuest {
    unsigned char m_unknown000[0x960];
    MsgWinCastList* m_casts960;
};

// The display of the battle, which holds the talk window.
class MsgWinHud {
public:
    const wchar_t* GetButtonText(int file, const char* name);   // 0x1401b50f0
    Eva::EmTextureContainer* GetFaces(int chara);               // 0x1401b4de0
    Menu::Talk* GetTalk() {
        return reinterpret_cast<Menu::Talk*>(reinterpret_cast<unsigned char*>(this) + 0x1ea70);
    }
};

class MsgWinSelect {
public:
    int GetIndex();                 // 0x140092050
};

struct MsgWinBattle {
    unsigned char m_unknown0000[0x7c];
    MsgWinSelect m_select7c;
    unsigned char m_unknown007d[0x3a58 - 0x7d];
    MsgWinMob* m_mobs3a58[14];
    unsigned char m_unknown3ac8[0xf90];
    MsgWinHud* m_hud4a58;
    MsgWinMob* GetMob(int index) {
        return static_cast<unsigned int>(index) < 14 ? m_mobs3a58[index] : nullptr;
    }
};

class MsgWinNames {
public:
    const wchar_t* Find(const wchar_t* key);  // 0x1406786f0
};

extern MsgWinQuest* g_1415681b8;
extern MsgWinBattle* g_1415681c0;
extern void* g_1415681d0;
extern Common::ScrFade* g_141568230;
extern const wchar_t* g_1414c19d0[1];  // "[CHARA_NAME]"
MsgWinNames* sub_140668cb0(void* service);
int sub_140814c20(MsgWinMob* mob, std::wstring* name, int flag);
// Which of the three partners a speaker stands for.
int sub_14080aa50(int chara);
int sub_14080ab10(int chara);
int sub_14080ab40(int chara);
int sub_14080ab20(const int* figure);
int sub_14080ab50(const int* figure);
const wchar_t* sub_140815640(wchar_t* buffer, unsigned int size);
int sub_140086cb0();
int sub_140817550();

QuestMsgWin::QuestMsgWin()
    : m_talk08(nullptr), m_draw10(nullptr), m_messages18(nullptr), m_line20(0), m_page24(0), m_result28(0), m_visible2c(1),
      m_hideWindow48(0) {
    for (int i = 0; i < sizeof(m_choices30) / sizeof(m_choices30[0]); ++i) {
        m_choices30[i] = nullptr;
    }
    m_talk08 = g_1415681c0->m_hud4a58->GetTalk();
}

QuestMsgWin::~QuestMsgWin() {
    delete m_draw10;
    m_draw10 = nullptr;
    m_talk08 = nullptr;
}

void QuestMsgWin::Draw(Eva::EmDrawContext* context) {
    Common::ScrFade* fade = g_141568230;
    int hidden = 0;
    if (fade && fade->GetMode() == 1 && fade->GetState() == 0) {
        hidden = 1;
    }
    if (m_draw10 && m_draw10->HasSlot() && m_visible2c && !hidden && !m_hideWindow48 &&
        !m_talk08->HasStateMask(0x200)) {
        m_draw10->CallCb690(reinterpret_cast<std::uintptr_t>(context));
    }
}

void QuestMsgWin::Close() {
    if (m_draw10) {
        m_draw10->ReleaseSlot();
        if (m_draw10) {
            delete m_draw10;
            m_draw10 = nullptr;
        }
    }
    m_messages18 = nullptr;
    m_line20 = 0;
    m_page24 = 0;
    m_talk08->Close();
}

int QuestMsgWin::IsFinished() {
    return m_draw10 == nullptr;
}

int QuestMsgWin::Advance() {
    m_talk08->SetState(Menu::Talk::kMaskNextPage, 1);
    return 1;
}

int QuestMsgWin::ReplaceNames(std::wstring& text) {
    int replaced = 0;
    for (unsigned int i = 0; i < 1; ++i) {
        const wchar_t* key = i != 1 ? g_1414c19d0[i] : nullptr;
        if (!key) {
            continue;
        }
        std::size_t length = wcslen(key);
        std::size_t position = text.find(key, 0, length);
        if (position == std::wstring::npos) {
            continue;
        }
        if (i == 0) {
            MsgWinBattle* battle = g_1415681c0;
            MsgWinMob* mob = battle->GetMob(battle->m_select7c.GetIndex());
            if (mob) {
                std::wstring name(L"");
                if (sub_140814c20(mob, &name, 0)) {
                    text.replace(position, length, name.c_str(), name.size());
                    replaced = 1;
                }
            }
        }
    }
    return replaced;
}

void QuestMsgWin::SetChoiceText(int index, const void* text) {
    if (static_cast<unsigned int>(index) < kChoiceCount) {
        m_choices30[index] = text;
    }
}

// Speakers without a fighter of their own get their name from a table.
static inline const wchar_t* GetTableName(int* speaker, int costume, int* image, int* hide_name) {
    if (*speaker < 0x5a) {
        return L"";
    }
    if (*speaker >= 0x62 && *speaker != 0x9f) {
        return L"";
    }
    MsgWinNames* names = sub_140668cb0(g_1415681d0);
    wchar_t key[0x20];
    switch (*speaker) {
    case 0x60:
        Common::FormatString(key, 0x20, L"chara_ex_talker_%03d", costume);
        *image = costume;
        break;
    case 0x61:
        Common::FormatString(key, 0x20, L"chara_ex_noface_%03d", costume);
        *image = -1;
        break;
    case 0x9f:
        *image = -1;
        *hide_name = 1;
        return L"";
    default:
        Common::FormatString(key, 0x20, L"chara_ex_%03d", *speaker - 0x5a);
        *speaker = -1;
        *image = -1;
        break;
    }
    return names->Find(key);
}

void QuestMsgWin::Open(const Common::Message::MsgData* messages, int line, int choices, int state,
                       int speaker, int costume, int image, const wchar_t* name, int cast) {
    MsgWinQuest* quest = g_1415681b8;
    MsgWinBattle* battle = g_1415681c0;
    m_messages18 = messages;
    m_line20 = line;
    if (m_draw10) {
        delete m_draw10;
        m_draw10 = nullptr;
    }
    int pages = Common::Message::MsgData::GetTextCount(m_messages18, m_line20);
    m_draw10 = XG_NEW Common::Message::TextDraw();
    Common::Message::TextParam* param = m_draw10->GetParam();
    param->SetFloat08(420.0f);
    param->SetFloat0c(490.0f);
    param->SetWidth(660.0f);
    param->SetHeight(220.0f);
    param->SetFloat18(0.0f);
    param->SetFloat1c(0.8f);
    param->SetFloat20(0.8f);
    param->SetFloat24(1.0f);
    param->SetWord28(0);
    param->SetWord2c(0);
    param->SetWord30(0);
    MsgWinColor color;
    color.r = 0;
    color.g = 0;
    color.b = 0;
    color.a = 0xff;
    param->SetPackedColor(color.value);
    param->SetWord38(0);

    MsgWinHud* hud = battle->m_hud4a58;
    int no_cancel = 0;
    int choice_count = 0;
    const wchar_t* choice_texts[kChoiceCount];
    choice_texts[0] = nullptr;
    choice_texts[1] = nullptr;
    choice_texts[2] = nullptr;
    if (choices > 0) {
        choice_count = 2;
        choice_texts[0] = hud->GetButtonText(0, "BHD_BTN_02_000");
        choice_texts[1] = hud->GetButtonText(0, "BHD_BTN_02_001");
    }
    int given = 0;
    for (int i = 0; i < sizeof(m_choices30) / sizeof(m_choices30[0]); ++i) {
        if (m_choices30[i]) {
            ++given;
        }
    }
    if (given > 0) {
        choice_count = given;
        choice_texts[0] = static_cast<const wchar_t*>(m_choices30[0]);
        choice_texts[1] = static_cast<const wchar_t*>(m_choices30[1]);
        choice_texts[2] = static_cast<const wchar_t*>(m_choices30[2]);
        no_cancel = 1;
    }

    int hide_name = 0;
    const wchar_t* table_name = GetTableName(&speaker, costume, &image, &hide_name);
    if (wcscmp(name, L"") == 0) {
        name = table_name;
    }

    // A partner speaks: the window shows the fighter that plays it.
    int is_partner = 0;
    MsgWinMob* mob = nullptr;
    int index = -1;
    int face_chara = speaker;
    if (sub_14080aa50(speaker)) {
        if (quest->m_casts960) {
            MsgWinCast* member = quest->m_casts960->sub_1407e3290();
            if (member) {
                mob = member->GetMob();
                speaker = member->m_spec40.GetChara();
                costume = member->m_spec40.GetCostume();
                index = member->GetPlayerIndex();
                MsgWinCast* master = member->GetMaster();
                if (master) {
                    mob = master->GetMob();
                    speaker = master->m_spec40.GetChara();
                    costume = master->m_spec40.GetCostume();
                    index = master->GetPlayerIndex();
                    is_partner = 1;
                }
            }
        }
    } else if (sub_14080ab40(speaker)) {
        if (quest->m_casts960) {
            MsgWinCast* member = quest->m_casts960->sub_1407e3230();
            if (member) {
                MsgWinCast* master = member->GetMaster();
                if (master) {
                    mob = member->GetMob();
                    speaker = master->m_spec40.GetChara();
                    costume = master->m_spec40.GetCostume();
                    index = master->GetPlayerIndex();
                    is_partner = 1;
                }
            }
        }
    } else if (sub_14080ab10(speaker)) {
        if (quest->m_casts960) {
            MsgWinCast* member = quest->m_casts960->sub_1407e2ed0();
            if (member) {
                MsgWinCast* master = member->GetMaster();
                if (master) {
                    mob = member->GetMob();
                    speaker = master->m_spec40.GetChara();
                    costume = master->m_spec40.GetCostume();
                    index = master->GetPlayerIndex();
                    is_partner = 1;
                }
            }
        }
    } else if (quest->m_casts960 && cast >= 0 && cast < quest->m_casts960->GetCount()) {
        MsgWinCast* member = quest->m_casts960->GetCast(cast);
        if (member && member->HasMaster()) {
            MsgWinCast* master = member->GetMaster();
            if (master) {
                mob = master->GetMob();
                speaker = master->m_spec40.GetChara();
                costume = master->m_spec40.GetCostume();
                index = master->GetPlayerIndex();
            }
        }
    }

    MsgWinCast* shown = QmlIdToEventCast(index);
    if (shown) {
        if (IsAvatar(shown->m_spec40.GetChara())) {
            name = shown->GetName();
        }
        if (sub_14080ab50(&shown->m_data38->m_figure08) |
            sub_14080ab20(&shown->m_data38->m_figure08)) {
            wchar_t buffer[0x40] = {};
            name = sub_140815640(buffer, 0x40);
        }
    }

    if (mob && is_partner) {
        int portrait = mob->GetPortraitC(0);
        m_talk08->Start(pages, state, speaker, costume, choice_count, no_cancel,
                        wcscmp(name, L"") == 0 ? nullptr : name, nullptr, image, portrait, 0, 0);
    } else {
        Eva::EmTextureContainer* faces = hud->GetFaces(face_chara);
        m_talk08->Start(pages, state, speaker, costume, choice_count, no_cancel,
                        wcscmp(name, L"") == 0 ? nullptr : name, faces, image, -1, hide_name,
                        m_hideWindow48);
    }
    m_talk08->SetChoice(0, choice_texts[0]);
    m_talk08->SetChoice(1, choice_texts[1]);
    m_talk08->SetChoice(2, choice_texts[2]);
    m_page24 = -1;
    m_result28 = 0;
    m_choices30[0] = nullptr;
    m_choices30[1] = nullptr;
    m_choices30[2] = nullptr;
}

void QuestMsgWin::Update() {
    if (m_draw10) {
        if (m_talk08->IsSuspended()) {
            m_result28 = 0;
            m_result28 = m_talk08->GetSelected() != 0;
            if (m_draw10) {
                delete m_draw10;
                m_draw10 = nullptr;
            }
            m_messages18 = nullptr;
            m_line20 = 0;
            m_page24 = 0;
        } else if (m_talk08->GetPhase() == Menu::Talk::kPhaseOpening ||
            m_talk08->GetPhase() == Menu::Talk::kPhaseClosing ||
            m_talk08->GetPhase() == Menu::Talk::kPhaseOpen) {
            if (Common::IsLastFrameworkFrame()) {
                int page = m_talk08->GetPage();
                if (static_cast<unsigned int>(page) <
                        Common::Message::MsgData::GetTextCount(m_messages18, m_line20) &&
                    page != m_page24) {
                    m_page24 = page;
                    int visible = 1;
                    if (sub_140086cb0() && sub_140817550()) {
                        visible = 0;
                    }
                    if (m_draw10) {
                        std::wstring text(static_cast<const wchar_t*>(Common::Message::MsgData::GetText(
                            m_messages18, m_line20, m_page24)));
                        ReplaceNames(text);
                        m_draw10->ConfigureTextSlot(0, text.c_str(), 1, 0, 1, visible, 0);
                    }
                    Common::Message::GetSharedTextDrawManager()->UpdateSettings(1, 1);
                }
            }
            if (m_draw10) {
                m_talk08->PlaceText(m_draw10);
                m_draw10->RefreshParameters();
            }
        } else if (m_draw10) {
            m_draw10->ReleaseSlot();
        }
    } else {
        m_hideWindow48 = 0;
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
