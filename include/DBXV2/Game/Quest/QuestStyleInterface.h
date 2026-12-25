#pragma once

namespace XG {
namespace Game {
namespace Quest {
namespace Style {
struct StyleCast;
}

// Base of the quest "styles" (Style::StyleAllstarBattle, StyleHypnoBattle,
// StyleRisanBattle, StyleShenronBattle): per-quest rule sets the quest system
// keeps at +0xa20 and drives through this interface (vtable 0x141113ee8).
// Every base slot is an empty default; GetType (slot 18) returns -1 and the
// subclasses return their style id (StyleAllstarBattle: 7).
class QuestStyleInterface {
public:
    virtual ~QuestStyleInterface() {}  // ??_G 0x14081bb50
    virtual int vf01() { return 0; }
    virtual void vf02() {}
    virtual void vf03(Style::StyleCast* attacker, Style::StyleCast* target) {}
    virtual void vf04() {}
    virtual void vf05() {}
    virtual void vf06() {}
    virtual void Update(float dt) {}
    virtual void OnHit(Style::StyleCast* cast, int damage, float power, int flags) {}
    virtual void vf09() {}
    virtual void vf10() {}
    virtual void vf11() {}
    virtual void vf12(Style::StyleCast* cast) {}
    virtual void vf13() {}
    virtual void vf14() {}
    virtual int vf15() { return 0; }
    virtual void vf16() {}
    virtual void vf17(int command, int index) {}
    virtual int GetType() { return -1; }

protected:
    void* m_owner08 = nullptr;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
