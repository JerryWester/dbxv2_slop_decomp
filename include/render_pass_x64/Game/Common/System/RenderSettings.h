#pragma once
// XG::Game::Common::System::RenderSettings: global switches of the renderer.
// Only what the decompiled callers use is declared.
#include "XG/Api.h"

namespace XG {
namespace Game {
namespace Common {
namespace System {

// GUESS: field names. The defaults are the ones callers construct it with
// before RenderSettings::GetDesc overwrites it.
struct RenderSettingDesc {
    RenderSettingDesc() {
        unk00 = 1;
        unk04 = 1;
        unk08 = 1;
        unk3c = 0;
        unk40 = 0;
        unk44 = 0;
        unk0c = 1;
        unk10 = 1;
        unk14 = 1;
        unk18 = 1;
        grass_action = 1;
        unk20 = 40;
        unk24 = 1;
        unk28 = 1;
        unk2c = 1;
        unk30 = 1;
        unk34 = 1;
        unk38 = 0;
    }
    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    int grass_action;  // 0x1c GrassActionManager::PreRenderMain does nothing without it
    int unk20;
    int unk24;
    int unk28;
    int unk2c;
    int unk30;
    int unk34;
    int unk38;
    int unk3c;
    int unk40;
    int unk44;
};

class RENDERPASS_API RenderSettings {
public:
    static void GetDesc(RenderSettingDesc& desc);
};

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
