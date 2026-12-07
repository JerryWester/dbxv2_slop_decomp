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
          unk38(0),
          unk3c(0),
          unk40(0),
          unk44(0) {}
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int grass_action;  // 0x1c GrassActionManager::PreRenderMain does nothing without it
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
};

class RENDERPASS_API RenderSettings {
public:
    static void GetDesc(RenderSettingDesc& desc);
};

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
