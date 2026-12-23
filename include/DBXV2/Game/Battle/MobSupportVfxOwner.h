#pragma once
#include "Game/Vfx/IVfxOwner.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;
class MobBody;

// Tells the effects between two fighters where they are (RTTI, vtable
// 0x140f6bfc0). GUESS: all names but that of the class, and what the second
// and third fighter are for. Mob has two of them for each fighter.
class MobSupportVfxOwner : public Vfx::IVfxOwner {
public:
    MobSupportVfxOwner() : m_mob08(nullptr), m_other10(nullptr), m_target18(nullptr) {}  // 0x1400bfbf0
    virtual int vf00(void* arg) override;                                           // 0x14011e130
    virtual void GetMatrix(Eva::EmMatrix& out) const override;                      // 0x14011dc50
    virtual void vf02(void* out, unsigned int node) override;                       // 0x14011dec0
    virtual void vf03(void* out, unsigned int node) override;                       // 0x14011df00
    virtual int vf04() const override;                                              // 0x14011e0f0
    virtual ~MobSupportVfxOwner() {}                                                // 0x1400c0050, 0x1400c0b90
    virtual int vf06(void* arg) override;                                           // 0x14011dde0
    virtual void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) override;  // 0x14011de10
    virtual void vf08(void* out, unsigned int node) override;                       // 0x14011df40
    virtual void vf09(void* out, unsigned int node) override;                       // 0x14011de60
    virtual void vf10(Eva::EmVector& out) override;                                 // 0x14011dc90
    virtual void vf11(Eva::EmVector& out) override;                                 // 0x14011e090
    virtual Vfx::EffectSfix32 GetMotionStep() override;                             // 0x14011dff0
    virtual int vf14() override;                                                    // 0x14011ddb0
    virtual void vf15(Eva::EmVector& out) override;                                 // 0x14011dfa0
    virtual void vf16(Eva::EmVector& out, int node) override;                       // 0x14011df60
    virtual int IsVisible() override;                                               // 0x14011e0b0

    void Forget(Mob* mob);  // 0x14011e110
    void SetOwner(Mob* mob) { m_mob08 = mob; }
    void SetFirst(Mob* mob) { m_other10 = mob; }
    void SetSecond(Mob* mob) { m_target18 = mob; }

private:
    Mob* m_mob08;     // +0x08
    Mob* m_other10;   // +0x10, only gives the direction
    Mob* m_target18;  // +0x18, goes before m_mob08 where it is set
};
static_assert(sizeof(MobSupportVfxOwner) == 0x20, "MobSupportVfxOwner size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
