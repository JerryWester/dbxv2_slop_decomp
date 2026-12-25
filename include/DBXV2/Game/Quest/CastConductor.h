#pragma once
#include <list>
#include <vector>
#include "Game/Quest/Cast/EventCast.h"
#include "Job/Helper.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Quest {
class CastEnemyMaster;
class QuestPlayerInfomation;
struct QuestPlayerParty;
struct QuestPlayerSetup;

// A cast member that waits to take its place in the battle.
struct CastRequest {
    Cast::EventCast* m_cast00;
    int m_stage08;
    int m_action0c;  // 0: only into a free place, 1: replaces the fighter there, 2: never loads
};

// GUESS: a type of its own; its vector(n) constructor (sub_1406bf890)
// differs from the one of plain pointers (sub_140240e10).
struct CastRelease {
    Cast::EventCast* m_cast00;
};

// RTTI CastConductor (vtable dat_14110fb68): the cast list at +0x960 of the
// quest system. It owns every cast member of the quest, sorts them by role,
// knows who holds each of the 14 places of the battle and loads and unloads
// fighters one after the other. GUESS: all method and member names. "Shown"
// members go through the enemy master while the quest is played online.
class CastConductor : public Job::Helper {
public:
    CastConductor();           // 0x1407e22f0
    virtual ~CastConductor();  // 0x1407e25b0

    // Slots of the cast members that hold a place.
    void CallSlot7();                                // 0x1407e28b0
    void CallSlot3();                                // 0x1407e2900
    void CallSlot16();                               // 0x1407e2990
    void CallSlot4();                                // 0x1407e44c0
    // Passed on to the enemy master.
    void sub_1407e2950();
    void sub_1407e2970();
    void sub_1407e29f0();
    void sub_1407e2a10();
    void sub_1407e2a30();
    void sub_1407e2a50();
    void sub_1407e2a70();
    void sub_1407e2a90();
    int sub_1407e30a0();
    int sub_1407e35d0(int value);
    int sub_1407e35f0(int value);
    void sub_1407e3e30();
    void sub_1407e3fc0();
    void sub_1407e3fe0();
    void SetEnemyMaster(int index);                  // 0x1407e4000

    void RegisterJobs(Cast::EventCast* cast);        // 0x1407e29e0
    void Unload(Cast::EventCast* cast);              // 0x1407e2ab0
    void Finalize();                                 // 0x1407e2b50
    Cast::EventCast* FindFlag80();                   // 0x1407e2db0
    Cast::EventCast* Get(unsigned int index);        // 0x1407e2e30
    int GetCount();                                  // 0x1407e2eb0
    Cast::EventCast* GetCode8();                     // 0x1407e2ed0
    Cast::EventCast* FindEnemy(int id);              // 0x1407e2f30
    Cast::EventCast* GetEnemy(unsigned int index);   // 0x1407e3000
    int GetEnemyCount();                             // 0x1407e3080
    Cast::EventCast* FindAlly(int id);               // 0x1407e30c0
    Cast::EventCast* GetAlly(unsigned int index);    // 0x1407e3190
    int GetAllyCount();                              // 0x1407e3210
    Cast::EventCast* GetCode9();                     // 0x1407e3230
    Cast::EventCast* GetHost();                      // 0x1407e3290
    Cast::EventCast* GetMarked();                    // 0x1407e32f0
    Cast::EventCast* GetD8(unsigned int index);      // 0x1407e3350
    int GetD8Count();                                // 0x1407e33d0
    Cast::EventCast* GetByTeam(int team);            // 0x1407e33f0
    Cast::EventCast* FindPlayer(int id);             // 0x1407e3460
    Cast::EventCast* GetPlayer(unsigned int index);  // 0x1407e3530
    int GetPlayerCastCount();                        // 0x1407e35b0
    int IsReleasing();                               // 0x1407e3610
    int IsLoading();                                 // 0x1407e3650
    int IsTeamFree(int team);                        // 0x1407e36f0
    static int IsNpc(Cast::EventCast* cast);         // 0x1407e3740
    int IsSettled();                                 // 0x1407e3760
    int IsReleased();                                // 0x1407e3810
    void Update();                                   // 0x1407e3840
    void RestorePlayer(QuestPlayerSetup* setup, int slot, int index);  // 0x1407e3980
    void StorePlayers(QuestPlayerParty* party);      // 0x1407e3d70
    void Spawn(Cast::EventCast* cast, int stage, int action);  // 0x1407e3e50
    void Release(Cast::EventCast* cast);             // 0x1407e3f20
    void AssignTeams(int player);                    // 0x1407e4040
    void RegisterAllJobs();                          // 0x1407e4400
    void SetupPlayers(QuestPlayerParty* party, int stage);  // 0x1407e4510
    void Sort();                                     // 0x1407e46e0

private:
    void Job10(Job::HandlePrefix* job);              // 0x1407e4a40
    void Job0e(Job::HandlePrefix* job);              // 0x1407e4a90
    void Job01(Job::HandlePrefix* job);              // 0x1407e4ae0
    void Job0f(Job::HandlePrefix* job);              // 0x1407e4b30
    void Job14(Job::HandlePrefix* job);              // 0x1407e4b80
    void LoadRequested();                            // 0x1407e4bb0, not read
    void UpdateRequests(std::vector<CastRequest>& requests, int check);  // 0x1407e4dc0
    void SetTeam(int team, Cast::EventCast* cast);   // 0x1407e4fd0
    void RegisterCastJobs(Cast::EventCast* cast);    // 0x1407e5020
    Cast::EventCast* GetShown(Cast::EventCast* cast);  // 0x1407e5260
    int CanSpawn(Cast::EventCast* cast, int stage);  // 0x1407e52c0, not read
    void UpdateReleases(std::vector<CastRelease>& releases);  // 0x1407e58b0

    Cast::EventCast* GetShownInline(Cast::EventCast* cast);
    Cast::EventCast* GetInline(unsigned int index);
    void SetTeamInline(int team, Cast::EventCast* cast);
    void UnloadInline(Cast::EventCast* cast);
    void Load(Cast::EventCast* cast);
    void AddLink(Cast::EventCast* const& cast);

    template <class T>
    static void ClearVec8(std::vector<T*>& v);          // sub_1404bbeb0
    static void ClearVec16(std::vector<CastRequest>& v);  // sub_14006eb90

    void* m_unk020;                               // +0x020
    std::vector<Cast::EventCast*> m_casts028;     // +0x028, all, owned
    std::vector<CastRequest> m_players040;        // +0x040, requests of members with a player's number
    std::vector<CastRequest> m_others058;         // +0x058, requests of the others
    std::vector<CastRelease> m_releases070;       // +0x070
    std::vector<Cast::EventCast*> m_loading088;   // +0x088
    std::vector<Cast::EventCast*> m_unloading0a0;  // +0x0a0
    Cast::EventCast* m_host0b8;                   // +0x0b8
    std::vector<Cast::EventCast*> m_playerCasts0c0;  // +0x0c0
    std::vector<Cast::EventCast*> m_vec0d8;       // +0x0d8
    std::vector<Cast::EventCast*> m_vec0f0;       // +0x0f0
    std::vector<Cast::EventCast*> m_vec108;       // +0x108
    std::vector<Cast::EventCast*> m_allies120;    // +0x120, kind 1
    std::vector<Cast::EventCast*> m_enemies138;   // +0x138, kind 2
    Cast::EventCast* m_teams150[14];              // +0x150, who holds a place of the battle
    std::vector<Cast::EventCast*> m_fighters1c0;  // +0x1c0, quest characters 0x32 to 0x38 as fighters
    std::vector<Cast::EventCast*> m_npcs1d8;      // +0x1d8, the same as characters on the map
    Cast::EventCast* m_marked1f0;                 // +0x1f0, with the flag 0x1000000
    Cast::EventCast* m_code9_1f8;                 // +0x1f8
    Cast::EventCast* m_code8_200;                 // +0x200
    std::vector<Cast::CastLinks*> m_links208;     // +0x208, owned
    std::vector<Job::HandlePrefix*> m_jobs220[5];  // +0x220..+0x298
    QuestPlayerInfomation* m_infos298[14];        // +0x298, owned
    CastEnemyMaster* m_enemyMaster308;            // +0x308, owned
    XG::Monitor m_monitor310;                     // +0x310
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG

namespace std {
extern template list<XG::Job::HandlePrefix*>::~list();
}
