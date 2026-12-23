#include "Game/Lobby/CConfig.h"

#include "Game/Common/System/RenderSettings.h"

namespace XG {
namespace Game {
namespace Lobby {

// Expanded in Reset and called by itself.
inline void CConfig::SetLodDistance(unsigned char level, float distance) {
    const float kGap = 0.125f;
    if (level >= kLodNum) return;
    m_lod_distances[level] = distance;
    if (level > 0 && distance <= m_lod_distances[level - 1]) SetLodDistance(level - 1, distance - kGap);
    if (level < kLodNum - 1 && distance >= m_lod_distances[level + 1]) SetLodDistance(level + 1, distance + kGap);
}

CConfig::CConfig() {
    Reset();
}

const float& CConfig::GetFarClip() const { return m_far_clip; }
const float& CConfig::GetUnk60() const { return m_unk60; }
const float& CConfig::GetUnk68() const { return m_unk68; }
const float& CConfig::GetUnk64() const { return m_unk64; }

float CConfig::GetLodDistance(unsigned char level) const {
    if (level < kLodNum) return m_lod_distances[level];
    return 0.0f;
}

float CConfig::GetNameUnk50() const { return m_unk50; }
float CConfig::GetNameUnk4c() const { return m_unk4c; }
float CConfig::GetNameUnk48() const { return m_unk48; }
const int& CConfig::AreNamesShown() const { return m_are_names_shown; }

void CConfig::Reset() {
    m_unk08 = 0.1f;
    m_unk0c = 0.6f;
    m_unk10 = 0.02f;
    m_unk14 = 0.125f;
    m_unk18 = 0.025f;
    m_unk1c = 0.4f;
    m_unk20 = 0.0f;
    m_unk24 = 0.0f;
    m_unk28 = 40.0f;
    m_near_clip = 0.1f;
    m_far_clip = 5000.0f;
    m_unk2c = 4.0f;
    m_unk38 = 1.2f;
    m_unk3c = 0.567232f;    // 32.5 degrees
    m_unk40 = -0.20943952f;  // -12 degrees
    m_unk44 = 0.3f;
    m_unk48 = 0.5f;
    m_unk4c = 5.0f;
    m_unk50 = 0.78539819f;  // 45 degrees
    m_unk54 = 0.75f;
    m_are_names_shown = 1;
    m_unk60 = 50.0f;
    m_unk64 = 0.375f;
    m_unk68 = 0.75f;
    m_unk6c = 0.4f;
    m_unk7c = 1;
    m_unk80 = 1;
    m_unk84 = 0.03125f;
    m_unk88 = 150.0f;
    m_unk8c = 1.27f;
    m_unk90 = 0.0f;
    m_unk94 = 70.0f;
    m_unk98 = 0.0f;
    m_unk9c = 0.5f;
    m_unka0 = 1;
    m_unka4 = 20.0f;
    m_unka8 = 1;
    m_unkac = 0.75f;
    m_unkb0 = 1;
    m_unkb4 = 30.0f;
    m_unkb8 = 1;
    m_unkbc = 0.78125f;
    m_unkc0 = 0.0f;
    m_unkc4 = 50.0f;
    m_unkc8 = 0.0f;
    m_unkcc = 0.5f;
    m_unkd0 = 0;
    m_unkd4 = 50.0f;
    m_unkd8 = 0.0f;
    m_unkdc = 0.5f;
    m_is_lod_allowed = 1;

    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    m_chara_limit = desc.GetCharaDrawLimitNum();
    desc.GetCharaDrawLimitNum();
    m_unk70 = 5;
    m_unk72 = 20;
    m_unk74 = 81;
    m_name_max = 80;
    m_unkfc = 30;
    m_uses_lod = 1;
    m_unk78 = 0;
    SetLodDistance(1, 30.0f);
    SetLodDistance(0, 15.0f);
    m_unk100 = 0;
    m_unk104 = 8;
    m_unk110 = 64;
    m_unk114 = 0;
    m_view_distance = 80.0f;
    m_view_cosine = 0.1f;
    m_unk118 = 1;
    m_unk11c = 0;
    m_unk120 = 0;
    m_unk124 = 1;
    m_unk128 = 1;
}

void CConfig::SetFarClip(const float& value) { m_far_clip = value; }
void CConfig::SetNearClip(const float& value) { m_near_clip = value; }
void CConfig::SetNamesShown(const int& is_shown) { m_are_names_shown = is_shown; }

void CConfig::SetNameUnk4c(const float& value) { m_unk4c = value; }

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
