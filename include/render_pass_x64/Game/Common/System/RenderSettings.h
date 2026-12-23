#pragma once
// XG::Game::Common::System::RenderSettings: global switches of the renderer.
// Descriptor defaults, assignments and quality queries are recovered in their own unit.
#include "XG/Api.h"

namespace XG {
namespace Afx { class Profile; }
namespace Game {
namespace Common {
namespace System {

// GUESS: field names. The defaults are the ones callers construct it with
// before RenderSettings::GetDesc overwrites it.
struct RENDERPASS_API RenderSettingDesc {
#ifdef RENDERPASS_EXPORTS
    RenderSettingDesc()
        : unk00(1),
          unk04(1),
          unk08(1),
          unk0c(1),
          unk10(1),
          unk14(1),
          unk18(1),
          grass_action(1),
          unk20(40),
          unk24(1),
          unk28(1),
          unk2c(1),
          unk30(1),
          unk34(1),
          extra() {}
#else
    RenderSettingDesc();
#endif
    int GetDoFQuality(int quality) const;
    int GetGlareQuality() const;
    float GetMapLODMul() const;
    unsigned int GetCharaDrawLimitNum() const;

    unsigned int unk00;
    unsigned int unk04;  // map LOD level
    int unk08;  // Signed profile value: HDRish.
    unsigned int unk0c;
    int unk10;  // Signed profile value: motion blur.
    unsigned int unk14;  // glare level
    unsigned int unk18;  // depth-of-field level
    int grass_action;  // Signed profile value: grass action.  // 0x1c GrassActionManager::PreRenderMain does nothing without it
    unsigned int unk20;
    int unk24;  // Signed profile value: massive particles.
    int unk28;  // Signed profile value: light shafts.
    int unk2c;  // Signed profile value: enhanced graphics.
    unsigned int unk30;
    unsigned int unk34;
    // Inferred nested member: construction initializes these words together,
    // and generated move assignment copies the whole 16-byte block.
    // Their individual meanings and original type name are not yet known.
    struct ExtraSettings {
        ExtraSettings() : unk00(0), unk04(0), unk08(0), unk0c(0) {}
        unsigned int unk00;
        unsigned int unk04;
        int unk08;  // Signed profile value: HDRish.
        unsigned int unk0c;
    } extra;  // 0x38
};

class RENDERPASS_API RenderSettings {
public:
    static void GetDesc(RenderSettingDesc& desc);
    static void SetDesc(const RenderSettingDesc& desc);
    static void ValidateDesc(RenderSettingDesc& desc);
    static void InitProfile(Afx::Profile& profile);
    static void LoadProfile(const Afx::Profile& profile);
    static void SaveProfile(Afx::Profile& profile);

private:
    static RenderSettingDesc s_desc;
};

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
