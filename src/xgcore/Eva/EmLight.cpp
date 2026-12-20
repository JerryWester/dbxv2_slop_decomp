// XG::Eva::EmLight: plain light parameters plus light-group masks.
#include "Eva/EmLight.h"
#include "Eva/EmMotion.h"

#include <cfloat>
#include <cmath>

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
    m_previous = nullptr;
    m_next = nullptr;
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

namespace {

inline float emAbs(float v) {
    union {
        float f;
        unsigned int u;
    } bits;
    bits.f = v;
    bits.u &= 0x7fffffff;
    return bits.f;
}

inline float luminance(const EmColor& color) {
    return ((color.r * 0.299f + color.g * 0.587f) + color.b * 0.114f) * color.a;
}

static __forceinline float maxColorLuminance(const EmLight& light) {
    const float diffuse = luminance(light.m_diffuse);
    const float specular = luminance(light.m_specular);
    return _mm_cvtss_f32(_mm_max_ss(_mm_set_ss(specular), _mm_set_ss(diffuse)));
}

static __forceinline int calcDistanceAttenuation(const EmLight& light, float distance, float radius, float& attenuation) {
    const unsigned int mode = light.m_flag & 7;
    if (mode == 0) {
        attenuation = 1.0f;
        return 1;
    }
    distance -= radius;
    if (mode == 4) {
        distance = _mm_cvtss_f32(_mm_max_ss(_mm_set_ss(distance), _mm_setzero_ps()));
        attenuation = 1.0f / ((distance * distance) * light.m_attenuation_end +
                              (distance * light.m_attenuation_start + light.m_attenuation_c));
    } else {
        if (distance <= light.m_attenuation_start) {
            attenuation = 1.0f;
            return 1;
        }
        if (distance >= light.m_attenuation_end) {
            attenuation = 0.0f;
            return 0;
        }
        const float width = light.m_attenuation_end - light.m_attenuation_start;
        const float offset = distance - light.m_attenuation_start;
        float ratio;
        if (emAbs(width) > FLT_EPSILON) {
            ratio = offset / width;
        } else {
            ratio = offset < FLT_EPSILON ? 1.0f : 0.0f;
        }
        if (mode & 2) ratio *= ratio;
        attenuation = 1.0f - ratio;
    }
    if (attenuation <= 0.0f) return 0;
    return 1;
}

}  // namespace

int EmLight::CalcLuminance(const EmLightTarget& target, float& intensity, float& attenuation) const {
    switch (m_type) {
    case 0:
        intensity = luminance(m_diffuse);
        attenuation = 1.0f;
        break;

    case 1:
    case 3: {
        const unsigned int mode = m_flag & 7;
        if (mode == 0) {
            attenuation = 1.0f;
        } else {
            EmVector offset = target.sphere - m_position;
            const float dist_sq = (offset.y * offset.y + offset.x * offset.x) + offset.z * offset.z;
            if (mode == 4) {
                float d = sqrtf(dist_sq) - target.sphere.w;
                d = _mm_cvtss_f32(_mm_max_ss(_mm_set_ss(d), _mm_setzero_ps()));
                attenuation = 1.0f / ((d * d) * m_attenuation_end +
                                      (d * m_attenuation_start + m_attenuation_c));
            } else {
                const float d = sqrtf(dist_sq) - target.sphere.w;
                if (d <= m_attenuation_start) {
                    attenuation = 1.0f;
                    goto point_lit;
                }
                if (d >= m_attenuation_end) {
                    attenuation = 0.0f;
                    return 0;
                }
                const float width = m_attenuation_end - m_attenuation_start;
                const float offset_d = d - m_attenuation_start;
                float ratio;
                if (emAbs(width) > FLT_EPSILON) {
                    ratio = offset_d / width;
                } else {
                    ratio = offset_d < FLT_EPSILON ? 1.0f : 0.0f;
                }
                if (mode & 2) ratio *= ratio;
                attenuation = 1.0f - ratio;
            }
            if (attenuation <= 0.0f) return 0;
        }
    point_lit:
        intensity = maxColorLuminance(*this) * attenuation;
        break;
    }

    case 2: {
        float cone = 1.0f;
        EmVector offset = target.sphere - m_position;
        const float distance = sqrtf((offset.y * offset.y + offset.x * offset.x) + offset.z * offset.z);
        if (distance != 0.0f)
            offset.v = _mm_mul_ps(offset.v, _mm_set1_ps(1.0f / distance));
        const float dot = (offset.y * m_direction.y + offset.x * m_direction.x) + offset.z * m_direction.z;
        const float outer = cosf(m_outer_cone_angle);
        if (dot <= outer) return 0;
        const float inner = cosf(m_inner_cone_angle);
        const float width = inner - outer;
        if (width > 0.0f && dot < inner)
            cone = (dot - outer) / width;
        if (!calcDistanceAttenuation(*this, distance, target.sphere.w, attenuation))
            return 0;
        attenuation *= cone;
        intensity = maxColorLuminance(*this) * attenuation;
        break;
    }

    default:
        return 0;
    }
    return 1;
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
