#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Event/TtlBattleCommon.h"

struct MobVfxParam;

namespace XG {
namespace Game {
namespace Event {

// Opening of a turn of the figure battles (vtables 0x141128b38 and
// 0x141128b70): in the first turn, the figures of the team that begins take
// their places and pose, then the screen fades to white and the battle goes on.
// GUESS: the names of all states and members.
class TtlBattleStart : public IPhase, public Common::Procedure::Single<TtlBattleStart> {
public:
    static IPhase* Create(int mode);  // 0x1408fc8b0

    TtlBattleStart() : m_finished(0), m_team(0), m_mob(nullptr) { SetState(nullptr); }
    virtual ~TtlBattleStart() {}
    virtual void Start();
    virtual void Update();       // folded: 0x1408ead10
    virtual int IsFinished();    // folded: 0x1400b9190
    virtual void Finish();
    virtual int GetNextPhase();  // folded: 0x140022a40

private:
    void StateBegin();    // 0x1408fcaa0
    void StateOpening();  // 0x1408fd130
    void StateFadeOut();  // 0x1408fd070
    void StateOnline();   // 0x1408fd4e0, not read
    void StateEnd();      // 0x1408fcee0

    // Called for every effect that is about to start.
    static void VfxCallback(MobVfxParam* param, int type, int id, int* flags, int value, int override_id,
                            void* context);  // 0x1408fd6b0
    void OnVfx(MobVfxParam* param, int type, int id, int* flags, int value, int override_id);  // 0x1408fd6f0

    int m_finished;      // +0x50
    int m_team;          // +0x54 the team that begins
    Battle::Mob* m_mob;  // +0x58 the first figure of the team
};
static_assert(sizeof(TtlBattleStart) == 0x60, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
