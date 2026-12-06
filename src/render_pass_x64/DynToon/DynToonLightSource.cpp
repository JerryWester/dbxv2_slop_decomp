// XG::DynToon light sources: IDynToonLightSource and its two implementations.
#include "DynToon/DynToonLightSource.h"
#include "Eva/EmLight.h"
#include "XG/Heap.h"

namespace XG {
namespace DynToon {

DynToonLightSourceBasic::DynToonLightSourceBasic()
    : m_controller(nullptr), m_base_alpha(1.0f), m_blend_alpha(0.0f), m_attenuation_start(0.0f),
      m_attenuation_end(0.0f) {
    m_position.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_diffuse.Set(1.0f, 1.0f, 1.0f, 1.0f);
    m_rim.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_specular.Set(0.0f, 0.0f, 0.0f, 1.0f);
}

DynToonLightSourceEmLight::DynToonLightSourceEmLight() : m_base_alpha(1.0f), m_blend_alpha(0.0f) {
    m_controller = nullptr;
    m_light = nullptr;
    m_rim.Set(0.0f, 0.0f, 0.0f, 1.0f);
}

void DynToonLightSourceEmLight::GetPosition(Eva::EmVector& position) const {
    if (m_light) position = m_light->m_position;
    else position = Eva::EmVector(0.0f, 0.0f, 0.0f, 1.0f);
}

void DynToonLightSourceEmLight::SetPosition(const Eva::EmVector& position) {
    if (m_light) m_light->m_position = position;
}

void DynToonLightSourceEmLight::GetDiffuseColor(Eva::EmColor& color) const {
    if (m_light) {
        color = m_light->m_diffuse;
        color.a = m_light->m_diffuse.a;
    } else {
        color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

void DynToonLightSourceEmLight::SetDiffuseColor(const Eva::EmColor& color) {
    if (m_light) {
        Eva::EmColor c = color;
        c.a = 1.0f;
        m_light->m_diffuse = c;
        m_light->m_diffuse.a = color.a;
    }
}

void DynToonLightSourceEmLight::GetSpecularColor(Eva::EmColor& color) const {
    if (m_light) {
        color = m_light->m_specular;
        color.a = m_light->m_specular.a;
    } else {
        color.Set(0.0f, 0.0f, 0.0f, 1.0f);
    }
}

void DynToonLightSourceEmLight::SetSpecularColor(const Eva::EmColor& color) {
    if (m_light) {
        Eva::EmColor c = color;
        c.a = 1.0f;
        m_light->m_specular = c;
        m_light->m_specular.a = color.a;
    }
}

float DynToonLightSourceEmLight::GetAttenuationStart() const {
    if (m_light) return m_light->m_attenuation_start;
    return 0.0f;
}

void DynToonLightSourceEmLight::SetAttenuationStart(float start) {
    if (m_light) m_light->m_attenuation_start = start;
}

float DynToonLightSourceEmLight::GetAttenuationEnd() const {
    if (m_light) return m_light->m_attenuation_end;
    return 0.0f;
}

void DynToonLightSourceEmLight::SetAttenuationEnd(float end) {
    if (m_light) m_light->m_attenuation_end = end;
}

}  // namespace DynToon
}  // namespace XG
