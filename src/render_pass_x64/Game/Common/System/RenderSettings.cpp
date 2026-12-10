#include "Game/Common/System/RenderSettings.h"
#include "Afx/Profile.h"
#include "GE/Device.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Common {
namespace System {

RenderSettingDesc RenderSettings::s_desc;

void RenderSettings::GetDesc(RenderSettingDesc& desc) { desc = s_desc; }
void RenderSettings::SetDesc(const RenderSettingDesc& desc) { s_desc = desc; }

void RenderSettings::ValidateDesc(RenderSettingDesc& desc) {
    desc.unk0c = desc.unk0c > 3 ? 3 : desc.unk0c;
    desc.unk14 = desc.unk14 > 2 ? 2 : desc.unk14;
    desc.unk18 = desc.unk18 > 2 ? 2 : desc.unk18;
    desc.unk04 = desc.unk04 > 3 ? 3 : desc.unk04;
}

void RenderSettings::InitProfile(Afx::Profile& profile) {
    profile.CreateIntKey("Graphics/Quality/FXAA", 1, 0, 1).vf11();
    profile.CreateIntKey("Graphics/Quality/LOD", 1, 0, 3).vf11();
    profile.CreateIntKey("Graphics/Quality/HDRish", 1, 0, 1).vf11();
    profile.CreateIntKey("Graphics/Quality/ShadowMap", 1, 0, 3).vf11();
    profile.CreateIntKey("Graphics/Quality/MotionBlur", 1, 0, 1).vf11();
    profile.CreateIntKey("Graphics/Quality/GlareLevel", 1, 0, 2).vf11();
    profile.CreateIntKey("Graphics/Quality/DofLevel", 1, 0, 2).vf11();
    profile.CreateIntKey("Graphics/Quality/Grass", 1, 0, 1).vf11();
    profile.CreateIntKey("Graphics/Quality/CharactersLimit", 40, 20, 70).vf11();
    profile.CreateIntKey("Graphics/Quality/MassiveParticles", 1, 0, 1).vf11();
    profile.CreateIntKey("Graphics/Quality/LightShafts", 1, 0, 1).vf11();
    profile.CreateIntKey("Graphics/Quality/EnhancedGraphics", 1, 0, 1).vf11();
}

void RenderSettings::LoadProfile(const Afx::Profile& profile) {
    s_desc.unk00 = static_cast<unsigned int>(profile["Graphics/Quality/FXAA"].GetInt());
    s_desc.unk04 = static_cast<unsigned int>(profile["Graphics/Quality/LOD"].GetInt());
    s_desc.unk08 = static_cast<int>(profile["Graphics/Quality/HDRish"].GetInt());
    s_desc.unk0c = static_cast<unsigned int>(profile["Graphics/Quality/ShadowMap"].GetInt());
    s_desc.unk10 = static_cast<int>(profile["Graphics/Quality/MotionBlur"].GetInt());
    s_desc.unk14 = static_cast<unsigned int>(profile["Graphics/Quality/GlareLevel"].GetInt());
    s_desc.unk18 = static_cast<unsigned int>(profile["Graphics/Quality/DofLevel"].GetInt());
    s_desc.grass_action = static_cast<int>(profile["Graphics/Quality/Grass"].GetInt());
    s_desc.unk20 = static_cast<unsigned int>(profile["Graphics/Quality/CharactersLimit"].GetInt());
    s_desc.unk24 = static_cast<int>(profile["Graphics/Quality/MassiveParticles"].GetInt());
    s_desc.unk28 = static_cast<int>(profile["Graphics/Quality/LightShafts"].GetInt());
    s_desc.unk2c = static_cast<int>(profile["Graphics/Quality/EnhancedGraphics"].GetInt());
    s_desc.unk30 = s_desc.unk2c;
    s_desc.unk34 = s_desc.unk2c;
    std::memcpy(&s_desc.extra, GE::Engine::GetInstance()->vf14(), sizeof(s_desc.extra));
}

void RenderSettings::SaveProfile(Afx::Profile& profile) {
    profile["Graphics/Quality/FXAA"].SetInt(s_desc.unk00);
    profile["Graphics/Quality/LOD"].SetInt(s_desc.unk04);
    profile["Graphics/Quality/HDRish"].SetInt(s_desc.unk08);
    profile["Graphics/Quality/ShadowMap"].SetInt(s_desc.unk0c);
    profile["Graphics/Quality/MotionBlur"].SetInt(s_desc.unk10);
    profile["Graphics/Quality/GlareLevel"].SetInt(s_desc.unk14);
    profile["Graphics/Quality/DofLevel"].SetInt(s_desc.unk18);
    profile["Graphics/Quality/Grass"].SetInt(s_desc.grass_action);
    profile["Graphics/Quality/CharactersLimit"].SetInt(s_desc.unk20);
    profile["Graphics/Quality/MassiveParticles"].SetInt(s_desc.unk24);
    profile["Graphics/Quality/LightShafts"].SetInt(s_desc.unk28);
    profile["Graphics/Quality/EnhancedGraphics"].SetInt(s_desc.unk2c);
}

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
