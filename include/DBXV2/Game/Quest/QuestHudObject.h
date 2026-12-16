#pragma once

#include "Eva/EmMath.h"
#include "Game/Menu/OggyBase.h"
#include "Game/Vfx/IVfxOwner.h"

namespace XG {
namespace Game {
namespace Quest {

class QuestObject;

// RTTI QuestVfxOwner (vtable dat_141109c50): the 0x10-byte effect owner the
// HUD object passes to the vfx manager for its marker effect. Slots 8
// (0x1407c44f0) and 13 (0x1407c4540) are its own overrides, implemented in
// another unit. GUESS: member name.
class QuestVfxOwner : public Vfx::IVfxOwner {
public:
    QuestVfxOwner() : m_chara08(nullptr) {}
    ~QuestVfxOwner() override {}  // deleting 0x1407bf8a0
    void vf08(void* out, unsigned int node) override;
    Vfx::EffectSfix32 GetMotionStep() override;

    void* m_chara08;  // +0x08, borrowed character model
};

// Opaque 2D label the HUD shows next to the quest object (battle system
// +0x4a58, then +0x1fc70). GUESS: names.
struct QuestHudLabel {
    void Hide();                            // sub_1401aec80
    void SetText(const char* text);         // sub_1401b1e80
    void SetPosition(const Eva::EmVector* position);  // ICF 0x140077f80
};

// RTTI QuestHudObject (vtable dat_141109bb8, Menu::OggyBase): the 0x200-byte
// action-marker HUD (BHD_ACT_00_00x) a QuestObject owns. Each frame it plays
// a marker effect over its owner and, while the local player is close
// enough, shows the owner's action label. GUESS: method and member names.
class QuestHudObject : public Menu::OggyBase {
public:
    QuestHudObject();               // 0x1407bf710
    ~QuestHudObject() override;     // deleting 0x1407bf7f0
    void vf03() override;           // 0x1407bf960, creates the effect owner
    void vf04() override;           // 0x1407bf8f0, releases it
    void vf09(float elapsed) override;  // 0x1407bf9f0

    void Hide();         // 0x1407bfb50
    void StopEffect();   // 0x1407bfbc0
    void HideLabel();    // 0x1407bfc00
    void UpdateMarker(float radius, const char* label, Eva::EmVector offset);  // 0x1407bfc40

    unsigned char m_unknown1d8[8];
    QuestHudLabel* m_label1e0;    // +0x1e0, borrowed
    int m_unk1e8;                 // +0x1e8, marker kind 0..3
    unsigned int m_flags1ec;      // +0x1ec, 2 effect playing, 4 label shown
    QuestObject* m_owner1f0;      // +0x1f0
    QuestVfxOwner* m_vfx1f8;      // +0x1f8, owned
};
static_assert(sizeof(QuestHudObject) == 0x200, "observed owning allocation");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
