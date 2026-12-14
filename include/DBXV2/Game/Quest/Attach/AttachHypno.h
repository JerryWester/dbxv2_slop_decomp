#pragma once
#include "Game/Quest/Attach/AttachRoll.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Attach {

// RTTI AttachHypno (vtable dat_14110bf78). Hypnosis: a quest cast (the
// caster, m_caster08) turns a character to the other side. vf05 drives it
// (kind 1 starts it, 2 releases, 3 hypnotizes, 4 recovers, 5 recovers and
// resets the body, 6 poses, 7 and 8 set and reset the controlling player);
// vf02 runs the current state handler. Stages are quest stage ids
// (compared with the battle's current stage, +0x6f20). GUESS: names.
class AttachHypno : public AttachRoll {
public:
    AttachHypno();  // 0x1407ccfb0
    ~AttachHypno() override {}

    void vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) override;  // 0x1407cd050
    void vf02(AttachChara* chara, float delta) override;                 // 0x1407ce240
    void vf05(AttachChara* chara, int kind, int value, int extra) override;  // 0x1407cdf10
    int vf06(AttachChara* chara, int which) override;                    // 0x1407cd1e0

    void RestoreParam(AttachChara* chara);                 // 0x1407cd070
    void ResetPlayer(AttachChara* chara);                  // 0x1407cd210
    void Release(AttachChara* chara, int mode);            // 0x1407cd2b0
    void Recover(AttachChara* chara, int mode);            // 0x1407cd450
    void Hypnotize(AttachChara* chara, int from, int to);  // 0x1407cd860
    void Pose(AttachChara* chara);                         // 0x1407cdc30
    void ClearMarks(AttachChara* chara);                   // 0x1407cde10
    void SetPlayer(AttachChara* chara, int player);        // 0x1407ce300
    void CopyStatus(AttachChara* chara, AttachChara* caster);  // 0x1407ce360

    void StateRelease(AttachChara* chara, float delta);     // 0x1407ce570
    void StateWait(AttachChara* chara, float delta);        // 0x1407ce650
    void StateEnter(AttachChara* chara, float delta);       // 0x1407ce6c0
    void StateHypnotized(AttachChara* chara, float delta);  // 0x1407ce770

private:
    typedef void (AttachHypno::*State)(AttachChara* chara, float delta);

    int m_caster08 = -1;     // quest map index of the caster
    int m_saved0c = 0;       // the body's 0x20 parameter flag before
    int m_from10 = -1;       // stage the hypnosis starts on
    int m_to14 = -1;         // stage it leads to
    int m_player18 = -1;     // controlling player
    int m_mode1c = 1;        // release mode
    State m_state20 = nullptr;
};

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
