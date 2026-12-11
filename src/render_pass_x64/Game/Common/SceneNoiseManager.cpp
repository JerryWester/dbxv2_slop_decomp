#include "Game/Common/SceneNoiseManager.h"

extern template std::unordered_map<int, XG::Eva::EmTextureContainer*>::unordered_map(
    const std::unordered_map<int, XG::Eva::EmTextureContainer*>&);
extern template std::unordered_map<int, XG::Eva::EmTextureContainer*>&
std::unordered_map<int, XG::Eva::EmTextureContainer*>::operator=(
    const std::unordered_map<int, XG::Eva::EmTextureContainer*>&);

namespace XG {
namespace Game {
namespace Common {

const int SceneNoiseManager::NOISE_ID_NONE = -1;
const int SceneNoiseManager::NOISE_ID_NUM = 16;

inline void SceneNoiseManager::DeleteNoiseTexture(int id) {
    if (m_initialized && m_textures.find(id) != m_textures.end()) {
        Eva::EmTextureContainer* texture = m_textures[id];
        if (texture) texture->Uninstantiate();
        m_textures.erase(id);
        m_used.reset(id);
    }
}

inline void SceneNoiseManager::Finalize() {
    m_sampler.Finalize();
    DeleteAllNoiseTexture();
    m_initialized = 0;
}

SceneNoiseManager::SceneNoiseManager() : m_initialized(0), m_used() {}

SceneNoiseManager::~SceneNoiseManager() { Finalize(); }

int SceneNoiseManager::CreateNoiseTexture(const void* data) {
    if (!m_initialized) return NOISE_ID_NONE;
    int id = NOISE_ID_NONE;
    for (int i = 0; i < NOISE_ID_NUM; ++i) {
        if (!m_used.test(i)) {
            m_used.set(i);
            id = i;
            break;
        }
    }
    if (id != NOISE_ID_NONE) {
        Eva::EmTextureContainer* texture = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        if (texture) {
            texture->Create(data, 0, 0);
            m_textures.insert(std::make_pair(id, texture));
        } else {
            id = NOISE_ID_NONE;
        }
    }
    return id;
}

void SceneNoiseManager::DeleteAllNoiseTexture() {
    for (int i = 0; i < NOISE_ID_NUM; ++i) DeleteNoiseTexture(i);
}

void SceneNoiseManager::Initialize() {
    Finalize();
    m_sampler.Initialize(1);
    m_sampler.CreateSampler(0, (Eva::EmTextureAddress)3, (Eva::EmTextureAddress)3, (Eva::EmTextureFilter)2,
                            (Eva::EmTextureFilter)2, (Eva::EmTextureFilter)2);
    m_initialized = 1;
}

// Folded with SceneEnvToonManager::IsValidId in the shipped DLL.
int SceneNoiseManager::IsValidId(const int& id) const {
    if (m_textures.find(id) != m_textures.end()) {
        Eva::EmTextureContainer* texture = m_textures.at(id);
        if (texture) return texture->IsCreated();
    }
    return 0;
}

// Returns 0 even when the texture was set.
int SceneNoiseManager::SetNoiseTexture(Eva::EmDrawContext* context, int id) {
    if (m_textures.find(id) != m_textures.end()) {
        Eva::EmTextureContainer* texture = m_textures[id];
        if (texture) {
            m_sampler.SetSampler(context, 0xd, 0, (GE::ShaderStage)4);
            texture->SetTexture(context, 0xd, 0);
        }
    }
    return 0;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
