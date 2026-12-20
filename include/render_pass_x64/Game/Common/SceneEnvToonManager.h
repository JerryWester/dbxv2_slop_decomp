#pragma once
// XG::Game::Common::SceneEnvToonManager: up to ENV_TOON_ID_NUM environment toon
// ramp textures addressed by id, plus one unlit ramp. Scene holds one.
#include <bitset>
#include <unordered_map>
#include "XG/Api.h"
#include "Eva/EmTextureContainer.h"
#include "Game/Common/SamplerManager.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Common {

class RENDERPASS_API SceneEnvToonManager {
public:
    static const int ENV_TOON_ID_NONE;
    static const int ENV_TOON_ID_NUM;

    SceneEnvToonManager();
    virtual ~SceneEnvToonManager();

    void Initialize();
    void Finalize();
    int IsInitialized() const;

    int CreateEnvToonTexture(const void* data);
    void DeleteEnvToonTexture(int id);
    void DeleteAllEnvToonTexture();
    int SetEnvToonTexture(Eva::EmDrawContext* context, int id);
    int IsValidId(const int& id) const;

    int CreateUnlitEnvToonTexture(const void* data);
    void DeleteUnlitEnvToonTexture();
    int SetUnlitEnvToonTexture(Eva::EmDrawContext* context);

private:
    int m_initialized;                                             // 0x08
    std::unordered_map<int, Eva::EmTextureContainer*> m_textures;  // 0x10
    Eva::EmTextureContainer* m_unlit;                              // 0x50
    std::bitset<16> m_used;                                        // 0x58
    SamplerManager m_sampler;                                      // 0x60
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
