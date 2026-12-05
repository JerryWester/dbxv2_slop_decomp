// XG::Eva::EmLight: plain light parameters plus light-group masks.
#include "Eva/EmLight.h"
#include "Eva/EmMotion.h"

namespace XG {
namespace Eva {

EmLight::EmLight() : m_position(0.0f, 0.0f, 0.0f, 1.0f), m_direction(0.0f, -1.0f, 0.0f, 0.0f) {
    m_diffuse.Set(1.0f, 1.0f, 1.0f, 1.0f);
    m_specular.Set(0.0f, 0.0f, 0.0f, 0.0f);
    m_type = 0;
    m_flag = 0;
    m_enable_mask = 0xffffffff;
    m_disable_mask = 0;
    m_attenuation_c = 1.0f;
    m_attenuation_start = 0.0f;
    m_attenuation_end = 0.0f;
    m_inner_cone_angle = 0.0f;
    m_outer_cone_angle = 0.0f;
    m_unk68 = nullptr;
    m_unk70 = nullptr;
}

int EmLight::AssignMotion(const EmMotion* motion) {
    if (!motion || !motion->m_info || motion->m_info->kind != 2) return 0;
    const EmMotionValue* key = motion->m_values->data;
    m_type = motion->m_info->param;
    if (key->flags & 0x10001) SetPosition(key->v0);
    if (key->flags & 0x20002) m_direction = key->v1;
    if (key->flags & 0x40004) SetDiffuseColor(key->color);
    if (key->flags & 0x80008) {
        SetAttenuationRange(key->f[0], key->f[1]);
        SetConeAngle(key->f[2], key->f[3]);
    }
    return 1;
}

int EmLight::IsEnable(unsigned int mask) const {
    return (mask & (m_enable_mask & ~m_disable_mask)) != 0;
}

void EmLight::SetConeAngle(float inner, float outer) {
    m_inner_cone_angle = inner;
    m_outer_cone_angle = outer;
}

void EmLight::SetAttenuationRange(float start, float end) {
    m_attenuation_start = start;
    m_attenuation_end = end;
}

void EmLight::SetDiffuseColor(const EmColor& color) { m_diffuse = color; }
void EmLight::SetPosition(const EmVector& position) { m_position = position; }
void EmLight::SetType(int type) { m_type = type; }
int EmLight::GetType() const { return m_type; }

void EmLight::GetPosition(EmVector& position) const { position = m_position; }
void EmLight::GetDirection(EmVector& direction) const { direction = m_direction; }
void EmLight::GetDiffuseColor(EmColor& color) const { color = m_diffuse; }
float EmLight::GetDiffuseIntensity() const { return m_diffuse.a; }
void EmLight::GetSpecularColor(EmColor& color) const { color = m_specular; }
float EmLight::GetSpecularIntensity() const { return m_specular.a; }
float EmLight::GetAttenuationC() const { return m_attenuation_c; }
float EmLight::GetAttenuationStart() const { return m_attenuation_start; }
float EmLight::GetAttenuationQ() const { return m_attenuation_end; }

void EmLight::GetAttenuationRange(float& start, float& end) const {
    start = m_attenuation_start;
    end = m_attenuation_end;
}

void EmLight::GetAttenuationCLQ(float& c, float& l, float& q) const {
    c = m_attenuation_c;
    l = m_attenuation_start;
    q = m_attenuation_end;
}

float EmLight::GetInnerConeAngle() const { return m_inner_cone_angle; }
float EmLight::GetOuterConeAngle() const { return m_outer_cone_angle; }

void EmLight::GetConeAngle(float& inner, float& outer) const {
    inner = m_inner_cone_angle;
    outer = m_outer_cone_angle;
}

void EmLight::SetFlag(unsigned int flag) { m_flag = flag; }
void EmLight::SetEnableMask(unsigned int mask) { m_enable_mask = mask; }
void EmLight::SetDisableMask(unsigned int mask) { m_disable_mask = mask; }
void EmLight::SetDiffuseIntensity(float intensity) { m_diffuse.a = intensity; }
void EmLight::SetSpecularColor(const EmColor& color) { m_specular = color; }
void EmLight::SetSpecularIntensity(float intensity) { m_specular.a = intensity; }
void EmLight::SetAttenuationC(float c) { m_attenuation_c = c; }
void EmLight::SetAttenuationStart(float start) { m_attenuation_start = start; }
void EmLight::SetAttenuationQ(float q) { m_attenuation_end = q; }

void EmLight::SetAttenuationCLQ(float c, float l, float q) {
    m_attenuation_c = c;
    m_attenuation_start = l;
    m_attenuation_end = q;
}

void EmLight::SetInnerConeAngle(float angle) { m_inner_cone_angle = angle; }
void EmLight::SetOuterConeAngle(float angle) { m_outer_cone_angle = angle; }

}  // namespace Eva
}  // namespace XG
