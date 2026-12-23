#include "Game/Lobby/LobbyCharaTranslucence.h"

#include "Game/Common/Chara.h"
#include "Game/Common/Scene.h"
#include "Game/Lobby/CharaModelSlots.h"

namespace XG {
namespace Game {
namespace Common {
float GetRenderFrameRate();
}

namespace Lobby {

namespace {

inline float Min(float a, float b) {
    return a < b ? a : b;
}

inline float Clamp(float value, float low, float high) {
    return value < low ? low : Min(high, value);
}

}  // namespace

LobbyCharaTranslucence::LobbyCharaTranslucence()
    : m_from(1.0f), m_to(1.0f), m_blend(1.0f), m_unk2c(0.0f), m_frames(0), m_active(0), m_changing(0) {
    m_charas.resize(CHARA_MAX);
    for (int i = 0; i < CHARA_MAX; ++i) {
        m_charas[i] = nullptr;
    }
}

LobbyCharaTranslucence::~LobbyCharaTranslucence() {
    Reset();
}

int LobbyCharaTranslucence::SetChara(Common::IChara* chara, int index) {
    if (m_charas[index] != nullptr) {
        return 0;
    }
    m_charas[index] = chara;
    return 1;
}

void LobbyCharaTranslucence::Reset() {
    if (!m_active) {
        return;
    }
    for (int i = 0; i < CHARA_MAX; ++i) {
        if (m_charas[i] != nullptr) {
            m_charas[i]->vf134();
        }
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene != nullptr) {
        Common::CharaSubBufferDrawLegacyParam param;
        scene->SetCharaSubBufferDrawLegacy(param);
    }
    m_active = 0;
    m_changing = 0;
}

void LobbyCharaTranslucence::Start(float from, float to, unsigned short frames, int keep) {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene == nullptr) {
        return;
    }
    m_from = from;
    m_to = to;
    m_frames = frames;
    float step = to - from;
    if (m_frames != 0) {
        step /= m_frames;
    }
    Common::CharaSubBufferDrawLegacyParam param;
    scene->GetCharaSubBufferDrawLegacy(param);
    if (!m_changing || !keep) {
        param.blend = m_from;
    }
    m_blend = param.blend;
    param.unk08 = step;
    scene->SetCharaSubBufferDrawLegacy(param);
    for (int i = 0; i < CHARA_MAX; ++i) {
        if (m_charas[i] != nullptr) {
            const int index = i;
            GetSlots(m_charas[i])->vf133(m_charas[i], 1, &index);
            Common::CharaSubBufferDrawParam draw;
            scene->GetCharaSubBufferDraw(i, draw);
            draw.unk10.Set(1.0f, 1.0f, 1.0f, 1.0f);
            scene->SetCharaSubBufferDraw(i, draw);
        }
    }
    m_active = 1;
    m_changing = 1;
}

void LobbyCharaTranslucence::Update(float elapsed) {
    if (!m_active || !m_changing) {
        return;
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene == nullptr) {
        return;
    }
    Common::CharaSubBufferDrawLegacyParam param;
    scene->GetCharaSubBufferDrawLegacy(param);
    const float frames = Common::GetRenderFrameRate() * elapsed;
    float blend = m_blend + param.unk08 * frames;
    if (param.unk08 > 0.0f) {
        blend = Clamp(blend, 0.0f, m_to);
    }
    if (param.unk08 < 0.0f) {
        blend = Clamp(blend, m_to, 1.0f);
    }
    m_blend = Clamp(blend, 0.0f, 1.0f);
    param.blend = m_blend;
    scene->SetCharaSubBufferDrawLegacy(param);
    if (m_blend == m_to) {
        m_changing = 0;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
