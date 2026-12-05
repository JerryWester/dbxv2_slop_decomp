#pragma once
// Classes Scene holds by value. Only sizes and the methods Scene calls are
// declared; their own .cpp files are not decompiled yet.
#include "XG/Api.h"
#include "XG/Singleton.h"

namespace XG {
namespace Eva { class EmCamera; class EmDrawContext; class EmLight; }
namespace Game {
namespace Common {

class RENDERPASS_API GrassActionManager {
public:
    int SetResource(const void** resources, unsigned int num);
    void UpdateMapProjectionMatrix(const Eva::EmCamera* camera);
    unsigned char m_data[0x560];
};

class RENDERPASS_API SceneEnvToonManager {
public:
    int IsValidId(const int& id) const;
    unsigned char m_data[0x78];
};

class RENDERPASS_API SceneNoiseManager {
public:
    int IsValidId(const int& id) const;
    int SetNoiseTexture(Eva::EmDrawContext* context, int id);
    unsigned char m_data[0x70];
};

class RENDERPASS_API LightingInterface : public Singleton<LightingInterface> {
public:
    void Start();
    void ReleaseResource();
    int SetLightingResource(const void* resource, unsigned int size);
    void EnableLight(Eva::EmLight* light, int index);
    void DisableLight(Eva::EmLight* light, int index);
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
