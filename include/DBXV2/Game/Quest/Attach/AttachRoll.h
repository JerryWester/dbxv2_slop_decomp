#pragma once

namespace XG {
namespace Game {
namespace Quest {
namespace Attach {

// GUESS: name. The battle character an attachment acts on (flags at
// +0x2f8; its type is not recovered here).
struct AttachChara;
// GUESS: names. Setup arguments passed to vf01.
struct AttachParam;
struct AttachOwner;

// RTTI AttachRoll (vtable dat_14110c1b8): base of the quest attachments
// (character effects a quest attaches: power up, regenerate, hypno, ...).
// The constructor and destructor are out of line (every subclass calls
// them); all seven virtual slots are ICF-folded defaults. Created by
// sub_1407e1bd0. GUESS: slot names.
class AttachRoll {
public:
    AttachRoll();           // 0x1407cf440
    virtual ~AttachRoll();  // 0x1407cf450; deleting 0x1407cf460

    virtual void vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) {}
    virtual void vf02(AttachChara* chara, float delta) {}
    virtual void vf03() {}
    virtual int vf04(AttachChara* chara) { return 1; }
    virtual void vf05(AttachChara* chara, int kind, int value, int extra) {}
    virtual int vf06(AttachChara* chara, int which) { return -1; }
};

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
