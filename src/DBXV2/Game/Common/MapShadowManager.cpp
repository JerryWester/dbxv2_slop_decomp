// XG::Game::Common::MapShadowManager
#include "Game/Common/MapShadowManager.h"

#include "Eva/EmLight.h"
#include "XG/Heap.h"

// Last: a Windows macro in it breaks other headers.
#include "Game/Common/Scene.h"

int MobIsZero(const XG::Eva::EmVector* v);  // 0x1400d0e90

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

void sub_140343b40(MapWorld* world, MapShadow* shadow);

namespace Game {
namespace Common {

using Eva::EmMatrix;
using Eva::EmVector;

MapShadowManager::MapShadowManager() : m_callback(nullptr), m_ready(0) {}

// Gives the map its own shadow camera, unless the scene draws the shadow.
void MapShadowManager::SetupWorld(MapWorld* world) {
    if (!m_ready || !world) return;
    const CommonSceneShadow* scene_shadow = m_scene.GetTarget();
    if (scene_shadow && scene_shadow->isAvailable()) return;
    sub_140343b40(world, &m_map);
}

MapShadowManager::Callback MapShadowManager::GetCallback() const {
    if (!m_ready) return nullptr;
    return m_callback;
}

// The shadow that is in use.
MapShadow* MapShadowManager::GetShadow() {
    if (!m_ready) return nullptr;
    const CommonSceneShadow* scene_shadow = m_scene.GetTarget();
    if (scene_shadow && scene_shadow->isAvailable()) return &m_scene;
    return &m_map;
}

void MapShadowManager::Setup() {
    Clear();
    m_scene.SetTarget(&Singleton<Scene>::GetInstancePtr()->GetSceneShadow());
    m_map.SetTarget(&m_shadow);
    m_ready = 1;
}

void MapShadowManager::SetCallback(Callback callback) {
    if (callback && m_ready) m_callback = callback;
}

void MapShadowManager::ClearCallback() { m_callback = nullptr; }

// Fits the shadow in use to the main camera and the light of the background.
void MapShadowManager::Update(const ShadowParam& param) {
    if (!m_ready) return;
    ShadowParam scene_param = param;
    ShadowParam map_param = param;
    CommonSceneShadow* scene_shadow = m_scene.GetTarget();
    if (scene_shadow) scene_shadow->setShadowParameter(scene_param);
    MapShadow* map_shadow = m_map.GetTarget();
    if (map_shadow) {
        map_shadow->setShadowFar(map_param.shadow_near, map_param.shadow_far);
        map_shadow->setPerspective(map_param.perspective);
        map_shadow->setOrthoProjScale(map_param.ortho_proj_scale);
        map_shadow->setAdjustNearClipCoeff(map_param.adjust_near_clip_coeff);
        map_shadow->setAdjustNearClipThreshold(map_param.adjust_near_clip_threshold);
    }

    Scene* scene = Singleton<Scene>::GetInstancePtr();
    if (!scene) return;
    const Eva::EmLight* light = scene->GetBGLight();
    if (!light) return;
    EmVector dir = reinterpret_cast<const EmVector*>(light)[1];  // its direction
    if (MobIsZero(&dir)) return;
    const Eva::EmCamera* camera = scene->GetMainCamera();
    scene_shadow = m_scene.GetTarget();
    if (scene_shadow && scene_shadow->isAvailable()) {
        MapShadow* shadow = &m_scene;
        shadow->calcBegin(camera, dir);
    } else {
        MapShadow* shadow = &m_map;
        shadow->calcBegin(camera, dir);
        if (m_callback) m_callback(0);
        shadow->calcEnd();
    }
}

// Passes the matrices of the shadow in use to the scene.
void MapShadowManager::UpdateLight() {
    Scene* scene = Singleton<Scene>::GetInstancePtr();
    EmMatrix view;
    EmMatrix projection;
    const CommonSceneShadow* scene_shadow = m_scene.GetTarget();
    if (scene_shadow && scene_shadow->isAvailable()) {
        const MapShadow* shadow = &m_scene;
        view = shadow->getViewMatrix();
        projection = shadow->getProjectionMatrix();
    } else {
        const MapShadow* shadow = &m_map;
        view = shadow->getViewMatrix();
        projection = shadow->getProjectionMatrix();
    }
    scene->UpdateLightMatrix(view, projection);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
