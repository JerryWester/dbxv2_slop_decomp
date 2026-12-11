// XG::Game::Common::LightingInterface: light groups, hemisphere ambient,
// rim colour and the screen-space point lights of the scene.
#define XG_NO_INLINE_RELEASE_UNLIT
#include "Game/Common/LightingInterface.h"
#include "Game/Common/SceneDynToonLightManager.h"
#include "Game/Common/SceneSSPLManager.h"
#include "DynToon/DynToonLightSource.h"
#include "DynToon/DynToonPropertyBundle.h"
#include "DynToon/DynToonUtil.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmLight.h"
#include "XG/Heap.h"
#include <float.h>
#include <math.h>
#include <string.h>

namespace XG {

template class Singleton<Game::Common::LightingInterface>;

namespace Game {
namespace Common {

static inline void releaseLightingData(unsigned char*& data, unsigned int& size) {
    XG_SAFE_DELETE_ARRAY(data);
    size = 0;
}

static inline int lightingDataValid(unsigned int size, const void* data) {
    return (size > 0) & (data != nullptr);
}

static __forceinline void blendCharaColor(Eva::EmColor& dst, const Eva::EmColor& src_in, float atten) {
    Eva::EmColor src = src_in;
    float a = src.a * atten;
    if (a <= 0.0f) return;
    float w = a / (a + dst.a);
    if (w == 0.0f) return;
    float inv = 1.0f - w;
    float r = dst.r * inv + src.r * w;
    float g = dst.g * inv + src.g * w;
    float b = dst.b * inv + src.b * w;
    float na = dst.a * inv + a * w;
    if (r < 0.0f) dst.r = 0.0f; else dst.r = r;
    if (g < 0.0f) dst.g = 0.0f; else dst.g = g;
    if (b < 0.0f) dst.b = 0.0f; else dst.b = b;
    if (na < 0.0f) dst.a = 0.0f; else dst.a = na;
}

static inline Eva::EmVector normalizeVec3(const Eva::EmVector& v) {
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len != 0.0f) {
        float inv = 1.0f / len;
        Eva::EmVector out;
        out.v = _mm_mul_ps(v.v, _mm_set1_ps(inv));
        return out;
    }
    return v;
}

LightingInterface::LightingInterface()
    : m_config(0),
      m_light_system(nullptr),
      m_main_chara_light(nullptr),
      m_sspl_list(),
      m_rim_color(Eva::EmMathConst::vOne),
      m_rim_front(0.0f),
      m_rim_back(1.0f),
      m_resource(nullptr),
      m_chara_bundle(nullptr),
      m_chara_light_ids(),
      m_unlit_bundle(nullptr),
      m_monitor(0) {
}

LightingInterface::~LightingInterface() {
    Finalize();
}

Eva::EmLight* LightingInterface::AddLight(int group, unsigned int enable_mask, unsigned int param) {
    Eva::EmLight* light = nullptr;
    if (m_light_system != nullptr) {
        MonitorLock lock(m_monitor);
        light = m_light_system->CreateLight();
        if (light != nullptr) {
            if (enable_mask == 0) {
                enable_mask = getLightAttribute(group);
            }
            if (group == 2) {
                SSPLEntry entry;
                entry.enabled = 0;
                entry.light = light;
                entry.unk08 = static_cast<int>(param);
                entry.sspl_id = -1;
                if ((enable_mask & 2) != 0) {
                    SceneSSPLManager* sspl = SceneSSPLManager::GetInstancePtr();
                    if (sspl != nullptr) {
                        entry.sspl_id = sspl->CreateAddLightSource();
                        entry.enabled = 1;
                    }
                }
                m_sspl_list.push_back(entry);
                light->m_disable_mask = 2;
            }
            light->m_enable_mask = enable_mask;
        }
    }
    return light;
}

void LightingInterface::Apply(Eva::EmDrawContext* context, int group, const Eva::EmVector& target,
                              unsigned int id, unsigned int filter) {
    Eva::EmShaderContext* sc = context->GetShaderContext();
    switch (group) {
        case 0:
            assignLightChara(context, target, id, filter);
            break;
        case 3:
            assignLightCharaForVFX(context);
            break;
        default:
            if (m_light_system != nullptr) {
                Eva::EmLightTarget lt = { target };
                m_light_system->AssignMergeLight(context, lt, 1u << group);
            }
            break;
    }
    sc->SetHemiSphereUpperColor(m_hemispheres[group].upper);
    sc->SetHemiSphereMiddleColor(m_hemispheres[group].middle);
    sc->SetHemiSphereLowerColor(m_hemispheres[group].lower);
    if (m_config == 0) {
        sc->ApplyLightVectorParameter();
        sc->ApplyLightColorParameter();
    }
}

void LightingInterface::End() {
    SceneDynToonLightManager::GetInstancePtr()->ReleaseUnlitLightSource();
    DynToon::DynToonUtil::ReleasePropertyBundle(m_unlit_bundle);
    m_unlit_bundle = nullptr;

    for (unsigned int i = 0; i < m_chara_light_ids.size(); ++i) {
        SceneDynToonLightManager::GetInstancePtr()->RemoveLightSource(m_chara_light_ids[i]);
    }
    std::vector<int>().swap(m_chara_light_ids);

    SceneSSPLManager* sspl = SceneSSPLManager::GetInstancePtr();
    if (sspl != nullptr) {
        for (std::list<SSPLEntry>::iterator it = m_sspl_list.begin(); it != m_sspl_list.end(); ++it) {
            if (it->sspl_id >= 0) {
                sspl->RemoveLightSource(it->sspl_id);
            }
        }
    }
    std::list<SSPLEntry>().swap(m_sspl_list);

    DynToon::DynToonUtil::ReleasePropertyBundle(m_chara_bundle);
    m_chara_bundle = nullptr;
}

void LightingInterface::Initialize(const InitConfig& config) {
    Finalize();
    m_config = config.value;
    m_light_system = Eva::EmLightSystem::Instantiate(nullptr, -1, nullptr, nullptr);
    for (int i = 0; i < 4; ++i) {
        m_hemispheres[i].upper.Set(0.8f, 0.8f, 0.8f, 1.0f);
        m_hemispheres[i].middle.Set(0.5f, 0.5f, 0.5f, 1.0f);
        m_hemispheres[i].lower.Set(0.2f, 0.2f, 0.2f, 1.0f);
    }
    m_rim_color = Eva::EmMathConst::vOne;
    m_rim_front = 0.0f;
    m_rim_back = 1.0f;
    m_resource = XG_NEW LightingResource;
}

void LightingInterface::RemoveLight(Eva::EmLight* light) {
    if (light == nullptr) return;
    if (m_light_system == nullptr) return;
    MonitorLock lock(m_monitor);
    if (light == m_main_chara_light) {
        m_main_chara_light = nullptr;
    } else {
        for (std::list<SSPLEntry>::iterator it = m_sspl_list.begin(); it != m_sspl_list.end(); ++it) {
            if (it->light == light) {
                SceneSSPLManager* sspl = SceneSSPLManager::GetInstancePtr();
                if (sspl != nullptr && it->sspl_id >= 0) {
                    sspl->RemoveLightSource(it->sspl_id);
                }
                m_sspl_list.erase(it);
                break;
            }
        }
    }
    m_light_system->ReleaseLight(light);
}

void LightingInterface::Start() {
    if (!m_resource->IsValid()) return;
    End();
    unsigned int ctx_num = Eva::EmDraw::GetInstance()->GetContextNum();
    SceneDynToonLightManager* mgr = SceneDynToonLightManager::GetInstancePtr();
    const void* emb = m_resource->Get(0);
    m_chara_bundle = DynToon::DynToonUtil::CreateDynTRUCFromEmb(emb, -1, 1);
    for (unsigned int i = 0; i < ctx_num; ++i) {
        int id = mgr->CreateAddLightSourceBasicFromDynTRUC(m_chara_bundle->GetDynToonRUController());
        DynToon::IDynToonLightSource* src = mgr->GetLightSource(id);
        if (src != nullptr) {
            src->GetDynToonRUController()->SetMainCluster(0);
            src->SetPosition(Eva::EmMathConst::vW);
            src->SetAttenuationStart(10.0f);
            src->SetAttenuationEnd(15.0f);
            src->SetBaseAlpha(1.0f);
            src->SetBlendAlpha(0.5f);
            m_chara_light_ids.push_back(id);
        }
    }
    m_unlit_bundle = DynToon::DynToonUtil::CreateDynTRUCFromEmb(emb, 0, 1);
    mgr->CreateUnlitLightSource(m_unlit_bundle->GetDynToonRUController());
}

void LightingInterface::Update() {
    SceneSSPLManager* sspl = SceneSSPLManager::GetInstancePtr();
    if (sspl == nullptr) return;
    for (std::list<SSPLEntry>::iterator it = m_sspl_list.begin(); it != m_sspl_list.end(); ++it) {
        if (it->sspl_id >= 0) {
            Eva::EmLight* light = it->light;
            SSPLSource* src = sspl->GetLightSource(it->sspl_id);
            if (src != nullptr && light != nullptr) {
                src->enable = it->enabled;
                src->position = light->m_position;
                src->color = light->m_diffuse;
                src->color.a *= 0.4f;
                src->range_start = light->m_attenuation_start;
                src->range_end = light->m_attenuation_end;
            }
        }
    }
}

void LightingInterface::assignLightChara(Eva::EmDrawContext* context, const Eva::EmVector& target,
                                         unsigned int id, unsigned int filter) {
    Eva::EmShaderContext* sc = context->GetShaderContext();
    if (m_main_chara_light != nullptr) {
        Eva::EmVector dir = m_main_chara_light->m_direction;
        sc->SetLightDirection(0, dir);
        Eva::EmVector color;
        color = *reinterpret_cast<const Eva::EmVector*>(&m_main_chara_light->m_diffuse);
        sc->SetLightDiffuseColor(0, color);
        color = *reinterpret_cast<const Eva::EmVector*>(&m_main_chara_light->m_specular);
        sc->SetLightSpecularColor(0, color);
    }
    sc->SetLightRimColor(m_rim_color);
    sc->SetLightRimColorParam(m_rim_front, m_rim_back);

    if (id >= m_chara_light_ids.size()) return;
    DynToon::IDynToonLightSource* src =
        SceneDynToonLightManager::GetInstancePtr()->GetLightSource(m_chara_light_ids[id]);

    Eva::EmVector pos = Eva::EmMathConst::vW;
    Eva::EmColor diff = Eva::EmMathConst::cZero;
    Eva::EmColor spec = Eva::EmMathConst::cZero;
    Eva::EmColor rim = Eva::EmMathConst::cOne;
    float att_start = 0.0f;
    float att_end = 0.0f;
    float max_lum = 0.0f;

    for (std::list<SSPLEntry>::iterator it = m_sspl_list.begin(); it != m_sspl_list.end(); ++it) {
        if (filter != 0 && static_cast<unsigned int>(it->unk08) != filter) continue;
        Eva::EmLight* light = it->light;
        if (((light->m_enable_mask & ~light->m_disable_mask) & 1) == 0) continue;
        float lum, atten;
        if (!calcLuminance(lum, atten, light, target)) continue;
        if (lum <= FLT_EPSILON) continue;

        float w = lum / (lum + max_lum);
        Eva::EmVector delta = light->m_position - pos;
        pos.v = _mm_add_ps(pos.v, _mm_mul_ps(delta.v, _mm_set1_ps(w)));
        float inv = 1.0f - w;
        att_start = inv * att_start + w * light->m_attenuation_start;
        att_end = inv * att_end + w * light->m_attenuation_end;

        blendCharaColor(diff, light->m_diffuse, atten);
        blendCharaColor(spec, light->m_specular, atten);
        if (lum > max_lum) max_lum = lum;
    }

    rim = *reinterpret_cast<const Eva::EmColor*>(&m_rim_color);
    if (max_lum > 0.2f) {
        float t = max_lum - 0.2f;
        if (t > 1.0f) t = 1.0f;
        Eva::EmVector dir;
        sc->GetLightDirection(dir, 0);
        Eva::EmVector to_target = normalizeVec3(target - pos);
        Eva::EmVector blended;
        blended.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(to_target.v, dir.v), _mm_set1_ps(t)), dir.v);
        dir = normalizeVec3(blended);
        sc->SetLightDirection(0, dir);
    }

    src->SetPosition(pos);
    src->SetDiffuseColor(diff);
    src->SetSpecularColor(spec);
    src->SetAttenuationStart(att_start);
    src->SetAttenuationEnd(att_end);
    src->SetRimColor(rim);
    float blend = diff.a * 0.5f;
    if (blend < 0.0f) blend = 0.0f;
    else if (blend > 1.0f) blend = 1.0f;
    src->SetBlendAlpha(blend);
}

void LightingInterface::assignLightCharaForVFX(Eva::EmDrawContext* context) {
    Eva::EmShaderContext* sc = context->GetShaderContext();
    if (m_main_chara_light != nullptr) {
        Eva::EmVector dir = m_main_chara_light->m_direction;
        sc->SetLightDirection(0, dir);
        Eva::EmVector color;
        color = *reinterpret_cast<const Eva::EmVector*>(&m_main_chara_light->m_diffuse);
        sc->SetLightDiffuseColor(0, color);
        color = *reinterpret_cast<const Eva::EmVector*>(&m_main_chara_light->m_specular);
        sc->SetLightSpecularColor(0, color);
    }
}

int LightingInterface::calcLuminance(float& lum, float& atten, const Eva::EmLight* light,
                                     const Eva::EmVector& target) {
    Eva::EmVector diff = target - light->m_position;
    float dist = sqrtf(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z) - 1.0f;
    float a = 1.0f;
    if (dist > light->m_attenuation_start) {
        if (dist >= light->m_attenuation_end) {
            a = 0.0f;
        } else {
            a = 1.0f - (dist - light->m_attenuation_start) / (light->m_attenuation_end - light->m_attenuation_start);
        }
    }
    atten = a;
    if (atten <= 0.0f) return 0;

    Eva::EmColor d = light->m_diffuse;
    Eva::EmColor s = light->m_specular;
    float d_lum = (d.r * 0.299f + d.g * 0.587f + d.b * 0.114f) * d.a;
    float s_lum = (s.r * 0.299f + s.g * 0.587f + s.b * 0.114f) * s.a;
    float max_c = (d_lum < s_lum) ? s_lum : d_lum;
    lum = max_c * atten;
    return 1;
}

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
    unsigned int attributes[4];
    attributes[0] = 0;
    attributes[1] = 6;
    attributes[2] = 7;
    attributes[3] = 0;
    return attributes[group];
}

LightingResource::LightingResource() {
    m_entries[0].data = nullptr;
    m_entries[0].size = 0;
}

LightingResource::~LightingResource() {
    releaseLightingData(m_entries[0].data, m_entries[0].size);
}

const void* LightingResource::Get(unsigned int index) const {
    if (index < kNum && lightingDataValid(m_entries[0].size, m_entries[0].data)) {
        return m_entries[index].data;
    }
    return nullptr;
}

int LightingResource::IsValid() const {
    return lightingDataValid(m_entries[0].size, m_entries[0].data);
}

void LightingResource::Release() {
    releaseLightingData(m_entries[0].data, m_entries[0].size);
}

int LightingResource::Set(const void* data, unsigned int size, unsigned int index) {
    if (!data || !size || index >= kNum) return 0;
    const size_t entry_index = index;
    unsigned char* copy = XG_NEW unsigned char[size];
    if (!copy) return 0;
    memcpy(copy, data, size);
    m_entries[entry_index].data = copy;
    m_entries[entry_index].size = size;
    return 1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
