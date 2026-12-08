#include "Eva/EmLight.h"
#include "Eva/EmDrawContext.h"
#include "XG/Heap.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <utility>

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

void insertLight(SelectedLight* lights, int& count, int capacity, const SelectedLight& entry) {
    int index = 0;
    while (index < count && !(entry.intensity >= lights[index].intensity))
        ++index;
    if (index == capacity)
        return;
    for (int i = (std::min)(count, capacity - 1); i > index; --i)
        lights[i] = lights[i - 1];
    lights[index] = entry;
    if (count < capacity)
        ++count;
}

EmVector normalizeLightDirection(EmVector direction) {
    const float length = sqrtf((direction.y * direction.y + direction.x * direction.x) + direction.z * direction.z);
    if (length != 0.0f)
        direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(1.0f / length));
    return direction;
}

EmVector lightDirection(const EmLight& light, const EmLightTarget& target) {
    if (light.m_type == 0)
        return light.m_direction;
    return normalizeLightDirection(target.sphere - light.m_position);
}

void mergeColor(EmVector& accumulated, const EmColor& color, float attenuation) {
    const float intensity = color.a * attenuation;
    if (!(intensity > 0.0f))
        return;
    const float weight = intensity / (intensity + accumulated.w);
    if (weight == 0.0f)
        return;
    const auto value = _mm_setr_ps(color.r, color.g, color.b, intensity);
    const auto weighted = _mm_mul_ps(value, _mm_set1_ps(weight));
    const auto previous = _mm_mul_ps(accumulated.v, _mm_set1_ps(1.0f - weight));
    accumulated.v = _mm_max_ps(_mm_add_ps(weighted, previous), _mm_setzero_ps());
}

}  // namespace

const EmLightSystemDesc EmLightSystem::s_DefaultDesc = {4, 32};

EmLightSystem::EmLightSystem(void* work)
    : m_storage(nullptr), m_active_count(0), m_lights(nullptr), m_free_lights(nullptr),
      m_first(nullptr), m_last(nullptr) {
    const auto& desc = work ? *static_cast<const EmLightSystemDesc*>(work) : s_DefaultDesc;
    m_capacity = (std::max)(1, desc.virtual_lights);
    m_assigned_count = (std::max)(1, (std::min)(shader_light_slots, desc.assigned_lights));
    const auto light_bytes = static_cast<std::size_t>(m_capacity) * sizeof(EmLight);
    m_storage = xgHeapAlloc(light_bytes + static_cast<std::size_t>(m_capacity) * sizeof(EmLight*), 16);
    if (!m_storage) {
        m_capacity = 0;
        return;
    }
    m_lights = new (m_storage) EmLight[m_capacity];
    m_free_lights = reinterpret_cast<EmLight**>(static_cast<unsigned char*>(m_storage) + light_bytes);
    for (int i = 0; i < m_capacity; ++i)
        m_free_lights[i] = m_lights + i;
}

EmLightSystem::EmLightSystem(const EmLightSystem& other)
    : m_storage(nullptr), m_active_count(0), m_capacity(0), m_assigned_count(other.m_assigned_count),
      m_lights(nullptr), m_free_lights(nullptr), m_first(nullptr), m_last(nullptr) {
    *this = other;
}

EmLightSystem& EmLightSystem::operator=(const EmLightSystem& other) {
    if (this != &other) {
        EmLightSystemDesc desc{other.m_assigned_count, other.m_capacity};
        EmLightSystem copy(&desc);
        if (other.m_capacity && !copy.m_storage)
            return *this;
        copy.m_capacity = other.m_capacity;
        copy.m_active_count = other.m_active_count;
        const auto remap = [&](const EmLight* light) {
            return light ? copy.m_lights + (light - other.m_lights) : nullptr;
        };
        for (int i = 0; i < other.m_capacity; ++i) {
            copy.m_lights[i] = other.m_lights[i];
            copy.m_lights[i].m_previous = remap(other.m_lights[i].m_previous);
            copy.m_lights[i].m_next = remap(other.m_lights[i].m_next);
            copy.m_free_lights[i] = remap(other.m_free_lights[i]);
        }
        copy.m_first = remap(other.m_first);
        copy.m_last = remap(other.m_last);

        std::swap(m_storage, copy.m_storage);
        std::swap(m_active_count, copy.m_active_count);
        std::swap(m_capacity, copy.m_capacity);
        std::swap(m_assigned_count, copy.m_assigned_count);
        std::swap(m_lights, copy.m_lights);
        std::swap(m_free_lights, copy.m_free_lights);
        std::swap(m_first, copy.m_first);
        std::swap(m_last, copy.m_last);
    }
    return *this;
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

__declspec(noinline) void EmLightSystem::AssignLight(EmDrawContext* context, const EmLightTarget& target,
                                                   unsigned int mask) {
    SelectedLight preferred[shader_light_slots]{};
    SelectedLight remaining[shader_light_slots]{};
    int preferred_count = 0;
    int remaining_count = 0;
    for (auto* light = m_first; light; light = light->m_next) {
        SelectedLight entry{light, 0.0f, 0.0f};
        if (!(mask & (light->m_enable_mask & ~light->m_disable_mask)) ||
            !light->CalcLuminance(target, entry.intensity, entry.attenuation))
            continue;
        if (light->m_flag & priority_light)
            insertLight(preferred, preferred_count, m_assigned_count, entry);
        else
            insertLight(remaining, remaining_count, m_assigned_count, entry);
    }
    for (int i = 0; i < remaining_count && preferred_count < m_assigned_count; ++i)
        preferred[preferred_count++] = remaining[i];

    if (!context)
        context = EmDraw::GetInstance()->m_contexts[0];
    auto& shader = context->m_shader_context;
    for (int i = 0; i < preferred_count; ++i) {
        const auto& entry = preferred[i];
        const auto& light = *entry.light;
        EmVector diffuse, specular;
        diffuse.v = light.m_diffuse.v;
        specular.v = light.m_specular.v;
        if (light.m_type != 0) {
            diffuse.w *= entry.attenuation;
            specular.w *= entry.attenuation;
        }
        shader.m_light_direction[i] = lightDirection(light, target);
        shader.m_light_diffuse[i] = diffuse;
        shader.m_light_specular[i] = specular;
    }
    for (int i = preferred_count; i < m_assigned_count; ++i) {
        shader.m_light_diffuse[i].v = EmMathConst::cZero.v;
        shader.m_light_specular[i].v = EmMathConst::cZero.v;
    }
}

void EmLightSystem::AssignMergeLight(const EmLightTarget& target, unsigned int mask) {
    AssignMergeLight(EmDraw::GetInstance()->m_contexts[0], target, mask);
}

__declspec(noinline) void EmLightSystem::AssignMergeLight(EmDrawContext* context, const EmLightTarget& target,
                                                        unsigned int mask) {
    EmVector direction = EmMathConst::vZero;
    EmVector diffuse(0.0f, 0.0f, 0.0f, 0.0f);
    EmVector specular(0.0f, 0.0f, 0.0f, 0.0f);
    for (auto* light = m_first; light; light = light->m_next) {
        float intensity, attenuation;
        if (!(mask & (light->m_enable_mask & ~light->m_disable_mask)) ||
            !light->CalcLuminance(target, intensity, attenuation))
            continue;
        direction.v = _mm_add_ps(direction.v, _mm_mul_ps(lightDirection(*light, target).v, _mm_set1_ps(intensity)));
        mergeColor(diffuse, light->m_diffuse, attenuation);
        mergeColor(specular, light->m_specular, attenuation);
    }
    direction.w = 0.0f;
    if (direction.x == 0.0f && direction.y == 0.0f && direction.z == 0.0f)
        direction.Set(-EmMathConst::vY.x, -EmMathConst::vY.y, -EmMathConst::vY.z, -EmMathConst::vY.w);
    else
        direction = normalizeLightDirection(direction);

    auto& shader = context->m_shader_context;
    shader.m_light_diffuse[0] = diffuse;
    shader.m_light_specular[0] = specular;
    shader.m_light_direction[0] = direction;
    for (int i = 1; i < m_assigned_count; ++i) {
        shader.m_light_diffuse[i].v = EmMathConst::cZero.v;
        shader.m_light_specular[i].v = EmMathConst::cZero.v;
    }
}

}  // namespace Eva
}  // namespace XG
