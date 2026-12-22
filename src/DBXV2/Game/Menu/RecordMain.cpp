#include "XG/Heap.h"
#include "Game/Menu/RecordMain.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/ScrFade.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/FesRankingList.h"
#include "Game/Menu/RecordEmblem.h"
#include "Game/Menu/RecordEmotion.h"
#include "Game/Menu/RecordMaster.h"
#include "Game/Menu/RecordStats.h"
#include "Game/Menu/RecordStatus.h"
#include "Game/Menu/RecordTenkaichi.h"
#include "Game/Menu/RecordTop.h"
#include "Game/Menu/RecordXvs.h"
#include "Game/Menu/SearchSession.h"
#include "Game/Menu/TTLRecordDuel.h"
#include "Game/Menu/TTLRecordStats.h"
#include "Game/Menu/TitleCmn.h"
#include "Game/Sound/Handle.h"
#include "Game/System/UserLog.h"
#include "Eva/EmMath.h"

// The dialog text calls the SDK's out-of-line C-string assign.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG {
namespace Game {
namespace Menu {
// GUESS: names. Record of a player as the search service returns it.
struct RecordPlayerInfo {
    void sub_140723f20(FesRankingAvatar* out) const;
    unsigned char unknown000[0xa8];
    unsigned __int64 id0a8;
    unsigned char unknown0b0[0x48];
    short figure_type0f8;
    unsigned char unknown0fa[0x64];
    unsigned char duel_amount15e;
    unsigned char unknown15f[3];
    unsigned char ttl_rank162;
    unsigned char duel_flag163;
    unsigned char stats164[0x508];
    unsigned char ttl_stats66c[0x88];
    int target_type6f4;
    int unknown6f8;
};
static_assert(offsetof(RecordPlayerInfo, figure_type0f8) == 0xf8, "figure type");
static_assert(offsetof(RecordPlayerInfo, duel_amount15e) == 0x15e, "duel amount");
static_assert(offsetof(RecordPlayerInfo, target_type6f4) == 0x6f4, "record type");

// GUESS: names. Unpacked blocks of the record; the sizes follow the stack
// layout of RecordMain::vf00.
struct RecordStatsData {
    explicit RecordStatsData(const void* packed);  // 0x14071d140
    unsigned char unknown[0x518];
};
struct TTLRecordData {
    explicit TTLRecordData(const void* packed);  // 0x14071ea20
    unsigned char unknown[0x90];
};
struct TTLRecordRank {
    explicit TTLRecordRank(const void* packed);  // 0x14071df40
    unsigned char unknown[8];
};

// GUESS: views of the global menu service (0x1415681d0) and of the figures it
// draws.
struct RecordFigure {
    int sub_14065bb00(int kind);
    void sub_14065be10(int value);
    void sub_14065d690(int motion, float first, float second);
    void sub_14065d790(int first, int second);
};
struct RecordMenuService {
    int sub_1406683f0(int type, int unknown, int chara_id, const Eva::EmVector& position);
    void sub_140668580(int chara_id);
    void sub_140668700();
    void sub_140668790();
    RecordFigure* sub_140668c10(int figure);
    TitleCmn* sub_140668cc0();
    void sub_140668d30();
    void sub_140669280();
    int sub_140669350();
    void sub_1406695e0(int first, int second);
    void sub_140669700(float x, float y, float z);
    void sub_140669800();
    int sub_1402b53c0();  // folded getter
    unsigned char unknown00[0x38];
    __int64 value38;
};
extern RecordMenuService* g_1415681d0;

// GUESS: object at 0x141587e10; three flags are set when the figure appears.
struct RecordFigureState {
    void Start() {
        value94 = 1;
        value98 = 0;
        value9c = 1;
    }
    int sub_140659360();
    unsigned char unknown00[0x94];
    int value94;
    int value98;
    int value9c;
};
extern RecordFigureState* g_141587e10;

struct RecordCharaTable {
    Lobby::LobbyCharaEntry* sub_140279e60();
    void sub_14027a070(Lobby::LobbyCharaEntry* entry);
};
extern RecordCharaTable* g_141568240;

struct RecordEventState {
    int sub_140046ee0();  // folded getter
};
extern RecordEventState* g_1415681f8;

struct RecordHostRequest {
    void sub_140469c70(int player, int value);
};
extern RecordHostRequest* g_14158b350;

// Object returned by sub_1402d6fc0; only slot 13 is used here.
struct RecordNotifier {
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
};
RecordNotifier* sub_1402d6fc0();

extern Common::ScrFade* g_141568230;
void sub_14017ab80(Common::ScrFade* fade, int value);     // folded setter
void sub_14007d760(Common::ScrFade* fade, int value);     // folded setter
int sub_14007d030(OggyBase* self, int mask);              // tests the flags at +0x1b4
int sub_14066d5c0(OggyBase* menu);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_140656490(OggyBase* guide, int index, int first, int second);
void sub_140654910(const RecordPlayerInfo* player, Lobby::LobbyCharaEntry* entry);
int sub_1402aaf50(wchar_t* dst, int count, const char* src, int size);  // UTF-8 to wide
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
int sub_1402b9970();  // installed content level
void sub_1404e94c0(CmnDialog* dialog);  // asks the movie to close
int sub_14061b6d0();
int sub_14061bc40();

// GUESS: names. One dialog of the record screen.
struct RecordDialogEntry {
    int mode;
    const wchar_t* key;
    int buttons;
};
extern const RecordDialogEntry g_record_dialogs_1410c8670[];
extern const int g_record_sounds_1410c8d28[];
extern const int g_menu_event_cues_1410e0b28[];

RecordMain::~RecordMain() {
    SetState(nullptr);
    m_page340 = nullptr;
    ReleaseFigure();
    if (m_status348) {
        delete m_status348;
        m_status348 = nullptr;
    }
    if (m_top350) {
        delete m_top350;
        m_top350 = nullptr;
    }
    if (m_stats358) {
        delete m_stats358;
        m_stats358 = nullptr;
    }
    if (m_tenkaichi360) {
        delete m_tenkaichi360;
        m_tenkaichi360 = nullptr;
    }
    if (m_master368) {
        delete m_master368;
        m_master368 = nullptr;
    }
    if (m_emblem370) {
        delete m_emblem370;
        m_emblem370 = nullptr;
    }
    if (m_ttl_stats380) {
        delete m_ttl_stats380;
        m_ttl_stats380 = nullptr;
    }
    if (m_xvs388) {
        delete m_xvs388;
        m_xvs388 = nullptr;
    }
    if (m_emotion378) {
        delete m_emotion378;
        m_emotion378 = nullptr;
    }
    if (m_duel390) {
        delete m_duel390;
        m_duel390 = nullptr;
    }
    if (m_dialog398) {
        delete m_dialog398;
        m_dialog398 = nullptr;
    }
    if (m_guide3a0) {
        delete m_guide3a0;
        m_guide3a0 = nullptr;
    }
    if (m_favorite3a8) {
        delete m_favorite3a8;
        m_favorite3a8 = nullptr;
    }
    RemoveListener();
    Battle::ReleaseCharacterFiles(&m_files3c8);
    Common::ScrFade* fade = g_141568230;
    sub_14017ab80(fade, m_fade_scene240);
    sub_14007d760(fade, 0);
}

void RecordMain::vf11(Eva::EmDrawContext* ctx) {
    if (m_status348) m_status348->vf11(ctx);
    if (m_top350) m_top350->vf11(ctx);
    if (m_stats358) m_stats358->vf11(ctx);
    if (m_tenkaichi360) m_tenkaichi360->vf11(ctx);
    if (m_master368) m_master368->vf11(ctx);
    if (m_emblem370) m_emblem370->vf11(ctx);
    if (m_ttl_stats380) m_ttl_stats380->vf11(ctx);
    if (m_xvs388) m_xvs388->vf11(ctx);
    if (m_emotion378) m_emotion378->vf11(ctx);
    if (m_duel390) m_duel390->vf11(ctx);
    if (m_dialog398) m_dialog398->vf11(ctx);
    if (m_guide3a0) m_guide3a0->vf11(ctx);
}

// The texts of the favorite dialogs contain the name of the player.
std::wstring RecordMain::GetDialogText(int id) {
    std::wstring key(g_record_dialogs_1410c8670[id].key);
    std::wstring text;
    if (id == kDialogAskAddFavorite || id == kDialogAdded || id == kDialogAskRemoveFavorite) {
        wchar_t buffer[0x100] = {};
        wchar_t name[0x81] = {};
        sub_1402aaf50(name, 0x81, m_favorite3a8->sub_140726a10(1), 0x10);
        sub_1402ab5d0(buffer, 0x100, sub_14066d170(this, key.c_str(), 0, 0), name);
        text = buffer;
    } else {
        text = sub_14066d170(this, key.c_str(), 0, 0);
    }
    return text;
}

void RecordMain::vf06(int is_done) {
    sub_1404e94c0(m_dialog398);
    if (!is_done) {
        if (m_is_favorite200) {
            OpenDialog(kDialogRemoveFailed);
        } else {
            OpenDialog(kDialogAddFailed);
        }
    } else {
        if (m_is_favorite200) {
            OpenDialog(kDialogRemoved);
        } else {
            OpenDialog(kDialogAdded);
        }
        int was_favorite = m_is_favorite200;
        m_is_favorite200 = was_favorite == 0;
        System::UserLog::Send(11, was_favorite ? 6 : 5, 0, 0);
    }
    UpdateButtonGuide();
    RemoveListener();
}

void RecordMain::vf05(const std::vector<SearchSource1ce0>& found) {
    if (m_dialog398 == nullptr) return;
    for (unsigned int i = 0; i < found.size(); ++i) {
        const SearchSource1ce0& entry = found[i];
        if (entry.id == m_target_id250) m_is_favorite200 = 1;
    }
    m_is_favorites_full208 = found.size() >= 50;
    if (!m_has_first_reply20c && IsConnected()) {
        m_has_first_reply20c = 1;
        return;
    }
    sub_1404e94c0(m_dialog398);
    RemoveListener();
}

void RecordMain::vf00(const RecordPlayerInfo* player, int is_found) {
    if (m_dialog398 == nullptr) return;
    if (is_found && LoadFigure(player)) {
        if (!m_value218) {
            m_target_type258 = player->target_type6f4;
            if (!m_value210) {
                SessionLock lock;
                if (g_14158d110->sub_140730f00() && g_14158d110->sub_140730ec0(player->id0a8)) m_value210 = 1;
            }
        }
        m_duel_amount3b0 = player->duel_amount15e;
        m_duel_flag3b4 = player->duel_flag163 != 0;
        m_status348 = new (nullptr, -1, nullptr) RecordStatus(player, m_target_type258);
        m_top350 = new (nullptr, -1, nullptr) RecordTop(player);
        RecordStatsData stats(player->stats164);
        m_stats358 = new (nullptr, -1, nullptr) RecordStats(&stats);
        m_master368 = new (nullptr, -1, nullptr) RecordMaster(&stats);
        if (IsConnected()) m_tenkaichi360 = new (nullptr, -1, nullptr) RecordTenkaichi(&stats, player);
        TTLRecordData ttl_data(player->ttl_stats66c);
        TTLRecordRank ttl_rank(&player->ttl_rank162);
        if (static_cast<unsigned int>(sub_1402b9970()) >= 8) {
            m_ttl_stats380 = new (nullptr, -1, nullptr) TTLRecordStats(&ttl_data, &ttl_rank);
        }
        m_xvs388 = new (nullptr, -1, nullptr) RecordXvs();
        m_duel390 = new (nullptr, -1, nullptr) TTLRecordDuel();
        FesRankingAvatar avatar;
        player->sub_140723f20(&avatar);
        m_account25c.SetAvatar(avatar);
        m_favorite3a8 = new (nullptr, -1, nullptr) SearchSource1ce0();
        m_favorite3a8->sub_140727660(player);
    }
    sub_1405bc290(m_target_type258, m_value210, player);
    if (!m_has_first_reply20c && IsConnected()) {
        m_has_first_reply20c = 1;
        return;
    }
    m_has_first_reply20c = 1;
    sub_1404e94c0(m_dialog398);
    RemoveListener();
}

// Does nothing while the screen closes.
void RecordMain::SetPlayer(const RecordPlayerInfo* player, int is_found) {
    if (m_is_updated3c0) return;
    m_is_updated3c0 = 1;
    m_has_first_reply20c = 1;
    if (m_state2f8 != &RecordMain::StateWaitFailed && m_state2f8 != &RecordMain::StateClose &&
        m_state2f8 != &RecordMain::sub_1405bcd80 && m_state2f8 != &RecordMain::StateWaitClosed && m_state2f8) {
        vf00(player, is_found);
    }
}

void RecordMain::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (m_state2f8) (this->*m_state2f8)();
    if (m_status348) m_status348->vf09(elapsed);
    if (m_top350) m_top350->vf09(elapsed);
    if (m_stats358) m_stats358->vf09(elapsed);
    if (m_tenkaichi360) m_tenkaichi360->vf09(elapsed);
    if (m_master368) m_master368->vf09(elapsed);
    if (m_emblem370) m_emblem370->vf09(elapsed);
    if (m_ttl_stats380) m_ttl_stats380->vf09(elapsed);
    if (m_xvs388) m_xvs388->vf09(elapsed);
    if (m_emotion378) m_emotion378->vf09(elapsed);
    if (m_duel390) m_duel390->vf09(elapsed);
    if (m_dialog398) m_dialog398->vf09(elapsed);
    if (m_guide3a0) m_guide3a0->vf09(elapsed);
    RecordMenuService* service = g_1415681d0;
    if (!service->sub_140669350() || !service->sub_1402b53c0()) return;
    if (!sub_14007d030(this, 0x10)) {
        SetMenuFlagMask(0x10, 1);
        service->sub_140669800();
        g_141587e10->Start();
    }
    if (g_141587e10->sub_140659360()) {
        RecordFigure* figure = g_1415681d0->sub_140668c10(m_figure330);
        if (figure && figure->sub_14065bb00(1) && !figure->sub_14065bb00(2)) figure->sub_14065d790(2, 1);
    }
}

void RecordMain::OpenDialog(int id) {
    m_dialog33c = id;
    std::wstring text = GetDialogText(id);
    if (m_dialog398) {
        delete m_dialog398;
        m_dialog398 = nullptr;
    }
    m_dialog398 = new (nullptr, -1, nullptr) CmnDialog();
    const RecordDialogEntry& entry = g_record_dialogs_1410c8670[id];
    if (!IsConnected() && id == kDialogWait) {
        sub_1404e94c0(m_dialog398);
        m_dialog398->vf12();
    } else {
        m_dialog398->Open(entry.mode, text.c_str(), entry.buttons, nullptr, nullptr, 0, -1, -1);
    }
}

int RecordMain::LoadFigure(const RecordPlayerInfo* player) {
    RecordCharaTable* table = g_141568240;
    m_chara328 = table->sub_140279e60();
    if (m_chara328) {
        sub_140654910(player, m_chara328);
        m_chara328->m_id = 0x1000;
        RecordMenuService* service = g_1415681d0;
        m_figure330 = service->sub_1406683f0(player->figure_type0f8 + 100, 0, 0x1000, Eva::EmMathConst::vW);
        RecordFigure* figure = service->sub_140668c10(m_figure330);
        if (!figure) {
            m_figure330 = -1;
            table->sub_14027a070(m_chara328);
            m_chara328 = nullptr;
            return 0;
        }
        figure->sub_14065be10(0);
        return 1;
    }
    return 0;
}

void RecordMain::ReleaseFigure() {
    if (!sub_14007d030(this, 0x10)) return;
    RecordMenuService* service = g_1415681d0;
    if (m_chara328) {
        g_141568240->sub_14027a070(m_chara328);
        m_chara328 = nullptr;
    }
    service->sub_140668580(0x1000);
    service = g_1415681d0;
    service->sub_140669700(0.0f, 0.0f, 0.0f);
    service->value38 = 0;
    service->sub_140668700();
    service->sub_140668790();
    SetMenuFlagMask(0x10, 0);
    SetMenuFlagMask(8, 1);
}

void RecordMain::ClosePages() {
    if (m_status348) m_status348->sub_1405c2570(1);
    if (m_top350) m_top350->sub_1405c4840();
    if (m_stats358) m_stats358->sub_1405c12c0();
    if (m_tenkaichi360) m_tenkaichi360->sub_1405c3be0();
    if (m_master368) m_master368->sub_1405bfd40();
    if (m_emblem370) m_emblem370->sub_1405b4990();
    if (m_ttl_stats380) m_ttl_stats380->sub_1408ca4d0();
    if (m_xvs388) m_xvs388->sub_1405c6d00();
    if (m_dialog398) sub_1404e94c0(m_dialog398);
    if (m_value1fc) g_1415681d0->sub_140668cc0()->SetTitleEnd();
    sub_140656490(m_guide3a0, 0, 0, 0);
    if (m_is_own1f8 && (m_values338[0] || m_values338[1])) sub_1402d6fc0()->vf13();
}

int RecordMain::IsConnected() {
    SessionLock lock;
    return g_14158d110->sub_140730d10();
}

int RecordMain::ArePagesClosed() {
    if (m_status348 && !m_status348->IsSuspended()) return 0;
    if (m_top350 && !m_top350->IsSuspended()) return 0;
    if (m_stats358 && !m_stats358->IsSuspended()) return 0;
    if (m_tenkaichi360 && !m_tenkaichi360->IsSuspended()) return 0;
    if (m_master368 && !m_master368->IsSuspended()) return 0;
    if (m_emblem370 && !m_emblem370->IsSuspended()) return 0;
    if (m_ttl_stats380 && !m_ttl_stats380->IsSuspended()) return 0;
    if (m_xvs388 && !m_xvs388->IsSuspended()) return 0;
    if (m_dialog398 && !m_dialog398->IsSuspended()) return 0;
    return 1;
}

void RecordMain::OnXvsValue(int first, int second, int third, int fourth, RecordMain* self) {
    if (self && self->m_xvs388) self->m_xvs388->sub_1405c6d70(first, second, third, fourth, 0);
}

void RecordMain::OnFigureMotion(int motion, RecordMain* self) {
    if (self && motion >= 0) {
        RecordFigure* figure = g_1415681d0->sub_140668c10(self->m_figure330);
        if (figure && figure->sub_14065bb00(2)) figure->sub_14065d690(motion, 0.0f, 0.0f);
    }
}

void RecordMain::PlaySound(int kind) {
    static_cast<Sound::Handle*>(m_se_fields.service_handle)
        ->PlayCue(g_menu_event_cues_1410e0b28[g_record_sounds_1410c8d28[kind]], 0, 0, 0, 0);
}

void RecordMain::RemoveListener() {
    SessionLock lock;
    g_14158d110->listeners7ca8.sub_1406b70c0(this);
}

// Selects the button help for the open page and the available choice.
void RecordMain::UpdateButtonGuide() {
    if (!m_guide3a0) return;
    if (m_is_own1f8) {
        if (m_state2f8 == &RecordMain::StateOpenTop3) {
            sub_140656490(m_guide3a0, 0x4b, 0, 0);
        } else if (m_state2f8 == &RecordMain::StateOpenEmblem || m_state2f8 == &RecordMain::sub_1405bd8c0) {
            sub_140656490(m_guide3a0, 0x68, 0, 0);
        } else {
            sub_140656490(m_guide3a0, IsState(&RecordMain::StateOpenXvs) ? 0x4c : 0x20, 0, 0);
        }
        return;
    }
    int first = sub_14061b6d0();
    int second = sub_14061bc40();
    SetCanChoose(1);
    if (m_is_updated3c0) {
        SetCanChoose(0);
        sub_140656490(m_guide3a0, !m_account25c.is_valid ? 0x59 : 0x37, 0, 0);
    } else if (m_choice2f4 == 0) {
        if (!m_is_favorite200) {
            if (first) {
                sub_140656490(m_guide3a0, 0x44, 0, 0);
            } else if (second) {
                sub_140656490(m_guide3a0, 0x47, 0, 0);
            } else {
                SetCanChoose(0);
                sub_140656490(m_guide3a0, 0x49, 0, 0);
            }
        } else if (!m_value204) {
            sub_140656490(m_guide3a0, first ? 0x3e : 0x41, 0, 0);
        } else {
            SetCanChoose(0);
            sub_140656490(m_guide3a0, 0x38, 0, 0);
        }
    } else if (m_choice2f4 == 2) {
        if (!m_is_favorite200) {
            if (first) {
                sub_140656490(m_guide3a0, 0x48, 0, 0);
            } else if (second) {
                sub_140656490(m_guide3a0, 0x48, 0, 0);
            } else {
                SetCanChoose(0);
                sub_140656490(m_guide3a0, 0x4a, 0, 0);
            }
        } else if (!m_value204) {
            sub_140656490(m_guide3a0, 0x42, 0, 0);
        } else {
            SetCanChoose(0);
            sub_140656490(m_guide3a0, 0x3c, 0, 0);
        }
    } else if (m_choice2f4 == 1) {
        if (!m_is_favorite200) {
            sub_140656490(m_guide3a0, 0x45, 0, 0);
        } else if (!m_value204) {
            sub_140656490(m_guide3a0, 0x3f, 0, 0);
        } else {
            SetCanChoose(0);
            sub_140656490(m_guide3a0, 0x39, 0, 0);
        }
    } else if (m_choice2f4 == 3) {
        if (!m_duel390->IsSuspended()) {
            sub_140656490(m_guide3a0, 5, 0, 0);
        } else if (!m_is_favorite200) {
            sub_140656490(m_guide3a0, 0x46, 0, 0);
        } else if (!m_value204) {
            sub_140656490(m_guide3a0, 0x40, 0, 0);
        } else {
            SetCanChoose(0);
            sub_140656490(m_guide3a0, 0x3a, 0, 0);
        }
    } else if (!m_is_favorite200) {
        if (first) {
            sub_140656490(m_guide3a0, 0x43, 0, 0);
        } else if (second) {
            sub_140656490(m_guide3a0, 0x43, 0, 0);
        } else {
            SetCanChoose(0);
            sub_140656490(m_guide3a0, 0x20, 0, 0);
        }
    } else if (!m_value204) {
        sub_140656490(m_guide3a0, 0x3d, 0, 0);
    } else {
        SetCanChoose(0);
        sub_140656490(m_guide3a0, 0x37, 0, 0);
    }
}

void RecordMain::StateRefused() {
    if (m_dialog398 && m_dialog398->IsSuspended()) SetState(m_state318);
}

void RecordMain::StateDuel() {
    if (sub_1405bba70() == kInputClose) m_duel390->RaisePopupSlot13();
    if (!m_duel390->IsSuspended()) return;
    int result = m_duel390->GetResult();
    switch (result) {
    case TTLRecordDuel::kResultSecond:
        m_choice2f4 = 4;
        break;
    case TTLRecordDuel::kResultFirst:
        m_choice2f4 = 3;
        break;
    }
    switch (result) {
    case TTLRecordDuel::kResultFirstRefused:
    case TTLRecordDuel::kResultSecondRefused:
    case TTLRecordDuel::kResultCancelled:
        UpdateButtonGuide();
        break;
    }
    switch (result) {
    case TTLRecordDuel::kResultFirst:
    case TTLRecordDuel::kResultSecond:
        SetState(&RecordMain::StateChoose);
        break;
    case TTLRecordDuel::kResultFirstRefused:
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    case TTLRecordDuel::kResultSecondRefused:
        OpenDialog(kDialogDuelRefused);
        SetState(&RecordMain::StateRefused);
        break;
    case TTLRecordDuel::kResultCancelled:
        SetState(m_state318);
        break;
    }
}

void RecordMain::StateOpenDuel() {
    if (!m_duel390 || !m_duel390->IsReady()) return;
    m_duel390->Open(m_duel_amount3b0, m_duel_flag3b8 && m_duel_flag3b4);
    UpdateButtonGuide();
    SetState(&RecordMain::StateDuel);
}

void RecordMain::StateWaitClosed() {
    if (!g_141568230->IsFadeInFinished()) return;
    SetMenuFlagMask(4, 0);
    SetMenuFlagMask(1, 1);
    m_choice2f4 = 5;
    m_target_id250 = 0;
    m_value3bc = -1;
    SetState(nullptr);
    m_is_updated3c0 = 0;
}

void RecordMain::StateClose() {
    ClosePages();
    Common::ScrFade* fade = g_141568230;
    sub_14017ab80(fade, 0);
    Common::ScrFade::Color color;
    color.rgba = 0xff000000;
    fade->SetColor(color);
    fade->SetDuration(Common::GetNominalFrameRate() * 0.5f);
    fade->StartFadeOut();
    sub_14007d760(fade, 1);
    SetState(&RecordMain::sub_1405bcd80);
}

void RecordMain::StateFinishChoice() {
    SetMenuFlagMask(4, 1);
    SetMenuFlagMask(1, 1);
    SetState(nullptr);
}

void RecordMain::StateChoose() {
    ClosePages();
    Common::ScrFade* fade = g_141568230;
    sub_14017ab80(fade, 0);
    Common::ScrFade::Color color;
    color.rgba = 0xff000000;
    fade->SetColor(color);
    fade->SetDuration(Common::GetNominalFrameRate() * 0.5f);
    fade->StartFadeOut();
    sub_14007d760(fade, 1);
    SetState(&RecordMain::StateWaitChosen);
}

void RecordMain::StateWaitChosen() {
    if (!ArePagesClosed()) return;
    Common::ScrFade* fade = g_141568230;
    if (!fade->IsFadeOutFinished()) return;
    if (sub_14066d5c0(this)) {
        ReleaseFigure();
        return;
    }
    fade->SetDuration(Common::GetNominalFrameRate() * 0.2f);
    fade->StartFadeIn();
    sub_14007d760(fade, 1);
    SetState(&RecordMain::StateFinishChoice);
}

void RecordMain::StateWaitFailed() {
    if (m_dialog398->IsSuspended()) SetState(&RecordMain::StateClose);
}

void RecordMain::StateOpenEmblem() {
    m_page340 = m_emblem370;
    m_emblem370->sub_1405b49a0();
    UpdateButtonGuide();
    SetState(&RecordMain::sub_1405bd440);
}

// Both return to the given step after the dialog.
inline void RecordMain::AskAddFavorite(State page) {
    if (m_is_favorites_full208) {
        OpenDialog(kDialogFavoritesFull);
        SetState(&RecordMain::StateWaitDialog);
    } else {
        OpenDialog(kDialogAskAddFavorite);
        SetState(&RecordMain::StateAskFavorite);
    }
    m_state308 = page;
}

inline void RecordMain::AskRemoveFavorite(State page) {
    OpenDialog(kDialogAskRemoveFavorite);
    SetState(&RecordMain::StateAskFavorite);
    m_state308 = page;
}

int RecordMain::AddFavorite(SearchSource1ce0 favorite) {
    SessionLock lock;
    if (!g_14158d110->sub_140731200(&favorite)) return 0;
    g_14158d110->listeners7ca8.sub_1406b52f0(this);
    return 1;
}

int RecordMain::RemoveFavorite(SearchSource1ce0 favorite) {
    SessionLock lock;
    if (!g_14158d110->sub_140732970(favorite.id)) return 0;
    g_14158d110->listeners7ca8.sub_1406b52f0(this);
    return 1;
}

int RecordMain::ToggleFavorite(SearchSource1ce0 favorite, int is_favorite) {
    return is_favorite ? RemoveFavorite(favorite) : AddFavorite(favorite);
}

void RecordMain::StateAskFavorite() {
    if (!m_dialog398 || !m_dialog398->IsSuspended()) return;
    if (m_dialog398->GetMenuFlag2()) {
        OpenDialog(ToggleFavorite(*m_favorite3a8, m_is_favorite200) ? kDialogWait : kDialogRequestFailed);
        SetState(&RecordMain::StateWaitDialog);
    } else {
        SetState(m_state308);
    }
}

void RecordMain::StateWaitDialog() {
    if (m_dialog398 && m_dialog398->IsSuspended()) SetState(m_state308);
}

void RecordMain::StateOpen() {
    if (!m_guide3a0) {
        m_guide3a0 = new (nullptr, -1, nullptr) ButtonGuide();
        RecordMenuService* service = g_1415681d0;
        service->sub_140669280();
        service->sub_140668d30();
        service->sub_1406695e0(1, 1);
        service->value38 = 5;
        service->sub_140669700(0.0f, 0.0f, 0.0f);
        SetMenuFlagMask(0x10, 0);
        SetMenuFlagMask(8, 0);
    }
    RecordMenuService* service = g_1415681d0;
    Common::ScrFade* fade = g_141568230;
    if (!fade->IsFadeOutFinished() || !service->sub_140669350()) return;
    fade->SetDuration(Common::GetNominalFrameRate() * 0.2f);
    fade->StartFadeIn();
    sub_14007d760(fade, 1);
    g_1415681d0->sub_140668cc0()->SetValueAndTitle(15, 0xa7);
    if (m_is_own1f8) {
        SetState(&RecordMain::sub_1405be430);
    } else if (g_1415681f8->sub_140046ee0() == 0x14) {
        SetState(&RecordMain::StateRequestFromHost);
    } else {
        SetState(&RecordMain::StateRequest);
    }
}

void RecordMain::StateLoad() {
    if (OggyBaseSe::vf07() && Battle::AreCharacterFilesReady(&m_files3c8) && g_141568230->IsFadeOutFinished()) {
        SetState(&RecordMain::StateOpen);
    }
}

int RecordMain::RequestRecord() {
    SessionLock lock;
    if (!g_14158d110->sub_140732550(m_target_id250)) return 0;
    g_14158d110->listeners7ca8.sub_1406b52f0(this);
    return 1;
}

int RecordMain::RequestFavorites() {
    SessionLock lock;
    if (!g_14158d110->sub_140731a30()) return 0;
    g_14158d110->listeners7ca8.sub_1406b52f0(this);
    return 1;
}

void RecordMain::StateRequest() {
    if (!RequestRecord() || (IsConnected() && !RequestFavorites())) {
        OpenDialog(kDialogRequestFailed);
        SetState(&RecordMain::StateWaitFailed);
    } else {
        m_has_first_reply20c = 0;
        OpenDialog(kDialogLoading);
        SetState(&RecordMain::StateWaitRecord);
    }
}

void RecordMain::StateRequestFromHost() {
    if (m_value3bc == -1) return;
    if (m_has_first_reply20c) {
        OpenDialog(kDialogNoRecord);
        SetState(&RecordMain::StateWaitFailed);
    } else {
        if (g_14158b350) g_14158b350->sub_140469c70(m_value3bc, 1);
        OpenDialog(kDialogLoading);
        SetState(&RecordMain::StateWaitRecord);
    }
}

void RecordMain::StateWaitRecord() {
    if (!m_has_first_reply20c) {
        if (!m_dialog398 || !m_dialog398->IsSuspended() || m_dialog398->GetMenuFlag2()) return;
        RemoveListener();
        SetState(&RecordMain::StateClose);
    } else {
        if (m_dialog398 && !m_dialog398->IsSuspended()) return;
        if (!g_1415681d0->sub_140668c10(m_figure330)) {
            RemoveListener();
            OpenDialog(kDialogNoRecord);
            SetState(&RecordMain::StateWaitFailed);
        } else {
            UpdateButtonGuide();
            SetState(&RecordMain::StateOpenTop);
        }
    }
}

void RecordMain::StateTtlStats2() {
    if (m_ttl_stats380->IsSuspended() || !m_ttl_stats380->sub_1408ca4c0()) return;
    switch (sub_1405bba70()) {
    case kInputNext:
        m_ttl_stats380->sub_1408ca4d0();
        if (m_is_own1f8) {
            SetState(&RecordMain::StateOpenTop3);
        } else {
            SetState(&RecordMain::StateOpenTop);
        }
        break;
    case kInputPrevious:
        SetState(&RecordMain::StateOpenTtlStats);
        break;
    case kInputClose:
        SetState(&RecordMain::StateClose);
        break;
    case kInputChoose:
        SetState(&RecordMain::StateChoose);
        break;
    case kInputProfile:
        m_state318 = m_state2f8;
        SetState(&RecordMain::sub_1405bdfc0);
        break;
    case kInputAddFavorite:
        AskAddFavorite(m_state2f8);
        break;
    case kInputRemoveFavorite:
        AskRemoveFavorite(m_state2f8);
        break;
    case kInputRefused:
        m_state318 = m_state2f8;
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    }
}

void RecordMain::StateOpenTtlStats2() {
    if (m_page340 != m_ttl_stats380) {
        if (m_page340 && !m_page340->IsSuspended()) return;
        m_page340 = m_ttl_stats380;
    }
    m_ttl_stats380->sub_1408ca4e0(1);
    g_1415681d0->sub_140668cc0()->SetTitle(0x7a);
    SetState(&RecordMain::StateTtlStats2);
}

void RecordMain::StateTenkaichi() {
    if (m_tenkaichi360->IsSuspended() || !m_tenkaichi360->IsInputEnabled()) return;
    switch (sub_1405bba70()) {
    case kInputNext:
        SetState(&RecordMain::StateOpenMaster);
        m_tenkaichi360->sub_1405c3be0();
        return;
    case kInputPrevious:
        SetState(&RecordMain::StateOpenStats2);
        m_tenkaichi360->sub_1405c3be0();
        break;
    case kInputClose:
        SetState(&RecordMain::StateClose);
        break;
    case kInputChoose:
        SetState(&RecordMain::StateChoose);
        break;
    case kInputProfile:
        m_state318 = m_state2f8;
        SetState(&RecordMain::sub_1405bdfc0);
        break;
    case kInputAddFavorite:
        AskAddFavorite(m_state2f8);
        break;
    case kInputRemoveFavorite:
        AskRemoveFavorite(m_state2f8);
        break;
    case kInputRefused:
        m_state318 = m_state2f8;
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    }
}

void RecordMain::StateOpenTenkaichi() {
    if (m_page340 && !m_page340->IsSuspended()) return;
    m_page340 = m_tenkaichi360;
    m_tenkaichi360->sub_1405c3c20();
    g_1415681d0->sub_140668cc0()->SetTitle(0x31);
    SetState(&RecordMain::StateTenkaichi);
}

void RecordMain::StateMaster() {
    if (m_master368->IsSuspended() || !m_master368->IsInputEnabled()) return;
    switch (sub_1405bba70()) {
    case kInputNext:
        if (m_ttl_stats380) {
            SetState(&RecordMain::StateOpenTtlStats);
            m_master368->sub_1405bfd40();
            return;
        }
        if (m_is_own1f8) {
            SetState(&RecordMain::StateOpenTop3);
        } else {
            SetState(&RecordMain::StateOpenTop);
        }
        m_master368->sub_1405bfd40();
        return;
    case kInputPrevious:
        if (m_tenkaichi360) {
            SetState(&RecordMain::StateOpenTenkaichi);
        } else {
            SetState(&RecordMain::StateOpenStats2);
        }
        m_master368->sub_1405bfd40();
        break;
    case kInputClose:
        SetState(&RecordMain::StateClose);
        break;
    case kInputChoose:
        SetState(&RecordMain::StateChoose);
        break;
    case kInputProfile:
        m_state318 = m_state2f8;
        SetState(&RecordMain::sub_1405bdfc0);
        break;
    case kInputAddFavorite:
        AskAddFavorite(m_state2f8);
        break;
    case kInputRemoveFavorite:
        AskRemoveFavorite(m_state2f8);
        break;
    case kInputRefused:
        m_state318 = m_state2f8;
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    }
}

void RecordMain::StateOpenMaster() {
    if (m_page340 && !m_page340->IsSuspended()) return;
    m_page340 = m_master368;
    m_master368->sub_1405bfd70();
    g_1415681d0->sub_140668cc0()->SetTitle(0x32);
    SetState(&RecordMain::StateMaster);
}

void RecordMain::StateStats() {
    if (m_stats358->IsSuspended() || !m_stats358->sub_14057b640()) return;
    switch (sub_1405bba70()) {
    case kInputNext:
        if (m_is_own1f8) {
            m_stats358->sub_1405c12c0();
            SetState(&RecordMain::StateOpenXvs);
        } else {
            SetState(&RecordMain::StateOpenStats2);
        }
        break;
    case kInputPrevious:
        m_stats358->sub_1405c12c0();
        SetState(&RecordMain::StateOpenTop3);
        break;
    case kInputClose:
        SetState(&RecordMain::StateClose);
        break;
    case kInputChoose:
        SetState(&RecordMain::StateChoose);
        break;
    case kInputProfile:
        m_state318 = m_state2f8;
        SetState(&RecordMain::sub_1405bdfc0);
        break;
    case kInputAddFavorite:
        AskAddFavorite(m_state2f8);
        break;
    case kInputRemoveFavorite:
        AskRemoveFavorite(m_state2f8);
        break;
    case kInputRefused:
        m_state318 = m_state2f8;
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    }
}

void RecordMain::StateOpenStats() {
    if (m_page340 != m_stats358) {
        if (m_page340 && !m_page340->IsSuspended()) return;
        m_page340 = m_stats358;
    }
    m_stats358->sub_1405c12d0(0);
    g_1415681d0->sub_140668cc0()->SetTitle(0x2e);
    SetState(&RecordMain::StateStats);
}

void RecordMain::StateTtlStats() {
    if (m_ttl_stats380->IsSuspended() || !m_ttl_stats380->sub_1408ca4c0()) return;
    switch (sub_1405bba70()) {
    case kInputNext:
        SetState(&RecordMain::StateOpenTtlStats2);
        break;
    case kInputPrevious:
        m_ttl_stats380->sub_1408ca4d0();
        SetState(&RecordMain::StateOpenMaster);
        break;
    case kInputClose:
        SetState(&RecordMain::StateClose);
        break;
    case kInputChoose:
        SetState(&RecordMain::StateChoose);
        break;
    case kInputProfile:
        m_state318 = m_state2f8;
        SetState(&RecordMain::sub_1405bdfc0);
        break;
    case kInputAddFavorite:
        AskAddFavorite(m_state2f8);
        break;
    case kInputRemoveFavorite:
        AskRemoveFavorite(m_state2f8);
        break;
    case kInputRefused:
        m_state318 = m_state2f8;
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    }
}

void RecordMain::StateOpenTtlStats() {
    if (m_page340 != m_ttl_stats380) {
        if (m_page340 && !m_page340->IsSuspended()) return;
        m_page340 = m_ttl_stats380;
    }
    m_ttl_stats380->sub_1408ca4e0(0);
    g_1415681d0->sub_140668cc0()->SetTitle(0x79);
    SetState(&RecordMain::StateTtlStats);
}

void RecordMain::StateStats2() {
    if (m_stats358->IsSuspended() || !m_stats358->sub_14057b640()) return;
    switch (sub_1405bba70()) {
    case kInputNext:
        m_stats358->sub_1405c12c0();
        if (m_tenkaichi360) {
            SetState(&RecordMain::StateOpenTenkaichi);
        } else {
            SetState(&RecordMain::StateOpenMaster);
        }
        break;
    case kInputPrevious:
        if (m_is_own1f8) {
            m_stats358->sub_1405c12c0();
            SetState(&RecordMain::StateOpenXvs);
        } else {
            SetState(&RecordMain::StateOpenStats);
        }
        break;
    case kInputClose:
        SetState(&RecordMain::StateClose);
        break;
    case kInputChoose:
        SetState(&RecordMain::StateChoose);
        break;
    case kInputProfile:
        m_state318 = m_state2f8;
        SetState(&RecordMain::sub_1405bdfc0);
        break;
    case kInputAddFavorite:
        AskAddFavorite(m_state2f8);
        break;
    case kInputRemoveFavorite:
        AskRemoveFavorite(m_state2f8);
        break;
    case kInputRefused:
        m_state318 = m_state2f8;
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    }
}

void RecordMain::StateOpenStats2() {
    if (m_page340 != m_stats358) {
        if (m_page340 && !m_page340->IsSuspended()) return;
        m_page340 = m_stats358;
    }
    m_stats358->sub_1405c12d0(1);
    g_1415681d0->sub_140668cc0()->SetTitle(0x30);
    SetState(&RecordMain::StateStats2);
}

void RecordMain::StateTop() {
    if (m_top350->IsSuspended() || !m_top350->sub_140508790()) return;
    switch (sub_1405bba70()) {
    case kInputNext:
        SetState(&RecordMain::StateOpenTop2);
        break;
    case kInputPrevious:
        m_top350->sub_1405c4840();
        if (m_ttl_stats380) {
            SetState(&RecordMain::StateOpenTtlStats2);
        } else {
            SetState(&RecordMain::StateOpenMaster);
        }
        break;
    case kInputClose:
        SetState(&RecordMain::StateClose);
        break;
    case kInputChoose:
        SetState(&RecordMain::StateChoose);
        break;
    case kInputProfile:
        m_state318 = m_state2f8;
        SetState(&RecordMain::sub_1405bdfc0);
        break;
    case kInputAddFavorite:
        AskAddFavorite(m_state2f8);
        break;
    case kInputRemoveFavorite:
        AskRemoveFavorite(m_state2f8);
        break;
    case kInputRefused:
        m_state318 = m_state2f8;
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    }
}

void RecordMain::StateOpenTop() {
    if (m_page340 != m_top350) {
        if (m_page340 && !m_page340->IsSuspended()) return;
        m_page340 = m_top350;
    }
    if (m_status348) m_status348->sub_1405c25a0();
    m_top350->sub_1405c4890(0);
    g_1415681d0->sub_140668cc0()->SetTitle(0x2b);
    SetState(&RecordMain::StateTop);
}

void RecordMain::StateTop3() {
    if (m_top350->IsSuspended() || !m_top350->sub_140508790()) return;
    switch (sub_1405bba70()) {
    case kInputNext:
        SetState(&RecordMain::StateOpenStats);
        m_top350->sub_1405c4840();
        if (m_emblem370) UpdateButtonGuide();
        return;
    case kInputPrevious:
        if (m_is_own1f8) {
            if (m_ttl_stats380) {
                SetState(&RecordMain::StateOpenTtlStats2);
                m_top350->sub_1405c4840();
                if (m_emblem370) UpdateButtonGuide();
                return;
            } else {
                SetState(&RecordMain::StateOpenMaster);
                m_top350->sub_1405c4840();
                if (m_emblem370) UpdateButtonGuide();
            }
            break;
        } else {
            SetState(&RecordMain::StateOpenTop2);
        }
        break;
    case kInputEmblem:
        if (m_emblem370) SetState(&RecordMain::StateOpenEmblem);
        break;
    case kInputClose:
        SetState(&RecordMain::StateClose);
        break;
    case kInputChoose:
        SetState(&RecordMain::StateChoose);
        break;
    case kInputProfile:
        m_state318 = m_state2f8;
        SetState(&RecordMain::sub_1405bdfc0);
        break;
    case kInputAddFavorite:
        AskAddFavorite(m_state2f8);
        break;
    case kInputRemoveFavorite:
        AskRemoveFavorite(m_state2f8);
        break;
    case kInputRefused:
        m_state318 = m_state2f8;
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    }
}

void RecordMain::StateOpenTop3() {
    if (m_page340 != m_top350) {
        if (m_page340 && !m_page340->IsSuspended()) return;
        m_page340 = m_top350;
    }
    if (m_status348) m_status348->sub_1405c25a0();
    if (m_is_own1f8) {
        if (!m_top350->sub_14057b640()) m_top350->sub_1405c4890(2);
    } else {
        m_top350->sub_1405c4890(2);
    }
    g_1415681d0->sub_140668cc0()->SetTitle(0x2d);
    if (m_emblem370) UpdateButtonGuide();
    SetState(&RecordMain::StateTop3);
}

void RecordMain::StateTop2() {
    if (m_top350->IsSuspended() || !m_top350->sub_140508790()) return;
    switch (sub_1405bba70()) {
    case kInputNext:
        SetState(&RecordMain::StateOpenTop3);
        break;
    case kInputPrevious:
        SetState(&RecordMain::StateOpenTop);
        break;
    case kInputClose:
        SetState(&RecordMain::StateClose);
        break;
    case kInputChoose:
        SetState(&RecordMain::StateChoose);
        break;
    case kInputProfile:
        m_state318 = m_state2f8;
        SetState(&RecordMain::sub_1405bdfc0);
        break;
    case kInputAddFavorite:
        AskAddFavorite(m_state2f8);
        break;
    case kInputRemoveFavorite:
        AskRemoveFavorite(m_state2f8);
        break;
    case kInputRefused:
        m_state318 = m_state2f8;
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    }
}

void RecordMain::StateOpenTop2() {
    if (m_page340 != m_top350) return;
    m_top350->sub_1405c4890(1);
    g_1415681d0->sub_140668cc0()->SetTitle(0x2c);
    SetState(&RecordMain::StateTop2);
}

void RecordMain::StateXvs() {
    if (m_xvs388->IsSuspended()) return;
    switch (sub_1405bba70()) {
    case kInputNext:
        m_xvs388->sub_1405c6d00();
        SetState(&RecordMain::StateOpenStats2);
        UpdateButtonGuide();
        return;
    case kInputPrevious:
        m_xvs388->sub_1405c6d00();
        SetState(&RecordMain::StateOpenStats);
        UpdateButtonGuide();
        break;
    case kInputClose:
        SetState(&RecordMain::StateClose);
        break;
    case kInputChoose:
        SetState(&RecordMain::StateChoose);
        break;
    case kInputProfile:
        m_state318 = m_state2f8;
        SetState(&RecordMain::sub_1405bdfc0);
        break;
    case kInputAddFavorite:
        AskAddFavorite(m_state2f8);
        break;
    case kInputRemoveFavorite:
        AskRemoveFavorite(m_state2f8);
        break;
    case kInputEmotion:
        if (m_emotion378) SetState(&RecordMain::sub_1405bd8c0);
        break;
    case kInputRefused:
        m_state318 = m_state2f8;
        OpenDialog(kDialogRefused);
        SetState(&RecordMain::StateRefused);
        break;
    }
}

void RecordMain::StateOpenXvs() {
    if (m_page340 && !m_page340->IsSuspended()) return;
    m_page340 = m_xvs388;
    m_xvs388->sub_1405c6d20();
    g_1415681d0->sub_140668cc0()->SetTitle(0x2f);
    if (m_emotion378) UpdateButtonGuide();
    SetState(&RecordMain::StateXvs);
}
}
}
}
