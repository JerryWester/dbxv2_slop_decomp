#include "Game/Lobby/CSceneResourceManager.h"

#include "Game/Common/Scene.h"

namespace XG {
namespace Game {
namespace Lobby {

typedef Common::SceneResourceManager Resources;

CSceneResourceManager::CSceneResourceManager() {}

inline CSceneResourceManager::~CSceneResourceManager() { m_resources8.Clear(); }

int CSceneResourceManager::SetUp(Common::Scene* scene) {
    if (scene != nullptr && m_resources8.IsLoadCompleted()) {
        return m_resources8.SetUp(scene);
    }
    return 0;
}

int CSceneResourceManager::SetEnvironment(Common::Scene* scene, int number) {
    if (scene != nullptr && number >= 1 && number <= ENV_NUM) {
        const unsigned int index = number - 1;
        Resources::TextureIds ids;
        if (m_resources8.GetTextureIds(ids, m_env_slots410[index]) && (ids.env_toon != -1 || ids.noise != -1)) {
            return scene->SetEnvToonTextureId(ids.env_toon);
        }
    }
    return 0;
}

void CSceneResourceManager::Update() { m_resources8.Update(); }

int CSceneResourceManager::IsLoadCompleted() { return m_resources8.IsLoadCompleted(); }

void CSceneResourceManager::Load() {
    m_resources8.Clear();
    const Resources::LoadParameter common[] = {
        Resources::LoadParameter(Resources::TYPE_LIGHTING, -1),
        Resources::LoadParameter(Resources::TYPE_OFF_ENV_TOON, -1),
    };
    const Resources::LoadParameter noise(Resources::TYPE_NOISE, -1);
    const Resources::LoadParameter environments[ENV_NUM] = {
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 1),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 2),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 3),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 4),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 5),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 6),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 7),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 8),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 9),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 10),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 11),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 12),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 13),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 14),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 15),
        Resources::LoadParameter(Resources::TYPE_ENV_TOON_BY_INDEX, 16),
    };
    for (int i = 0; i < 2; ++i) {
        m_resources8.Request(common[i]);
    }
    m_resources8.Request(noise);
    for (int i = 0; i < ENV_NUM; ++i) {
        m_env_slots410[i] = m_resources8.Request(environments[i]);
    }
}

void CSceneResourceManager::Clear() { m_resources8.Clear(); }

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
