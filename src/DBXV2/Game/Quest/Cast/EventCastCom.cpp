// RTTI EventCastCom: the game-controlled mob cast.
#include "Game/Quest/Cast/EventCastCom.h"

#include "XG/Heap.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "Game/Quest/Cast/CastViews.h"

void xv2p_DprintfPatched2(const char* format, ...);

// GUESS: the highest fighter level (nt_save_flags_and_unlocks_140856EE0).
int sub_140856ee0();
// GUESS: resolves a random pick to its character and costume.
void sub_1404c13d0(int pick, int* chara, int* costume);

namespace XG {
namespace Game {
namespace Quest {

// GUESS: costume setter of a mob spec (sub_14017ab20).
void sub_14017ab20(EventMobSpec* spec, int costume);

int sub_140815f00();                        // number of quest characters that are not avatars
int sub_1408141f0(int seed, int area);      // random pick
int sub_140816af0(int progress);            // progress to partner index, or -1
int sub_140816ab0(int index, int area);     // partner character, or -1
int sub_140816b90(int progress, int area);  // partner costume
int sub_140818370();

namespace Cast {

// The special character codes of the quest data. Each test compares the code
// with one entry of the same name table (sub_14080a9c0).
int sub_14080ab00(const char* code);  // entry 0
int sub_14080a960(const char* code);  // entry 1
int sub_14080aac0(const char* code);  // entry 2
int sub_14080aa60(const char* code);  // entry 3: HUM
int sub_14080a9a0(const char* code);  // entry 5
int sub_14080a980(const char* code);  // entry 6
int sub_14080aa80(const char* code);  // entry 7
int sub_14080ab20(const char* code);  // entry 8
int sub_14080ab50(const char* code);  // entry 9
int sub_14080aaa0(const char* code);  // entry 10

// The battle settings' player setups (+0x64 of the selection).
struct CastSelect {
    unsigned char m_unknown00[0x64];
    CastSetup m_setups64[14];
};
struct CastSettings {
    unsigned char m_unknown00[0x10];
    CastSelect m_select10;
};
extern CastSettings* g_14157f2b8;

namespace {
inline int ClampType(int type) {
    type = type > 0 ? type : 0;
    return type < 0xc7 ? type : 0xc7;
}
}  // namespace

EventCastCom::EventCastCom() {}

// Inline: the deleting destructor expands it.
inline EventCastCom::~EventCastCom() {}

void EventCastCom::vf01() {
    if (m_flags2fc.b26) {
        CastList* casts = g_1415681b8->m_casts960;
        if (casts != nullptr) {
            EventCast* host = casts->GetHost();
            if (host != nullptr) {
                int costume = host->m_spec40.GetCostume();
                int chara = host->m_spec40.GetChara();
                m_spec40.SetChara(chara, costume);
                m_spec40.SetQuestChara(host->m_spec40.GetQuestCharaId() + 100);
                sub_14017ab20(&m_spec40, host->m_spec40.GetValue14());
                m_spec40.SetType(ClampType(host->m_spec40.GetType()));
                m_lifeMax314 = host->m_lifeMax314;
                float ki = host->m_value31c > 0.0f ? host->m_value31c : 0.0f;
                m_value31c = ki < g_141112edc ? ki : g_141112edc;
                SetLife318(host->m_value318);
                m_life308 = host->m_lifeMax314;
                m_value310 = host->m_value31c;
                m_value30c = host->m_value318;
                CopySkills(host);
            }
        }
    }
    EventCast::vf01();
}

void EventCastCom::vf115(const CastData* data, EventMobSpec* spec) {
    m_state354 = 0;
    m_state358 = 1;
}

void EventCastCom::vf02(void* party) {
    if (m_spec40.HasChara()) {
        return;
    }
    if (sub_14080ab00(m_spec40.GetCode())) {
        CastQuestSystem* quest = g_1415681b8;
        if (quest != nullptr) {
            int seed = quest->m_seed_ac;
            int area = 0;
            if (m_data38 != nullptr) {
                area = m_data38->m_value0c;
            }
            if (area == 0) {
                area = quest->GetArea();
            }
            int pick = sub_1408141f0(seed, area);
            int chara = -1;
            int costume = -1;
            sub_1404c13d0(pick, &chara, &costume);
            m_spec40.SetChara(chara, costume);
            m_value364 = pick;
            if (quest->m_casts960 != nullptr) {
                EventCast* host = quest->m_casts960->GetHost();
                if (host != nullptr) {
                    m_spec40.SetType(ClampType(host->m_spec40.GetType()));
                }
            }
            m_flags2fc.b30 = 1;
        }
    } else if (sub_14080a960(m_spec40.GetCode())) {
        int index = m_spec40.GetCostume();
        if (index >= 0) {
            if (index < sub_140815f00()) {
                xv2p_DprintfPatched2("Warning! UseHelpAvatarIndex!");
            }
            SetQuestCharaIndex(index, 1);
            AddAttach(4);
            m_flags2fc.b25 = 1;
        }
    } else if (sub_14080aae0(m_spec40.GetCode())) {
        int id = m_spec40.GetCostume();
        if (id >= 0) {
            SetQuestCharaId(id, 1);
            AddAttach(4);
            m_flags2fc.b25 = 1;
        }
        m_value39c = 1;
    } else if (sub_14080aac0(m_spec40.GetCode())) {
        SetupRival();
    } else if (sub_14080aaa0(m_spec40.GetCode())) {
        SetupAlly();
    } else if (sub_14080a9a0(m_spec40.GetCode())) {
        m_flags2fc.b26 = 1;
    } else if (sub_14080a980(m_spec40.GetCode())) {
        int index = m_spec40.GetCostume();
        if (index >= 0) {
            if (index < sub_140815f00()) {
                xv2p_DprintfPatched2("Warning! UseHelpAvaterIndex!");
            }
            SetQuestCharaIndex(index, 0);
            m_flags2fc.b27 = 1;
        }
    } else if (sub_14080aa80(m_spec40.GetCode())) {
        CastQuestSystem* quest = g_1415681b8;
        int index = quest->FindPartner(m_spec40.GetCostume());
        if (index >= 0) {
            SetQuestCharaIndex(index + 9, 0);
            m_flags2fc.b29 = 1;
        }
    } else if (sub_14080aa60(m_spec40.GetCode())) {
        if (m_state358 != 0) {
            if (m_kind2dc != 1) {
                xv2p_DprintfPatched2("Unexpected [HUM] : TeamType Only Friend! CastID[%d]", GetPlayerIndex());
            }
            if (GetTeam() >= 0) {
                CastSelect* select = &g_14157f2b8->m_select10;
                CastSetup* setup = &select->m_setups64[GetTeam()];
                if (setup->m_chara00 >= 0) {
                    m_spec40.SetChara(setup->m_chara00, setup->m_costume04);
                    m_spec40.SetType(ClampType(setup->m_type20));
                } else {
                    m_flags2f8.b5 = 0;
                }
            } else {
                xv2p_DprintfPatched2("Unexpected [HUM] : CastID:%d LinkID:%d", GetPlayerIndex(), GetTeam());
            }
        }
    } else if (sub_14080ab20(m_spec40.GetCode())) {
        SetQuestCharaIndex(8, 0);
        m_flags2fc.b28 = 1;
        m_level2f4 |= 4;
        m_value368 = 300;
    } else if (sub_14080ab50(m_spec40.GetCode())) {
        SetQuestCharaIndex(7, 0);
        m_flags2fc.b28 = 1;
    } else {
        xv2p_DprintfPatched2("Unexpected Code [%s]", m_spec40.GetCode());
    }
}

void EventCastCom::vf116(CastSetup* setup) {
    if (setup == nullptr) {
        return;
    }
    int own = m_flags2fc.b27;
    if (m_flags2fc.b28) {
        own = 1;
    }
    if (m_flags2fc.b30 || own) {
        setup->m_type20 = m_spec40.GetType();
    }
}

void EventCastCom::SetupRival() {
    CastSession* session = g_141568310->GetSession();
    int progress;
    if (session != nullptr) {
        progress = session->GetProgress();
        if (progress >= 40) {
            return;
        }
    } else {
        progress = -1;
    }
    CastQuestSystem* quest = g_1415681b8;
    int leader = quest->m_flow930->GetLeader();
    Lobby::LobbyCharaEntry entry;
    g_141568240->Get(&entry, leader);
    int area = quest->GetArea();
    int index = sub_140816af0(progress);
    if (index >= 0) {
        int chara = sub_140816ab0(index, area);
        if (chara != -1) {
            int costume = sub_140816b90(progress, quest->GetArea());
            if (progress == 16 && chara == sub_140290000("BUL")) {
                costume = sub_140816b90(15, quest->GetArea());
            }
            m_spec40.SetChara(chara, costume);
            unsigned short type = static_cast<unsigned short>(entry.m_block74.m_unknown74);
            int level = type > 1 ? type : 1;
            unsigned int range = quest->GetKind() == 3 ? 11 : 5;
            level += quest->GetRandom(50) % range;
            level = level < sub_140856ee0() ? level : sub_140856ee0();
            m_spec40.SetType(ClampType(level));
            if (sub_140818370()) {
                AddAttach(3);
            }
            m_flags2fc.b24 = 1;
        }
    }
}

void EventCastCom::SetupAlly() {
    CastSession* session = g_141568310->GetSession();
    int progress;
    if (session != nullptr) {
        progress = session->GetProgress();
        if (progress >= 40) {
            return;
        }
    } else {
        progress = -1;
    }
    CastQuestSystem* quest = g_1415681b8;
    int leader = quest->m_flow930->GetLeader();
    Lobby::LobbyCharaEntry entry;
    g_141568240->Get(&entry, leader);
    int area = quest->GetArea();
    int index = sub_140816af0(progress);
    if (index >= 0) {
        int chara = sub_140816ab0(index, area);
        if (chara != -1) {
            int costume = sub_140816b90(progress, quest->GetArea());
            if (progress == 16 && chara == sub_140290000("BUL")) {
                costume = sub_140816b90(15, quest->GetArea());
            }
            m_spec40.SetChara(chara, costume);
            unsigned short type = static_cast<unsigned short>(entry.m_block74.m_unknown74);
            int level = type > 1 ? type : 1;
            unsigned int range = quest->GetKind() == 3 ? 11 : 5;
            level += quest->GetRandom(50) % range;
            level = level < sub_140856ee0() ? level : sub_140856ee0();
            m_spec40.SetType(ClampType(level));
            m_flags2fc.b31 = 1;
        }
    }
}

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
