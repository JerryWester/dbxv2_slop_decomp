#pragma once
// XG::Game::Common::SceneNoiseManager: up to NOISE_ID_NUM noise
// textures addressed by id. Scene holds one.
#include <bitset>
#include <unordered_map>
#include "XG/Api.h"
#include "Eva/EmTextureContainer.h"
#include "Game/Common/SamplerManager.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Common {

class RENDERPASS_API SceneNoiseManager {
public:
    static const int NOISE_ID_NONE;
    static const int NOISE_ID_NUM;

    SceneNoiseManager();
    virtual ~SceneNoiseManager();

    void Initialize();
    void Finalize();
    int IsInitialized() const;

    int CreateNoiseTexture(const void* data);
    void DeleteNoiseTexture(int id);
    void DeleteAllNoiseTexture();
    int SetNoiseTexture(Eva::EmDrawContext* context, int id);
    int IsValidId(const int& id) const;

private:
    int m_initialized;                                             // 0x08
    std::unordered_map<int, Eva::EmTextureContainer*> m_textures;  // 0x10
    std::bitset<16> m_used;                                        // 0x50
    SamplerManager m_sampler;                                      // 0x58
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
