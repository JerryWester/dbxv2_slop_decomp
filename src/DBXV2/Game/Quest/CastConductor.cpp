#include "Game/Quest/CastConductor.h"

#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Quest/Cast/CastViews.h"
#include "Game/Quest/QuestPlayerInfomation.h"
#include "Job/Functor.h"

namespace XG {
namespace Job {
inline Helper::~Helper() { Clear(); }
}  // namespace Job

namespace Game {
namespace Quest {

using Cast::EventCast;

namespace Cast {
int sub_14080ab20(const char* code);  // entry 8
int sub_14080ab50(const char* code);  // entry 9
}  // namespace Cast

int IsDialogOnline();  // 0x140819690

// GUESS: the object at +0x308. It stands in for the enemies while the quest
// is played online. No RTTI; its functions are not written yet.
class CastEnemyMaster {
public:
    ~CastEnemyMaster();              // 0x1407dbd70
    void sub_1407dc0a0();
    void sub_1407dc140();
    void sub_1407dc180();
    void sub_1407dc230();
    void sub_1407dc250();
    void sub_1407dc270();
    void sub_1407dc290();
    void sub_1407dc2b0();
    void sub_1407dc2d0();
    int sub_1407dc940();
    EventCast* sub_1407dca30(int team);
    int sub_1407dcb00(int value);
    int sub_1407dcb60(int value);
    void sub_1407dcb90();
    void sub_1407dcbc0(int index);
    void sub_1407dcbf0(int id);
    EventCast* GetShown(EventCast* cast);  // 0x1407dcc00
    void sub_1407dce90();
};

// GUESS: the battle system as the cast list uses it.
struct ConductorMob {
    unsigned char m_unknown0000[0x2300];
    int m_player2300;
};
struct ConductorBattle {
    int GetLoadState(int team);  // 0x140169cb0: 1 loading, 2 ready
    int IsBusy();                // 0x140169cd0
    ConductorMob* GetMob(int team) {
        return static_cast<unsigned int>(team) >= 14 ? nullptr : m_mobs3a58[team];
    }

    unsigned char m_unknown0000[0x3a58];
    ConductorMob* m_mobs3a58[14];
    unsigned char m_unknown3ac8[0x6f2c - 0x3ac8];
    int m_wait6f2c;
};
extern ConductorBattle* g_1415681c0;

struct ConductorQuest {
    int IsPaused();  // 0x14080f2b0
};
extern ConductorQuest* g_1415681b8;

// The setups of the party, 14 of them.
struct ConductorParty {
    unsigned char m_unknown00[0x64];
    Cast::CastSetup m_setups64[14];
    int m_local1b84;
};

namespace {
template <class T>
inline unsigned int Count(const std::vector<T>& v) {
    return v.empty() ? 0 : static_cast<unsigned int>(v.size());
}
}  // namespace

CastConductor::CastConductor()
    : m_unk020(nullptr),
      m_casts028(30),
      m_players040(12),
      m_others058(12),
      m_releases070(12),
      m_loading088(12),
      m_unloading0a0(12),
      m_host0b8(nullptr),
      m_playerCasts0c0(12),
      m_vec0d8(12),
      m_vec0f0(15),
      m_vec108(15),
      m_allies120(15),
      m_enemies138(15),
      m_fighters1c0(8),
      m_npcs1d8(8),
      m_marked1f0(nullptr),
      m_code9_1f8(nullptr),
      m_code8_200(nullptr),
      m_enemyMaster308(nullptr),
      m_monitor310(0) {
    for (int i = 0; i < 14; ++i) {
        m_teams150[i] = nullptr;
        m_infos298[i] = nullptr;
    }
    Finalize();
}

CastConductor::~CastConductor() {
    Finalize();
    ClearVec8(m_casts028);
    ClearVec16(m_players040);
    ClearVec16(m_others058);
    std::vector<CastRelease>().swap(m_releases070);
    ClearVec8(m_loading088);
    ClearVec8(m_unloading0a0);
    ClearVec8(m_playerCasts0c0);
    ClearVec8(m_vec0d8);
    ClearVec8(m_vec0f0);
    ClearVec8(m_vec108);
    ClearVec8(m_allies120);
    ClearVec8(m_enemies138);
    ClearVec8(m_fighters1c0);
    ClearVec8(m_npcs1d8);
    std::vector<Cast::CastLinks*>().swap(m_links208);
}

// The functions below have these expanded; GetShown, SetTeam and Unload are
// the functions of the same.
__forceinline EventCast* CastConductor::GetShownInline(EventCast* cast) {
    if (cast == nullptr) {
        return nullptr;
    }
    if (IsDialogOnline() && m_enemyMaster308 != nullptr) {
        return m_enemyMaster308->GetShown(cast);
    }
    return cast;
}

__forceinline EventCast* CastConductor::GetInline(unsigned int index) {
    if (index < Count(m_casts028)) {
        return GetShownInline(m_casts028[index]);
    }
    return nullptr;
}

namespace {
inline int IsNpcInline(EventCast* cast) {
    return cast->m_state358 == 2 || cast->m_state358 == 5 || cast->m_state358 == 6;
}
inline int IsQuestFighter(EventCast* cast) {
    int index = cast->m_spec40.GetQuestCharaId() - 0x32;
    return index >= 0 && static_cast<unsigned int>(index) < 7;
}
}  // namespace

__forceinline void CastConductor::SetTeamInline(int team, EventCast* cast) {
    if (team >= 0 && team < GetPlayerCount() && cast != nullptr) {
        m_teams150[team] = cast;
    }
}

__forceinline void CastConductor::UnloadInline(EventCast* cast) {
    MonitorLock lock(m_monitor310);
    if (cast == nullptr) {
        return;
    }
    m_unloading0a0.push_back(cast);
}

void CastConductor::CallSlot7() {
    for (int i = 0; i < GetPlayerCount(); ++i) {
        if (m_teams150[i] != nullptr) {
            m_teams150[i]->vf07();
        }
    }
}

void CastConductor::CallSlot3() {
    for (int i = 0; i < GetPlayerCount(); ++i) {
        if (m_teams150[i] != nullptr) {
            m_teams150[i]->vf03();
        }
    }
}

void CastConductor::sub_1407e2950() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dc140();
    }
}

void CastConductor::sub_1407e2970() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dc180();
    }
}

void CastConductor::CallSlot16() {
    for (int i = 0; i < GetPlayerCount(); ++i) {
        if (m_teams150[i] != nullptr) {
            m_teams150[i]->vf16();
        }
    }
}

void CastConductor::RegisterJobs(EventCast* cast) {
    if (cast != nullptr) {
        RegisterCastJobs(cast);
    }
}

void CastConductor::sub_1407e29f0() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dc230();
    }
}

void CastConductor::sub_1407e2a10() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dc250();
    }
}

void CastConductor::sub_1407e2a30() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dc270();
    }
}

void CastConductor::sub_1407e2a50() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dc290();
    }
}

void CastConductor::sub_1407e2a70() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dc2b0();
    }
}

void CastConductor::sub_1407e2a90() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dc2d0();
    }
}

void CastConductor::Unload(EventCast* cast) {
    UnloadInline(cast);
}

void CastConductor::Finalize() {
    unsigned int count = static_cast<unsigned int>(m_casts028.size());
    for (unsigned int i = 0; i < count; ++i) {
        delete m_casts028[i];
    }
    if (m_enemyMaster308 != nullptr) {
        delete m_enemyMaster308;
        m_enemyMaster308 = nullptr;
    }
    m_casts028.clear();
    m_players040.clear();
    m_others058.clear();
    m_releases070.clear();
    m_loading088.clear();
    m_unloading0a0.clear();
    m_playerCasts0c0.clear();
    m_vec0d8.clear();
    m_vec0f0.clear();
    m_vec108.clear();
    m_allies120.clear();
    m_enemies138.clear();
    m_fighters1c0.clear();
    m_npcs1d8.clear();
    m_marked1f0 = nullptr;
    m_code9_1f8 = nullptr;
    m_code8_200 = nullptr;
    unsigned int links = static_cast<unsigned int>(m_links208.size());
    for (unsigned int i = 0; i < links; ++i) {
        delete m_links208[i];
    }
    m_links208.clear();
    for (int i = 0; i < GetPlayerCount(); ++i) {
        m_teams150[i] = nullptr;
        if (m_infos298[i] != nullptr) {
            delete m_infos298[i];
            m_infos298[i] = nullptr;
        }
    }
    m_unk020 = nullptr;
    Clear();
    for (int i = 0; i < 5; ++i) {
        m_jobs220[i].clear();
    }
}

EventCast* CastConductor::FindFlag80() {
    unsigned int count = static_cast<unsigned int>(m_playerCasts0c0.size());
    for (unsigned int i = 0; i < count; ++i) {
        EventCast* cast = m_playerCasts0c0[i];
        if (cast->m_flags304 & 0x80) {
            return GetShownInline(cast);
        }
    }
    return nullptr;
}

EventCast* CastConductor::Get(unsigned int index) {
    if (index < Count(m_casts028)) {
        return GetShownInline(m_casts028[index]);
    }
    return nullptr;
}

int CastConductor::GetCount() {
    return Count(m_casts028);
}

EventCast* CastConductor::GetCode8() {
    return GetShownInline(m_code8_200);
}

EventCast* CastConductor::FindEnemy(int id) {
    if (id >= 0) {
        unsigned int count = static_cast<unsigned int>(m_enemies138.size());
        for (unsigned int i = 0; i < count; ++i) {
            EventCast* cast = m_enemies138[i];
            if (id == cast->GetPlayerIndex()) {
                return GetShownInline(cast);
            }
        }
    }
    return nullptr;
}

EventCast* CastConductor::GetEnemy(unsigned int index) {
    if (index < Count(m_enemies138)) {
        return GetShownInline(m_enemies138[index]);
    }
    return nullptr;
}

int CastConductor::GetEnemyCount() {
    return Count(m_enemies138);
}

int CastConductor::sub_1407e30a0() {
    return m_enemyMaster308 != nullptr ? m_enemyMaster308->sub_1407dc940() : 0;
}

EventCast* CastConductor::FindAlly(int id) {
    if (id >= 0) {
        unsigned int count = static_cast<unsigned int>(m_allies120.size());
        for (unsigned int i = 0; i < count; ++i) {
            EventCast* cast = m_allies120[i];
            if (id == cast->GetPlayerIndex()) {
                return GetShownInline(cast);
            }
        }
    }
    return nullptr;
}

EventCast* CastConductor::GetAlly(unsigned int index) {
    if (index < Count(m_allies120)) {
        return GetShownInline(m_allies120[index]);
    }
    return nullptr;
}

int CastConductor::GetAllyCount() {
    return Count(m_allies120);
}

EventCast* CastConductor::GetCode9() {
    return GetShownInline(m_code9_1f8);
}

EventCast* CastConductor::GetHost() {
    return GetShownInline(m_host0b8);
}

EventCast* CastConductor::GetMarked() {
    return GetShownInline(m_marked1f0);
}

EventCast* CastConductor::GetD8(unsigned int index) {
    if (index < Count(m_vec0d8)) {
        return GetShownInline(m_vec0d8[index]);
    }
    return nullptr;
}

int CastConductor::GetD8Count() {
    return Count(m_vec0d8);
}

EventCast* CastConductor::GetByTeam(int team) {
    if (m_enemyMaster308 != nullptr && IsDialogOnline()) {
        EventCast* cast = m_enemyMaster308->sub_1407dca30(team);
        if (cast != nullptr) {
            return cast;
        }
    }
    if (team >= 0 && team < GetPlayerCount()) {
        return GetShown(m_teams150[team]);
    }
    return nullptr;
}

EventCast* CastConductor::FindPlayer(int id) {
    if (id >= 0) {
        unsigned int count = static_cast<unsigned int>(m_playerCasts0c0.size());
        for (unsigned int i = 0; i < count; ++i) {
            EventCast* cast = m_playerCasts0c0[i];
            if (id == cast->GetPlayerIndex()) {
                return GetShownInline(cast);
            }
        }
    }
    return nullptr;
}

EventCast* CastConductor::GetPlayer(unsigned int index) {
    if (index < Count(m_playerCasts0c0)) {
        return GetShownInline(m_playerCasts0c0[index]);
    }
    return nullptr;
}

int CastConductor::GetPlayerCastCount() {
    return Count(m_playerCasts0c0);
}

int CastConductor::sub_1407e35d0(int value) {
    return m_enemyMaster308 != nullptr ? m_enemyMaster308->sub_1407dcb00(value) : value;
}

int CastConductor::sub_1407e35f0(int value) {
    return m_enemyMaster308 != nullptr ? m_enemyMaster308->sub_1407dcb60(value) : value;
}

int CastConductor::IsReleasing() {
    return !m_releases070.empty() || !m_unloading0a0.empty() || g_1415681c0->IsBusy();
}

int CastConductor::IsLoading() {
    if (!m_loading088.empty()) {
        return 1;
    }
    ConductorBattle* battle = g_1415681c0;
    for (int i = 0; i < GetPlayerCount(); ++i) {
        if (m_teams150[i] != nullptr && m_teams150[i]->m_flags2f8.b4) {
            return 1;
        }
        if (battle->GetLoadState(i) == 1) {
            return 1;
        }
    }
    return 0;
}

int CastConductor::IsTeamFree(int team) {
    if (team >= 0 && team < GetPlayerCount() && m_teams150[team] == nullptr) {
        return 1;
    }
    return 0;
}

int CastConductor::IsNpc(EventCast* cast) {
    return IsNpcInline(cast);
}

int CastConductor::IsSettled() {
    int busy = 0;
    for (int i = 0; i < GetPlayerCount(); ++i) {
        if (m_teams150[i] != nullptr && m_teams150[i]->m_flags2f8.b4) {
            busy = 1;
        }
    }
    if (!m_players040.empty()) {
        busy = 1;
    }
    if (!m_loading088.empty() || busy) {
        return 0;
    }
    return 1;
}

// The game loads the ends of both lists before the first comparison.
int CastConductor::IsReleased() {
    if (!m_unloading0a0.empty() || !m_releases070.empty()) {
        return 0;
    }
    return 1;
}

void CastConductor::Update() {
    ConductorBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    UpdateReleases(m_releases070);
    if (battle->m_wait6f2c == 0) {
        UpdateRequests(m_players040, 0);
        UpdateRequests(m_others058, 1);
    }
    LoadRequested();
    for (int i = 0; i < GetPlayerCount(); ++i) {
        if (m_teams150[i] != nullptr && battle->GetLoadState(i) == 2) {
            m_teams150[i]->m_flags2f8.b4 = 0;
        }
    }
}

void CastConductor::RestorePlayer(QuestPlayerSetup* setup, int slot, int index) {
    if (index >= 0 && slot >= 0 && sub_140816010() > index && GetPlayerCount() > slot) {
        if (m_infos298[index] != nullptr) {
            m_infos298[index]->Restore(setup, slot, index);
        }
    }
}

void CastConductor::StorePlayers(QuestPlayerParty* party) {
    for (int i = 0; i < sub_140816010(); ++i) {
        if (i >= GetPlayerCount()) {
            break;
        }
        if (m_infos298[i] != nullptr) {
            delete m_infos298[i];
            m_infos298[i] = nullptr;
        }
        m_infos298[i] = new (nullptr, -1, nullptr) QuestPlayerInfomation();
        m_infos298[i]->Store(party, i);
    }
}

void CastConductor::sub_1407e3e30() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dc0a0();
    }
}

void CastConductor::Spawn(EventCast* cast, int stage, int action) {
    MonitorLock lock(m_monitor310);
    if (cast != nullptr && !IsNpc(cast) && action != 3) {
        cast->m_flags2f8.b4 = 1;
        CastRequest request;
        request.m_cast00 = cast;
        request.m_stage08 = stage;
        request.m_action0c = action;
        int team = cast->GetTeam();
        if (team >= 0 && team < GetPlayerCount()) {
            m_players040.push_back(request);
        } else {
            m_others058.push_back(request);
        }
    }
}

void CastConductor::Release(EventCast* cast) {
    MonitorLock lock(m_monitor310);
    if (cast != nullptr && cast->GetTeam() >= 0 && !IsNpc(cast)) {
        CastRelease release;
        release.m_cast00 = cast;
        m_releases070.push_back(release);
    }
}

void CastConductor::sub_1407e3fc0() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dce90();
    }
}

void CastConductor::sub_1407e3fe0() {
    if (m_enemyMaster308 != nullptr) {
        m_enemyMaster308->sub_1407dcb90();
    }
}

void CastConductor::SetEnemyMaster(int index) {
    if (index >= 0 && index < static_cast<int>(Count(m_casts028))) {
        if (m_enemyMaster308 != nullptr) {
            m_enemyMaster308->sub_1407dcbc0(index);
        }
    } else {
        sub_140183ff0("[TTL] EnemyMaster Invalid ID (%d)", index);
    }
}

void CastConductor::AssignTeams(int player) {
    int used[14] = {};
    for (unsigned int i = 0; i < m_playerCasts0c0.size(); ++i) {
        EventCast* cast = m_playerCasts0c0[i];
        if (cast != nullptr && cast->m_flags2f8.b5) {
            if (cast->GetTeam() >= 0 && !used[cast->GetTeam()] && cast->vf14(player)) {
                used[cast->GetTeam()] = 1;
                SetTeamInline(cast->GetTeam(), cast);
            }
        }
    }
    for (unsigned int i = 0; i < m_vec0f0.size(); ++i) {
        EventCast* cast = m_vec0f0[i];
        if (cast != nullptr && cast->m_flags2f8.b5) {
            if (cast->GetTeam() >= 0 && !used[cast->GetTeam()] && cast->vf14(player)) {
                used[cast->GetTeam()] = 1;
                SetTeamInline(cast->GetTeam(), cast);
            }
            if (cast->m_flags2f8.b2 && cast->vf72() && cast->GetTeam() < 0 && cast->m_flags2fc.b8) {
                cast->SetAction(1, 2);
                cast->m_flags2fc.b8 = 0;
            }
        }
    }
}

void CastConductor::RegisterAllJobs() {
    {
        MonitorLock lock(m_monitor310);
        for (unsigned int i = 0; i < m_casts028.size(); ++i) {
            EventCast* cast = m_casts028[i];
            RegisterCastJobs(cast);
        }
    }
    if (m_enemyMaster308 != nullptr && m_host0b8 != nullptr) {
        m_enemyMaster308->sub_1407dcbf0(m_host0b8->GetPlayerIndex());
    }
}

void CastConductor::CallSlot4() {
    for (int i = 0; i < GetPlayerCount(); ++i) {
        if (m_teams150[i] != nullptr) {
            m_teams150[i]->vf04();
        }
    }
}

void CastConductor::SetupPlayers(QuestPlayerParty* party, int stage) {
    ConductorParty* setups = reinterpret_cast<ConductorParty*>(party);
    int used[14] = {};
    for (unsigned int i = 0; i < static_cast<unsigned int>(GetCount()); ++i) {
        EventCast* cast = GetInline(i);
        int team = cast->GetTeam();
        if (team >= 0 && team < GetPlayerCount() && !used[team] && !IsNpcInline(cast) && cast->m_flags2f8.b5) {
            if (Cast::sub_140815ea0() || cast->m_flags2f8.b2) {
                if (cast->GetStage() == stage || cast->m_state358 == 0) {
                    cast->ApplySetup(&setups->m_setups64[team]);
                    SetTeam(team, cast);
                    cast->m_flags2f8.b6 = 1;
                    used[team] = 1;
                    if (cast->IsLocal()) {
                        setups->m_local1b84 = cast->GetPlayerIndex();
                    }
                }
            }
        }
    }
}

inline void CastConductor::Load(EventCast* cast) {
    MonitorLock lock(m_monitor310);
    if (cast == nullptr) {
        return;
    }
    m_loading088.push_back(cast);
}

// Members with the same group number share one list.
inline void CastConductor::AddLink(EventCast* const& cast) {
    int group = cast->m_value2e0;
    if (group < 0) {
        return;
    }
    unsigned int count = static_cast<unsigned int>(m_links208.size());
    for (unsigned int i = 0; i < count; ++i) {
        Cast::CastLinks* links = m_links208[i];
        if (links->m_group00 == group) {
            if (cast->m_flags304 & 2) {
                links->m_leader04 = cast->GetPlayerIndex();
            }
            links->m_casts08.push_back(cast);
            cast->m_links2e8 = links;
            return;
        }
    }
    Cast::CastLinks* links = new (nullptr, -1, nullptr) Cast::CastLinks();
    links->m_group00 = group;
    if (cast->m_flags304 & 2) {
        links->m_leader04 = cast->GetPlayerIndex();
    }
    links->m_casts08.push_back(cast);
    cast->m_links2e8 = links;
    m_links208.push_back(links);
}

void CastConductor::Sort() {
    for (unsigned int i = 0; i < static_cast<unsigned int>(GetCount()); ++i) {
        EventCast* cast = GetInline(i);
        if (cast == nullptr) {
            continue;
        }
        cast->vf01();
        if (cast->m_kind2dc == 1) {
            m_allies120.push_back(cast);
        }
        if (cast->m_kind2dc == 2) {
            m_enemies138.push_back(cast);
        }
        if (IsQuestFighter(cast) && !IsNpcInline(cast)) {
            m_fighters1c0.push_back(cast);
        }
        if (IsQuestFighter(cast) && IsNpcInline(cast)) {
            m_npcs1d8.push_back(cast);
        }
        if (cast->m_flags2fc.b24) {
            m_marked1f0 = cast;
        }
        if (m_code9_1f8 == nullptr && Cast::sub_14080ab50(cast->m_data38->m_code08)) {
            m_code9_1f8 = cast;
        }
        if (m_code8_200 == nullptr && Cast::sub_14080ab20(cast->m_data38->m_code08)) {
            m_code8_200 = cast;
        }
        AddLink(cast);
    }
}

void CastConductor::Job10(Job::HandlePrefix* job) {
    if (g_1415681b8 != nullptr && g_1415681b8->IsPaused()) {
        return;
    }
    EventCast* cast = static_cast<EventCast*>(job->GetTarget());
    if (cast != nullptr) {
        float delta = Common::GetFrameDelta();
        cast->vf12(delta);
    }
}

void CastConductor::Job0e(Job::HandlePrefix* job) {
    if (g_1415681b8 != nullptr && g_1415681b8->IsPaused()) {
        return;
    }
    EventCast* cast = static_cast<EventCast*>(job->GetTarget());
    if (cast != nullptr) {
        float delta = Common::GetFrameDelta();
        cast->vf10(delta);
    }
}

void CastConductor::Job01(Job::HandlePrefix* job) {
    if (g_1415681b8 != nullptr && g_1415681b8->IsPaused()) {
        return;
    }
    EventCast* cast = static_cast<EventCast*>(job->GetTarget());
    if (cast != nullptr) {
        float delta = Common::GetFrameDelta();
        cast->vf09(delta);
    }
}

void CastConductor::Job0f(Job::HandlePrefix* job) {
    if (g_1415681b8 != nullptr && g_1415681b8->IsPaused()) {
        return;
    }
    EventCast* cast = static_cast<EventCast*>(job->GetTarget());
    if (cast != nullptr) {
        float delta = Common::GetFrameDelta();
        cast->vf11(delta);
    }
}

void CastConductor::Job14(Job::HandlePrefix* job) {
    EventCast* cast = static_cast<EventCast*>(job->GetTarget());
    if (cast != nullptr) {
        cast->Snapshot();
    }
}

void CastConductor::UpdateRequests(std::vector<CastRequest>& requests, int check) {
    MonitorLock lock(m_monitor310);
    ConductorBattle* battle = g_1415681c0;
    if (battle != nullptr) {
        for (auto it = requests.begin(); it != requests.end();) {
            EventCast* cast = it->m_cast00;
            int action = it->m_action0c;
            if (check && !CanSpawn(cast, it->m_stage08)) {
                ++it;
                continue;
            }
            if (cast != nullptr && cast->GetTeam() >= 0) {
                ConductorMob* mob = battle->GetMob(cast->GetTeam());
                int loading = 0;
                if (battle->GetLoadState(cast->GetTeam()) == 1) {
                    loading = 1;
                }
                int load = 0;
                switch (action) {
                case 0:
                    if (mob != nullptr || loading) {
                        ++it;
                        continue;
                    }
                    load = 1;
                    break;
                case 1:
                    if (loading) {
                        ++it;
                        continue;
                    }
                    if (mob != nullptr) {
                        Unload(cast);
                    }
                    load = 1;
                    break;
                case 2:
                    if (mob != nullptr || loading) {
                        sub_140183ff0("Load Warning! Load Skip! CastID[%d]", cast->GetPlayerIndex());
                    }
                    break;
                }
                if (load) {
                    Load(cast);
                }
            }
            it = requests.erase(it);
        }
    }
}

void CastConductor::SetTeam(int team, EventCast* cast) {
    SetTeamInline(team, cast);
}

void CastConductor::RegisterCastJobs(EventCast* cast) {
    m_jobs220[0].push_back(RegisterJob(
        reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(1)), this,
        &CastConductor::Job01, cast));
    m_jobs220[1].push_back(RegisterJob(
        reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0xe)), this,
        &CastConductor::Job0e, cast));
    m_jobs220[2].push_back(RegisterJob(
        reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0xf)), this,
        &CastConductor::Job0f, cast));
    m_jobs220[3].push_back(RegisterJob(
        reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x10)), this,
        &CastConductor::Job10, cast));
    m_jobs220[4].push_back(RegisterJob(
        reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x14)), this,
        &CastConductor::Job14, cast));
}

EventCast* CastConductor::GetShown(EventCast* cast) {
    return GetShownInline(cast);
}

void CastConductor::UpdateReleases(std::vector<CastRelease>& releases) {
    MonitorLock lock(m_monitor310);
    ConductorBattle* battle = g_1415681c0;
    if (battle != nullptr) {
        for (auto it = releases.begin(); it != releases.end();) {
            EventCast* cast = it->m_cast00;
            if (cast != nullptr && cast->GetTeam() >= 0) {
                ConductorMob* mob = battle->GetMob(cast->GetTeam());
                int id = mob != nullptr ? mob->m_player2300 : -1;
                if (mob != nullptr && id == cast->GetPlayerIndex()) {
                    if (battle->GetLoadState(cast->GetTeam()) == 1) {
                        ++it;
                        continue;
                    }
                    if (cast->m_flags2f8.b4) {
                        ++it;
                        continue;
                    }
                    UnloadInline(cast);
                }
            }
            it = releases.erase(it);
        }
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
