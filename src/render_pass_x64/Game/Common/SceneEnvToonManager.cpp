#include "Game/Common/SceneEnvToonManager.h"

extern template std::unordered_map<int, XG::Eva::EmTextureContainer*>::unordered_map(
    const std::unordered_map<int, XG::Eva::EmTextureContainer*>&);
extern template std::unordered_map<int, XG::Eva::EmTextureContainer*>&
std::unordered_map<int, XG::Eva::EmTextureContainer*>::operator=(
    const std::unordered_map<int, XG::Eva::EmTextureContainer*>&);

namespace XG {
namespace Game {
namespace Common {

const int SceneEnvToonManager::ENV_TOON_ID_NONE = -1;
const int SceneEnvToonManager::ENV_TOON_ID_NUM = 16;

inline void SceneEnvToonManager::DeleteEnvToonTexture(int id) {
    if (m_initialized && m_textures.find(id) != m_textures.end()) {
        Eva::EmTextureContainer* texture = m_textures[id];
        if (texture) texture->Uninstantiate();
        m_textures.erase(id);
        m_used.reset(id);
    }
}

inline void SceneEnvToonManager::DeleteUnlitEnvToonTexture() {
    if (m_unlit) {
        m_unlit->Uninstantiate();
        m_unlit = nullptr;
    }
}

inline void SceneEnvToonManager::Finalize() {
    m_sampler.Finalize();
    DeleteAllEnvToonTexture();
    DeleteUnlitEnvToonTexture();
    m_initialized = 0;
}

SceneEnvToonManager::SceneEnvToonManager() : m_initialized(0), m_unlit(nullptr), m_used() {}

SceneEnvToonManager::~SceneEnvToonManager() { Finalize(); }

int SceneEnvToonManager::CreateEnvToonTexture(const void* data) {
    if (!data || !m_initialized) return ENV_TOON_ID_NONE;
    int id = ENV_TOON_ID_NONE;
    for (int i = 0; i < ENV_TOON_ID_NUM; ++i) {
        if (!m_used.test(i)) {
            m_used.set(i);
            id = i;
            break;
        }
    }
    if (id != ENV_TOON_ID_NONE) {
        Eva::EmTextureContainer* texture = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        if (texture) {
            texture->Create(data, 0, 0);
            m_textures.insert(std::make_pair(id, texture));
        } else {
            id = ENV_TOON_ID_NONE;
        }
    }
    return id;
}

int SceneEnvToonManager::CreateUnlitEnvToonTexture(const void* data) {
    if (data && !m_unlit && m_initialized) {
        Eva::EmTextureContainer* texture = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        if (texture) {
            texture->Create(data, 0, 0);
            m_unlit = texture;
            return 1;
        }
    }
    return 0;
}

void SceneEnvToonManager::DeleteAllEnvToonTexture() {
    for (int i = 0; i < ENV_TOON_ID_NUM; ++i) DeleteEnvToonTexture(i);
}

void SceneEnvToonManager::Initialize() {
    Finalize();
    m_sampler.Initialize(1);
    m_sampler.CreateSampler(0, (Eva::EmTextureAddress)3, (Eva::EmTextureAddress)3, (Eva::EmTextureFilter)1,
                            (Eva::EmTextureFilter)1, (Eva::EmTextureFilter)2);
    m_initialized = 1;
}

int SceneEnvToonManager::IsValidId(const int& id) const {
    if (m_textures.find(id) != m_textures.end()) {
        Eva::EmTextureContainer* texture = m_textures.at(id);
        if (texture) return texture->IsCreated();
    }
    return 0;
}

int SceneEnvToonManager::SetEnvToonTexture(Eva::EmDrawContext* context, int id) {
    if (m_textures.find(id) != m_textures.end()) {
        Eva::EmTextureContainer* texture = m_textures[id];
        if (texture) {
            m_sampler.SetSampler(context, 0xf, 0, (GE::ShaderStage)4);
            texture->SetTexture(context, 0xf, 0);
            return 1;
        }
    }
    return 0;
}

int SceneEnvToonManager::SetUnlitEnvToonTexture(Eva::EmDrawContext* context) {
    if (m_unlit) {
        m_sampler.SetSampler(context, 0xf, 0, (GE::ShaderStage)4);
        m_unlit->SetTexture(context, 0xf, 0);
        return 1;
    }
    return 0;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
