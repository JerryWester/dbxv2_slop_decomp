// XG::Game::Common::LightingInterface: light groups, hemisphere ambient,
// rim colour and the screen-space point lights of the scene.
#include "Game/Common/LightingInterface.h"
#include "Game/Common/SceneDynToonLightManager.h"
#include "Eva/EmLight.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Game {
namespace Common {

void LightingInterface::DisableLight(Eva::EmLight* light, int group) {
    if (!light) return;
    if (group < 4) light->m_enable_mask &= ~getLightAttribute(group);
}

void LightingInterface::DisableSSPL(Eva::EmLight* light) {
    if (!light) return;
    for (std::list<SSPLEntry>::iterator it = m_sspl_list.begin(); it != m_sspl_list.end(); ++it) {
        if (it->light == light) {
            if (it->sspl_id >= 0) it->enabled = 0;
            return;
        }
    }
}

void LightingInterface::EnableLight(Eva::EmLight* light, int group) {
    if (!light) return;
    if (group < 4) light->m_enable_mask |= getLightAttribute(group);
}

void LightingInterface::EnableSSPL(Eva::EmLight* light) {
    if (!light) return;
    for (std::list<SSPLEntry>::iterator it = m_sspl_list.begin(); it != m_sspl_list.end(); ++it) {
        if (it->light == light) {
            if (it->sspl_id >= 0) it->enabled = 1;
            return;
        }
    }
}

void LightingInterface::Finalize() {
    End();
    m_main_chara_light = nullptr;
    if (m_light_system) {
        m_light_system->Release();
        m_light_system = nullptr;
    }
    delete m_resource;
    m_resource = nullptr;
}

int LightingInterface::GetCharaLightSourceID(unsigned int index) const {
    if (index < m_chara_light_ids.size()) {
        DynToon::IDynToonLightSource* source =
            SceneDynToonLightManager::GetInstancePtr()->GetLightSource(m_chara_light_ids[index]);
        if (source->GetBlendAlpha() > 0.0f) return m_chara_light_ids[index];
    }
    return -1;
}

int LightingInterface::IsInitCompleted() const {
    if (m_resource) return m_resource->IsValid();
    return 0;
}

int LightingInterface::IsLightEnable(Eva::EmLight* light, int group) {
    if (!light || group >= 4) return 0;
    return (light->m_enable_mask & (getLightAttribute(group) & ~light->m_disable_mask)) != 0;
}

int LightingInterface::IsSSPLEnable(Eva::EmLight* light) {
    if (!light) return 0;
    for (std::list<SSPLEntry>::iterator it = m_sspl_list.begin(); it != m_sspl_list.end(); ++it) {
        if (it->light == light) {
            if (it->sspl_id >= 0) return it->enabled;
            return 0;
        }
    }
    return 0;
}

void LightingInterface::ReleaseResource() {
    if (m_resource) m_resource->Release();
}

void LightingInterface::SetHemiSphere(int group, const Eva::EmVector& upper,
                                      const Eva::EmVector& middle, const Eva::EmVector& lower) {
    m_hemispheres[group].upper = upper;
    m_hemispheres[group].middle = middle;
    m_hemispheres[group].lower = lower;
}

int LightingInterface::SetLightingResource(const void* resource, unsigned int size) {
    if (m_resource) return m_resource->Set(resource, size, 0);
    return 0;
}

void LightingInterface::SetRimColor(const Eva::EmVector& color, float front, float back) {
    m_rim_color = color;
    m_rim_front = front;
    m_rim_back = back;
}

inline unsigned int LightingInterface::getLightAttribute(int group) {
    unsigned int attributes[4] = { 0, 6, 7 };
    return attributes[group];
}

LightingResource::LightingResource() {
    m_entries[0].data = nullptr;
    m_entries[0].size = 0;
}

LightingResource::~LightingResource() { Release(); }

const void* LightingResource::Get(unsigned int index) const {
    if (index < kNum && m_entries[index].size > 0 && m_entries[index].data != nullptr) {
        return m_entries[index].data;
    }
    return nullptr;
}

int LightingResource::IsValid() const {
    return m_entries[0].size > 0 && m_entries[0].data != nullptr;
}

void LightingResource::Release() {
    XG_SAFE_DELETE_ARRAY(m_entries[0].data);
    m_entries[0].size = 0;
}

int LightingResource::Set(const void* data, unsigned int size, unsigned int index) {
    if (!data || !size || index >= kNum) return 0;
    unsigned char* copy = XG_NEW unsigned char[size];
    if (!copy) return 0;
    memcpy(copy, data, size);
    m_entries[index].data = copy;
    m_entries[index].size = size;
    return 1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
