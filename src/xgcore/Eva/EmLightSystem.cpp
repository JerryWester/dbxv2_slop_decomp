#include "Eva/EmLight.h"
#include "Eva/EmDrawContext.h"
#include "XG/Heap.h"

#include <algorithm>
#include <cmath>
#include <new>

namespace XG {
namespace Eva {

namespace {

constexpr int shader_light_slots = 4;
constexpr unsigned int priority_light = 0x10;

struct SelectedLight {
    const EmLight* light;
    float intensity;
    float attenuation;
};

inline int clampLights(int count) {
    if (count < 1) return 1;
    return count > shader_light_slots ? shader_light_slots : count;
}

// Keeps lights sorted by falling intensity; the weakest one drops out of a full list.
inline void insertLight(SelectedLight* lights, int& count, const int& capacity, const EmLight* light, float intensity,
                        float attenuation) {
    int index = 0;
    for (; index < count; ++index) {
        if (!lights[index].light) break;
        if (intensity >= lights[index].intensity) {
            for (int i = (std::min)(count, capacity - 1); i > index; --i) lights[i] = lights[i - 1];
            break;
        }
    }
    count = count >= capacity ? count : count + 1;
    if (index < capacity) {
        lights[index].intensity = intensity;
        lights[index].attenuation = attenuation;
        lights[index].light = light;
    }
}

// EmLight::IsEnable, inlined.
inline int isEnable(const EmLight* light, unsigned int mask) {
    return (mask & (light->m_enable_mask & ~light->m_disable_mask)) != 0;
}

inline EmVector normalize(const EmVector& v) {
    EmVector r = v;
    const float length = sqrtf((r.x * r.x + r.y * r.y) + r.z * r.z);
    if (length != 0.0f) r.v = _mm_mul_ps(r.v, _mm_set1_ps(1.0f / length));
    return r;
}

inline void setLightDirection(EmShaderContext& shader, const EmVector& direction, unsigned int slot) {
    if (slot <= 3) shader.m_light_direction[slot] = direction;
}

inline void setLightDiffuse(EmShaderContext& shader, const EmColor& color, unsigned int slot) {
    if (slot <= 3) reinterpret_cast<EmColor&>(shader.m_light_diffuse[slot]) = color;
}

inline void setLightSpecular(EmShaderContext& shader, const EmColor& color, unsigned int slot) {
    if (slot <= 3) reinterpret_cast<EmColor&>(shader.m_light_specular[slot]) = color;
}

// Blends color into merged, weighted by the alpha values.
inline void mergeColor(EmColor& merged, const EmColor& color) {
    if (!(color.a > 0.0f)) return;
    const float weight = color.a / (color.a + merged.a);
    if (weight == 0.0f) return;
    const float rest = 1.0f - weight;
    EmColor c;
    c.Set(color.r * weight + merged.r * rest, color.g * weight + merged.g * rest,
          color.b * weight + merged.b * rest, color.a * weight + merged.a * rest);
    merged.r = c.r >= 0.0f ? c.r : 0.0f;
    merged.g = c.g >= 0.0f ? c.g : 0.0f;
    merged.b = c.b >= 0.0f ? c.b : 0.0f;
    merged.a = c.a >= 0.0f ? c.a : 0.0f;
}

}  // namespace

const EmLightSystemDesc EmLightSystem::s_DefaultDesc = {4, 32};

EmLightSystem::EmLightSystem(void* work) {
    const EmLightSystemDesc* desc = work ? static_cast<const EmLightSystemDesc*>(work) : &s_DefaultDesc;
    m_active_count = 0;
    m_capacity = (std::max)(1, desc->virtual_lights);
    m_assigned_count = clampLights(desc->assigned_lights);
    const std::size_t light_bytes = (sizeof(EmLight) * m_capacity + 7) & ~static_cast<std::size_t>(7);
    unsigned char* storage = static_cast<unsigned char*>(xgHeapAlloc(light_bytes + sizeof(EmLight*) * m_capacity, 16));
    m_storage = storage;
    m_lights = new (storage) EmLight[m_capacity];
    m_free_lights = reinterpret_cast<EmLight**>(storage + light_bytes);
    for (int i = 0; i < m_capacity; ++i)
        m_free_lights[i] = &m_lights[i];
    m_first = nullptr;
    m_last = nullptr;
}

EmLightSystem::~EmLightSystem() {
    if (m_storage)
        xgHeapFree(m_storage);
}

void EmLightSystem::Release() { delete this; }

EmLightSystem* EmLightSystem::Instantiate(const char* name, int line, const char* file, void* work) {
    auto* storage = XG::g_heap.Alloc(sizeof(EmLightSystem), 16, name, line, file);
    return storage ? ::new (storage) EmLightSystem(work) : nullptr;
}

EmLight* EmLightSystem::CreateLight() {
    if (m_active_count >= m_capacity)
        return nullptr;
    auto* light = m_free_lights[m_active_count];
    m_free_lights[m_active_count] = nullptr;
    ++m_active_count;
    if (m_last) {
        light->m_previous = m_last;
        m_last->m_next = light;
    } else {
        light->m_previous = nullptr;
        m_first = light;
    }
    light->m_next = nullptr;
    m_last = light;
    return light;
}

void EmLightSystem::ReleaseLight(EmLight* light) {
    if (light->m_previous)
        light->m_previous->m_next = light->m_next;
    else
        m_first = light->m_next;
    if (light->m_next)
        light->m_next->m_previous = light->m_previous;
    else
        m_last = light->m_previous;
    *light = EmLight();
    m_free_lights[--m_active_count] = light;
}

int EmLightSystem::GetVirtualLightMax() const { return m_capacity; }

const EmLight* EmLightSystem::GetVirtualLight(int index) const {
    if (index < 0 || index >= m_capacity)
        return nullptr;
    return m_free_lights[index];
}

void EmLightSystem::AssignLight(const EmLightTarget& target, unsigned int mask) {
    AssignLight(EmDraw::GetInstance()->m_contexts[0], target, mask);
}

void EmLightSystem::AssignLight(EmDrawContext* context, const EmLightTarget& target,
                                unsigned int mask) {
    SelectedLight preferred[shader_light_slots] = {};
    SelectedLight remaining[shader_light_slots] = {};
    int preferred_count = 0;
    int remaining_count = 0;
    for (const EmLight* light = m_first; light; light = light->m_next) {
        if (!isEnable(light, mask)) continue;
        float intensity, attenuation;
        if (!light->CalcLuminance(target, intensity, attenuation)) continue;
        if (light->m_flag & priority_light)
            insertLight(preferred, preferred_count, m_assigned_count, light, intensity, attenuation);
        else
            insertLight(remaining, remaining_count, m_assigned_count, light, intensity, attenuation);
    }
    for (int i = 0; preferred_count < m_assigned_count && i < remaining_count; ++i)
        preferred[preferred_count++] = remaining[i];

    if (!context) context = EmDraw::GetInstance()->m_contexts[0];
    EmShaderContext& shader = context->m_shader_context;
    for (int i = 0; i < preferred_count; ++i) {
        const EmLight* light = preferred[i].light;
        switch (light->m_type) {
        case 0:
            setLightDirection(shader, light->m_direction, i);
            setLightDiffuse(shader, light->m_diffuse, i);
            setLightSpecular(shader, light->m_specular, i);
            break;
        case 1:
        case 2:
        case 3: {
            EmVector direction = normalize(target.sphere - light->m_position);
            EmColor diffuse = light->m_diffuse;
            EmColor specular = light->m_specular;
            diffuse.a *= preferred[i].attenuation;
            specular.a *= preferred[i].attenuation;
            setLightDiffuse(shader, diffuse, i);
            setLightSpecular(shader, specular, i);
            setLightDirection(shader, direction, i);
            break;
        }
        }
    }
    for (int i = preferred_count; i < m_assigned_count; ++i) {
        setLightDiffuse(shader, EmMathConst::cZero, i);
        setLightSpecular(shader, EmMathConst::cZero, i);
    }
}

void EmLightSystem::AssignMergeLight(const EmLightTarget& target, unsigned int mask) {
    AssignMergeLight(EmDraw::GetInstance()->m_contexts[0], target, mask);
}

void EmLightSystem::AssignMergeLight(EmDrawContext* context, const EmLightTarget& target,
                                unsigned int mask) {
    EmVector sum = EmMathConst::vZero;
    EmVector direction = EmMathConst::vZero;
    EmColor diffuse, specular;
    diffuse.Set(0.0f, 0.0f, 0.0f, 0.0f);
    specular.Set(0.0f, 0.0f, 0.0f, 0.0f);
    for (const EmLight* light = m_first; light; light = light->m_next) {
        if (!isEnable(light, mask)) continue;
        float intensity, attenuation;
        if (!light->CalcLuminance(target, intensity, attenuation)) continue;
        switch (light->m_type) {
        case 0:
            direction.v = _mm_mul_ps(light->m_direction.v, _mm_set1_ps(intensity));
            break;
        case 1:
        case 2:
        case 3:
            direction = normalize(target.sphere - light->m_position);
            direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(intensity));
            break;
        }
        sum = sum + direction;
        EmColor light_diffuse = light->m_diffuse;
        EmColor light_specular = light->m_specular;
        light_diffuse.a *= attenuation;
        light_specular.a *= attenuation;
        mergeColor(diffuse, light_diffuse);
        mergeColor(specular, light_specular);
    }
    sum.w = 0.0f;
    const EmVector& zero = EmMathConst::vZero;
    if (sum.x == zero.x && sum.y == zero.y && sum.z == zero.z && sum.w == zero.w) {
        const EmVector& up = EmMathConst::vY;
        direction = EmVector(-up.x, -up.y, -up.z, -up.w);
    } else {
        direction = normalize(sum);
    }

    EmShaderContext& shader = context->m_shader_context;
    setLightDiffuse(shader, diffuse, 0);
    setLightSpecular(shader, specular, 0);
    setLightDirection(shader, direction, 0);
    for (int i = 1; i < m_assigned_count; ++i) {
        setLightDiffuse(shader, EmMathConst::cZero, i);
        setLightSpecular(shader, EmMathConst::cZero, i);
    }
}

}  // namespace Eva
}  // namespace XG
