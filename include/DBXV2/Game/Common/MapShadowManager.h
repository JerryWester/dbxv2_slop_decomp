#pragma once
// XG::Game::Common::MapShadowManager: chooses who draws the shadow map of a
// stage: the scene's own shadow (CommonSceneShadow) while that is available,
// the shadow camera of the map (XG::MapShadow) otherwise. Class names come
// from RTTI; member and method names are GUESSES.
#include <cstddef>

#include "Game/Common/CommonSceneShadow.h"
#include "XG/MapShadow.h"
#include "XG/Singleton.h"

namespace XG {
class MapWorld;

namespace Game {
namespace Common {

// Lets a shadow of another class stand in for a map shadow.
template <class T>
class CustomMapShadow : public MapShadow {
public:
    CustomMapShadow() : m_enable(0), m_target(nullptr) {}
    virtual ~CustomMapShadow() { Clear(); }

    virtual void calcBegin(const Eva::EmCamera* camera, const Eva::EmVector& light_dir) {
        if (m_target) m_target->calcBegin(camera, light_dir);
    }
    virtual int addObject(Eva::EmVector& position, float radius, float height) {
        return m_target ? m_target->addObject(position, radius, height) : 0;
    }
    virtual int addObject(Eva::EMG_BOUNDING* bounding, float height) {
        return m_target ? m_target->addObject(bounding, height) : 0;
    }
    virtual int addObject(Eva::EmObject* object, float radius, float height) {
        return m_target ? m_target->addObject(object, radius, height) : 0;
    }
    virtual int addObject(Eva::Skeleton* skeleton, const Eva::EmMatrix& world, float radius, float height) {
        return m_target ? m_target->addObject(skeleton, world, radius, height) : 0;
    }
    virtual int isCullingShadowEnable() const { return m_target ? m_target->isCullingShadowEnable() : 0; }
    virtual int isCullingShadow(const Eva::EmVector& position, const float& radius) const {
        return m_target ? m_target->isCullingShadow(position, radius) : 1;
    }
    virtual void calcEnd() {
        if (m_target) m_target->calcEnd();
    }
    virtual const Eva::EmMatrix& getViewMatrix() const {
        return m_target ? m_target->getViewMatrix() : Eva::EmMathConst::mIdentity;
    }
    virtual const Eva::EmMatrix& getProjectionMatrix() const {
        return m_target ? m_target->getProjectionMatrix() : Eva::EmMathConst::mIdentity;
    }
    virtual const Eva::EmVector& getFrustumCenter() const {
        return m_target ? m_target->getFrustumCenter() : Eva::EmMathConst::vZero;
    }
    virtual float getFrustumRadius() const { return m_target ? m_target->getFrustumRadius() : 0.0f; }

    void Clear() {
        m_enable = 0;
        m_target = nullptr;
    }
    void SetTarget(T* target) {
        if (!m_enable) {
            m_target = target;
            m_enable = 1;
        }
    }
    T* GetTarget() const { return m_enable ? m_target : nullptr; }

private:
    int m_enable;  // 0x210
    T* m_target;   // 0x218
};
static_assert(sizeof(CustomMapShadow<MapShadow>) == 0x220, "CustomMapShadow size");

class MapShadowManagerLayoutFixer {
public:
    virtual ~MapShadowManagerLayoutFixer() {}
};

class MapShadowManager : public Singleton<MapShadowManager>, public MapShadowManagerLayoutFixer {
public:
    typedef void (*Callback)(int arg);

    MapShadowManager();                         // 0x1402d4a90
    virtual ~MapShadowManager() { Clear(); }  // 0x1402d4cd0

    void SetupWorld(MapWorld* world);           // 0x1402d4e00
    Callback GetCallback() const;               // 0x1402d4e60
    MapShadow* GetShadow();                     // 0x1402d4e80
    void Setup();                               // 0x1402d4ee0
    void SetCallback(Callback callback);        // 0x1402d4f70
    void ClearCallback();                       // 0x1402d4f90
    void Update(const ShadowParam& param);      // 0x1402d4fa0
    void UpdateLight();                         // 0x1402d5190

private:
    void Clear() {
        m_ready = 0;
        m_callback = nullptr;
        m_map.Clear();
        m_scene.Clear();
    }

    CustomMapShadow<CommonSceneShadow> m_scene;  // 0x010
    CustomMapShadow<MapShadow> m_map;            // 0x230
    MapShadow m_shadow;                          // 0x450
    Callback m_callback;                         // 0x660, called between begin and end of the map shadow
    int m_ready;                                 // 0x668
};
static_assert(sizeof(MapShadowManager) == 0x670, "allocation size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
