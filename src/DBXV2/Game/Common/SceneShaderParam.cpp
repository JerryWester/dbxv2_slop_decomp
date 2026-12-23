// XG::Game::Common::SceneShaderParam
#include "XG/Heap.h"
#include <string.h>
#include <string>
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/GameRenderPassStateMgr.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SceneShaderParam.h"
#include "Game/Common/System/RenderSettings.h"
#include "Eva/EmLight.h"
#include "PostFx/PostFxInterface.h"
#include "PostFx/PostFxState.h"

// Retail calls the constructor out of line.
namespace std {
extern template basic_string<char>::basic_string(const char*);
}

namespace XG {
namespace Game {
namespace Common {

static inline float Mix(float from, float to, float rate) { return (to - from) * rate + from; }

static inline Eva::EmTuple Mix(const Eva::EmTuple& from, const Eva::EmTuple& to, float rate) {
    Eva::EmTuple out;
    out.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(to.v, from.v), _mm_set1_ps(rate)), from.v);
    return out;
}

SceneShaderParam::SceneShaderParam() : m_banks(nullptr), m_set(nullptr), m_changed(0) {
    m_banks = new (nullptr, -1, nullptr) SceneShaderParamBank[BANK_NUM];
    m_set = new (nullptr, -1, nullptr) SceneShaderParamSet;
    Reset();
}

inline SceneShaderParam::~SceneShaderParam() {
    Reset();
    if (m_banks != nullptr) {
        delete[] m_banks;
        m_banks = nullptr;
    }
    if (m_set != nullptr) {
        delete m_set;
        m_set = nullptr;
    }
}

static inline std::string GetMagic(const void* file) {
    char text[5];
    text[4] = 0;
    memcpy(text, file, 4);
    return std::string(text);
}

void SceneShaderParam::Load(const SceneShaderParamFile* file, unsigned int bank) {
    if (bank >= BANK_NUM || file == nullptr || m_banks == nullptr) return;
    const std::string magic = GetMagic(file);
    if (magic == "#SPE" || magic == "#SPX") {
        const unsigned int num = file->m_record_num;
        if (num < SceneShaderParamBank::RECORD_NUM) {
            m_banks[bank].m_record_num = num;
            const char* record = reinterpret_cast<const char*>(file) + file->m_record_offset;
            const size_t size = file->m_record_size;
            if (size <= sizeof(SceneShaderParamRecord)) {
                for (unsigned int i = 0; i < num; ++i) {
                    memcpy(&m_banks[bank].m_records[i], record, size);
                    record += size;
                }
                if (magic == "#SPX") LoadSets(file, bank);
            }
        }
    }
}

void SceneShaderParamSet::Clear() { Reset(); }

void SceneShaderParamBank::Clear() {
    m_info.Clear();
    for (int i = 0; i < RECORD_NUM; ++i) m_records[i].Clear();
    for (int i = 0; i < SET_NUM; ++i) m_sets[i].Reset();
    m_record_num = 0;
    m_set_num = 0;
}

void SceneShaderParam::ClearBank(unsigned int bank) { ResetBank(bank); }

void SceneShaderParam::ClearBanks() { ResetBanks(); }

void SceneShaderParam::Clear() { Reset(); }

SceneShaderParamRecord* SceneShaderParam::GetWork(unsigned int index) { return &m_work[index]; }

SceneShaderParam::LayerRates SceneShaderParam::GetLayerRates() const {
    LayerRates rates;
    const unsigned int num = m_set->m_layer_num;
    rates.m_num = num;
    for (unsigned int i = 0; i < num; ++i) rates.m_rates[i] = m_set->m_layers[i].m_rate;
    return rates;
}

SceneShaderParamRecord* SceneShaderParam::FindLayerRecord(int id, int bank) {
    if (bank < BANK_NUM && m_banks != nullptr) {
        if (m_banks[bank].m_record_num == 0) return nullptr;
        for (unsigned int i = 0; i < m_banks[bank].m_record_num; ++i) {
            if (m_banks[bank].m_records[i].m_id == id) return &m_banks[bank].m_records[i];
        }
    }
    return nullptr;
}

const SceneShaderParamRecord* SceneShaderParam::FindRecord(int id, unsigned int bank) {
    if (bank >= BANK_NUM) return nullptr;
    const SceneShaderParamRecord* record = nullptr;
    const unsigned int num = m_banks[bank].m_record_num;
    for (unsigned int i = 0; i < num; ++i) {
        if (m_banks[bank].m_records[i].m_id == id) {
            record = &m_banks[bank].m_records[i];
            break;
        }
    }
    return record;
}

void SceneShaderParam::StartSet(int id, int flags, unsigned int bank, unsigned int screen) {
    if (bank < BANK_NUM && m_banks != nullptr) {
        const unsigned int num = m_banks[bank].m_set_num;
        for (unsigned int i = 0; i < num; ++i) {
            const SceneShaderParamSet& set = m_banks[bank].m_sets[i];
            if (set.m_id == id) {
                StartSet(set, flags, screen);
                break;
            }
        }
    }
}

static inline PostFx::PostFxStateMgrYebis* GetPostFxStates() {
    PostFx::PostFxStateMgrYebis* states;
    if (!GameRenderPass::GetInstancePtr()->IsPostFxInitialized()) {
        states = nullptr;
    } else {
        PostFx::PostFxInterface* postfx = PostFx::PostFxInterface::GetInstancePtr();
        states = postfx == nullptr ? nullptr : postfx->GetYebisPostFxStateMgr();
    }
    return states;
}

void SceneShaderParam::ApplyToAll(int id, unsigned int parts, unsigned int bank) {
    if (m_banks != nullptr && parts != 0) {
        const SceneShaderParamRecord* record = FindRecord(id, bank);
        if (record != nullptr) {
            unsigned int i = 0;
            PostFx::PostFxStateMgrYebis* states = GetPostFxStates();
            for (; i < states->m_screen_num; ++i) Apply(record, parts, i);
        }
    }
}

void SceneShaderParam::ApplyToCurrent(int id, unsigned int parts, unsigned int bank) {
    if (m_banks != nullptr && parts != 0) {
        const SceneShaderParamRecord* record = FindRecord(id, bank);
        if (record != nullptr) {
            Apply(record, parts, GameRenderPass::GetInstancePtr()->GetGRPStateMgr()->GetScreenCurrentScreenIndex());
        }
    }
}

void SceneShaderParam::ApplyToScreen(int id, unsigned int screen, unsigned int parts, unsigned int bank) {
    ApplyLayer(id, screen, parts, bank);
}

void SceneShaderParam::Update() {
    SceneShaderParamSet* layers = m_set;
    if (layers == nullptr || m_banks == nullptr) return;
    if (layers->m_layer_num > 1) {
        const unsigned int num = layers->m_layer_num;
        for (unsigned int i = 0; i < num; ++i) {
            if (layers->m_layers[i].Advance()) m_changed = 1;
        }
        if (m_changed) {
            const SceneShaderParamSet* set = m_set;
            const SceneShaderParamRecord* first = FindLayerRecord(set->m_layers[0].m_id, set->m_layers[0].m_bank);
            if (first != nullptr) {
                SceneShaderParamRecord record;
                record = *first;
                for (unsigned int i = 1; i < set->m_layer_num; ++i) {
                    const SceneShaderParamLayer& layer = set->m_layers[i];
                    const SceneShaderParamRecord* other = LookUpLayerRecord(layer.m_id, layer.m_bank);
                    if (other != nullptr && layer.m_enable == 1) Blend(record, *other, layer.m_rate, layer.m_parts);
                }
                Apply(&record, set->m_layers[0].m_parts, m_set->m_screen);
            }
        }
    } else if (layers->m_layer_num == 1) {
        if (m_changed) {
            const SceneShaderParamLayer& layer = layers->m_layers[0];
            ApplyLayer(layer.m_id, layers->m_screen, layer.m_parts, layer.m_bank);
        }
    }
    m_changed = 0;
}

static void MixColor(Eva::EmColor& color, const Eva::EmColor& to, float rate) {
    if (rate == 0.0f) return;
    const float r = __max(rate * to.r + (1.0f - rate) * color.r, 0.0f);
    const float g = __max(rate * to.g + (1.0f - rate) * color.g, 0.0f);
    const float b = __max(rate * to.b + (1.0f - rate) * color.b, 0.0f);
    color.a = __max(rate * to.a + (1.0f - rate) * color.a, 0.0f);
    color.b = b;
    color.g = g;
    color.r = r;
}

static void MixColor(unsigned int& color, const unsigned int& to, float rate) {
    if (rate == 0.0f) return;
    const float scale = 1.0f / 255.0f;
    const float rest = 1.0f - rate;
    const float a = (color >> 24) * scale * rest + (to >> 24) * scale * rate;
    const float r = (color >> 16 & 0xff) * scale * rest + (to >> 16 & 0xff) * scale * rate;
    const float g = (color >> 8 & 0xff) * scale * rest + (to >> 8 & 0xff) * scale * rate;
    const float b = (color & 0xff) * scale * rest + (to & 0xff) * scale * rate;
    const unsigned int red = Eva::EmColor32::ToByte(r);
    const unsigned int green = Eva::EmColor32::ToByte(g);
    const unsigned int blue = Eva::EmColor32::ToByte(b);
    const unsigned int alpha = Eva::EmColor32::ToByte(a);
    color = ((((red << 8) | green) << 8 | blue) & 0xffffff) | (alpha << 24);
}

void SceneShaderParam::Blend(SceneShaderParamRecord& out, const SceneShaderParamRecord& to, float rate,
                             unsigned int parts) {
    if (parts == 0) return;
    out.m_clear_color = Mix(out.m_clear_color, to.m_clear_color, rate);
    if (parts & PART_LIGHT) {
        for (int i = 0; i < 2; ++i) {
            out.m_light_dir[i] = Mix(out.m_light_dir[i], to.m_light_dir[i], rate);
            out.m_light_diffuse[i] = Mix(out.m_light_diffuse[i], to.m_light_diffuse[i], rate);
            out.m_light_specular[i] = Mix(out.m_light_specular[i], to.m_light_specular[i], rate);
        }
        out.m_hemi_upper = Mix(out.m_hemi_upper, to.m_hemi_upper, rate);
        out.m_hemi_middle = Mix(out.m_hemi_middle, to.m_hemi_middle, rate);
        out.m_hemi_lower = Mix(out.m_hemi_lower, to.m_hemi_lower, rate);
        out.m_rim_color = Mix(out.m_rim_color, to.m_rim_color, rate);
    }
    if (parts & PART_BG_LIGHT) {
        out.m_bg_light_dir = Mix(out.m_bg_light_dir, to.m_bg_light_dir, rate);
        out.m_bg_light_diffuse = Mix(out.m_bg_light_diffuse, to.m_bg_light_diffuse, rate);
        out.m_bg_light_specular = Mix(out.m_bg_light_specular, to.m_bg_light_specular, rate);
        out.m_bg_hemi_upper = Mix(out.m_bg_hemi_upper, to.m_bg_hemi_upper, rate);
        out.m_bg_hemi_middle = Mix(out.m_bg_hemi_middle, to.m_bg_hemi_middle, rate);
        out.m_bg_hemi_lower = Mix(out.m_bg_hemi_lower, to.m_bg_hemi_lower, rate);
        out.m_amb_ocl_color = Mix(out.m_amb_ocl_color, to.m_amb_ocl_color, rate);
    }
    if (parts & PART_FOG) {
        out.m_fog_near = Mix(out.m_fog_near, to.m_fog_near, rate);
        out.m_fog_far = Mix(out.m_fog_far, to.m_fog_far, rate);
        out.m_fog_color.v = _mm_add_ps(out.m_fog_color.v, _mm_mul_ps(_mm_set1_ps(rate), _mm_sub_ps(to.m_fog_color.v, out.m_fog_color.v)));
        out.m_fog_unk20.v = _mm_add_ps(out.m_fog_unk20.v, _mm_mul_ps(_mm_set1_ps(rate), _mm_sub_ps(to.m_fog_unk20.v, out.m_fog_unk20.v)));
    }
    if (parts & PART_HEIGHT_FOG) {
        for (int i = 0; i < 4; ++i) out.m_height_fog[i] = Mix(out.m_height_fog[i], to.m_height_fog[i], rate);
    }
    if (parts & PART_COLOR_FILTER) {
        for (int i = 0; i < 14; ++i) out.m_color_filter[i] = Mix(out.m_color_filter[i], to.m_color_filter[i], rate);
        MixColor(out.m_postfx_ub0, to.m_postfx_ub0, rate);
    }
    if (parts & PART_DEPTH_FACTOR) {
        out.m_depth_factor_near = Mix(out.m_depth_factor_near, to.m_depth_factor_near, rate);
        out.m_postfx_u2c = Mix(out.m_postfx_u2c, to.m_postfx_u2c, rate);
        out.m_depth_factor_mode = static_cast<short>(Mix(static_cast<float>(out.m_depth_factor_mode), static_cast<float>(to.m_depth_factor_mode), rate));
        out.m_postfx_u34 = static_cast<short>(Mix(static_cast<float>(out.m_postfx_u34), static_cast<float>(to.m_postfx_u34), rate));
    }
    if (parts & PART_GLARE) {
        out.m_postfx_u14[0] = Mix(out.m_postfx_u14[0], to.m_postfx_u14[0], rate);
        out.m_postfx_u14[1] = Mix(out.m_postfx_u14[1], to.m_postfx_u14[1], rate);
        out.m_postfx_u14[2] = Mix(out.m_postfx_u14[2], to.m_postfx_u14[2], rate);
        out.m_glare[0] = Mix(out.m_glare[0], to.m_glare[0], rate);
        out.m_glare[1] = Mix(out.m_glare[1], to.m_glare[1], rate);
        out.m_glare[2] = Mix(out.m_glare[2], to.m_glare[2], rate);
        out.m_glare[3] = Mix(out.m_glare[3], to.m_glare[3], rate);
        out.m_glare[4] = Mix(out.m_glare[4], to.m_glare[4], rate);
    }
    if (parts & PART_GLARE_VFX) {
        out.m_glare_vfx[0] = Mix(out.m_glare_vfx[0], to.m_glare_vfx[0], rate);
        out.m_glare_vfx[1] = Mix(out.m_glare_vfx[1], to.m_glare_vfx[1], rate);
        out.m_glare_vfx[2] = Mix(out.m_glare_vfx[2], to.m_glare_vfx[2], rate);
        out.m_glare_vfx[3] = Mix(out.m_glare_vfx[3], to.m_glare_vfx[3], rate);
        out.m_glare_vfx[4] = Mix(out.m_glare_vfx[4], to.m_glare_vfx[4], rate);
    }
    if (parts & PART_GLARE_CHARA) {
        out.m_glare_chara[0] = Mix(out.m_glare_chara[0], to.m_glare_chara[0], rate);
        out.m_glare_chara[1] = Mix(out.m_glare_chara[1], to.m_glare_chara[1], rate);
    }
    if (parts & PART_TARGET) {
        out.m_target_unk28[0] = Mix(out.m_target_unk28[0], to.m_target_unk28[0], rate);
        out.m_target_unk28[1] = Mix(out.m_target_unk28[1], to.m_target_unk28[1], rate);
        out.m_target_color[0] = Mix(out.m_target_color[0], to.m_target_color[0], rate);
        out.m_target_color[1] = Mix(out.m_target_color[1], to.m_target_color[1], rate);
        out.m_target_color[2] = Mix(out.m_target_color[2], to.m_target_color[2], rate);
    }
    if (parts & PART_SHADOW) {
        MixColor(out.m_shadow_color0, to.m_shadow_color0, rate);
        MixColor(out.m_shadow_color1, to.m_shadow_color1, rate);
        out.m_shadow_unk44 = Mix(out.m_shadow_unk44, to.m_shadow_unk44, rate);
        out.m_shadow_unk48 = Mix(out.m_shadow_unk48, to.m_shadow_unk48, rate);
        out.m_shadow_far = Mix(out.m_shadow_far, to.m_shadow_far, rate);
        for (int i = 0; i < 4; ++i) (&out.m_shadow_near)[i] = Mix((&out.m_shadow_near)[i], (&to.m_shadow_near)[i], rate);
        out.m_shadow_unk40 = Mix(out.m_shadow_unk40, to.m_shadow_unk40, rate);
        out.m_shadow_scene_min_y = Mix(out.m_shadow_scene_min_y, to.m_shadow_scene_min_y, rate);
        out.m_shadow_aabb_floor = Mix(out.m_shadow_aabb_floor, to.m_shadow_aabb_floor, rate);
        out.m_shadow_aabb_ceiling = Mix(out.m_shadow_aabb_ceiling, to.m_shadow_aabb_ceiling, rate);
    }
    if (parts & PART_POSTFX_100) {
        for (int i = 0; i < 4; ++i) out.m_postfx_u100[i] = Mix(out.m_postfx_u100[i], to.m_postfx_u100[i], rate);
        out.m_postfx_u114[0] = Mix(out.m_postfx_u114[0], to.m_postfx_u114[0], rate);
        out.m_postfx_u114[1] = Mix(out.m_postfx_u114[1], to.m_postfx_u114[1], rate);
        out.m_postfx_u114[2] = Mix(out.m_postfx_u114[2], to.m_postfx_u114[2], rate);
        out.m_postfx_u114[3] = Mix(out.m_postfx_u114[3], to.m_postfx_u114[3], rate);
        out.m_postfx_u114[4] = Mix(out.m_postfx_u114[4], to.m_postfx_u114[4], rate);
    }
    if (parts & PART_BG_FILL) {
        MixColor(out.m_bg_fill_unk0c, to.m_bg_fill_unk0c, rate);
    }
    if (parts & PART_EDGE) {
        out.m_edge_unk08[2] = Mix(out.m_edge_unk08[2], to.m_edge_unk08[2], rate);
        out.m_edge_unk08[3] = Mix(out.m_edge_unk08[3], to.m_edge_unk08[3], rate);
        out.m_edge_unk08[0] = Mix(out.m_edge_unk08[0], to.m_edge_unk08[0], rate);
        out.m_edge_unk08[1] = Mix(out.m_edge_unk08[1], to.m_edge_unk08[1], rate);
        MixColor(out.m_edge_color, to.m_edge_color, rate);
    }
    if (parts & PART_TARGET_40) {
        out.m_target_unk44[0] = Mix(out.m_target_unk44[0], to.m_target_unk44[0], rate);
        out.m_target_unk44[1] = Mix(out.m_target_unk44[1], to.m_target_unk44[1], rate);
        out.m_target_unk44[2] = Mix(out.m_target_unk44[2], to.m_target_unk44[2], rate);
        out.m_target_unk44[3] = Mix(out.m_target_unk44[3], to.m_target_unk44[3], rate);
        out.m_target_unk44[4] = Mix(out.m_target_unk44[4], to.m_target_unk44[4], rate);
    }
    if (parts & PART_MOTION_BLUR) {
        out.m_velocity_scale[0] = Mix(out.m_velocity_scale[0], to.m_velocity_scale[0], rate);
        out.m_velocity_scale[1] = Mix(out.m_velocity_scale[1], to.m_velocity_scale[1], rate);
    }
    out.m_shimmer = Mix(out.m_shimmer, to.m_shimmer, rate);
}

void SceneShaderParam::LoadSets(const SceneShaderParamFile* file, unsigned int bank) {
    if (m_banks == nullptr) return;
    const unsigned int num = file->m_list_num;
    const char* base = reinterpret_cast<const char*>(file) + file->m_list_offset;
    const long long* offsets = reinterpret_cast<const long long*>(base);
    for (unsigned int i = 0; i < num; ++i) {
        char text[5];
        text[4] = 0;
        memcpy(text, base + offsets[i], 4);
        const std::string magic(text);
        if (magic == "#DSC") {
            const SceneShaderParamFileSets* sets = reinterpret_cast<const SceneShaderParamFileSets*>(base + offsets[i]);
            if (m_banks != nullptr) {
                const char* set_base = reinterpret_cast<const char*>(sets) + sets->m_set_offset;
                const long long* set_offsets = reinterpret_cast<const long long*>(set_base);
                const unsigned int set_num =
                    __min(sets->m_set_num, static_cast<unsigned int>(SceneShaderParamBank::SET_NUM));
                m_banks[bank].m_set_num = set_num;
                for (unsigned int j = 0; j < set_num; ++j) {
                    const SceneShaderParamFileSet* from =
                        reinterpret_cast<const SceneShaderParamFileSet*>(set_base + set_offsets[j]);
                    const size_t size = from->m_layer_size;
                    const int id = from->m_id;
                    const SceneShaderParamLayerInfo* layer =
                        reinterpret_cast<const SceneShaderParamLayerInfo*>(
                            reinterpret_cast<const char*>(from) + from->m_layer_offset);
                    const unsigned int layer_num =
                        __min(from->m_layer_num, static_cast<unsigned int>(SceneShaderParamSet::LAYER_NUM));
                    m_banks[bank].m_sets[j].m_layer_num = layer_num;
                    m_banks[bank].m_sets[j].m_id = id;
                    for (unsigned int k = 0; k < layer_num; ++k) {
                        memcpy(&m_banks[bank].m_sets[j].m_layers[k], layer, size);
                        m_banks[bank].m_sets[j].m_layers[k].m_bank = layer->m_unk08 != 0 ? 1 : bank;
                        ++layer;
                    }
                }
            }
        }
    }
}

void SceneShaderParam::StartLayer(SceneShaderParamLayer* layer, int flags) { StartLayerInline(layer, flags); }

void SceneShaderParam::StartSet(const SceneShaderParamSet& set, int flags, unsigned int screen) {
    if (set.m_layer_num > 1) {
        SceneShaderParamSet* layers = m_set;
        const unsigned int num = layers->m_layer_num;
        int moving = 0;
        for (unsigned int i = 0; i < num; ++i) {
            moving |= layers->m_layers[i].m_mode != 0 ? 1 : 0;
        }
        if (moving) {
            if (layers->m_layers[0].m_id == set.m_layers[0].m_id && layers->m_layers[0].m_bank == set.m_layers[0].m_bank &&
                num != SceneShaderParamSet::LAYER_NUM && set.m_layer_num <= 2) {
                layers->m_layers[num] = set.m_layers[1];
                StartLayer(&layers->m_layers[num], flags);
                for (unsigned int i = 1; i < num; ++i) layers->m_layers[i].m_speed *= -1.0f;
                ++m_set->m_layer_num;
                m_changed = 1;
            }
        } else {
            *layers = set;
            m_changed = 1;
            const unsigned int layer_num = m_set->m_layer_num;
            for (unsigned int i = 0; i < layer_num; ++i) StartLayerInline(&layers->m_layers[i], flags);
        }
    } else if (set.m_layer_num == 1) {
        *m_set = set;
        m_changed = 1;
    }
    m_set->m_flags = flags;
    m_set->m_screen = screen;
}

// The colors of the render states are not negative.
// The colors of the render states are not negative.
static inline void SetColor(Eva::EmColor& color, float r, float g, float b, float a) {
    color.r = r < 0.0f ? 0 : r;
    color.g = g < 0.0f ? 0 : g;
    color.b = b < 0.0f ? 0 : b;
    color.a = a < 0.0f ? 0 : a;
}

static inline int IsZero(const Eva::EmTuple& value) {
    const Eva::EmVector& zero = Eva::EmMathConst::vZero;
    return value.x == zero.x && value.y == zero.y && value.z == zero.z && value.w == zero.w;
}

static inline const Eva::EmVector& AsVector(const Eva::EmTuple& value) {
    return reinterpret_cast<const Eva::EmVector&>(value);
}

void SceneShaderParam::Apply(const SceneShaderParamRecord* record, unsigned int parts, unsigned int screen) {
    if (parts == 0) return;
    m_work[screen] = *record;
    Scene* scene = Scene::GetInstancePtr();
    const unsigned int old_id = scene->GetSceneParameterId();
    scene->ChangeSceneParameter(screen);
    LightingInterface* lighting = LightingInterface::GetInstancePtr();
    GameRenderPassStateMgr* manager = GameRenderPass::GetInstancePtr()->GetGRPStateMgr();
    GameRenderPassState state;
    GameRenderPassTargetState target;
    if (manager != nullptr) {
        manager->GetCurrentState(state);
        manager->GetCurrentTargetState(target, screen);
    }
    PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
    PostFx::PostFxState_Yebis postfx;
    if (states != nullptr) {
        if (states->m_states != nullptr && screen < states->m_screen_num) postfx = states->m_states[screen];
        System::RenderSettingDesc desc;
        System::RenderSettings::GetDesc(desc);
        postfx.u07 = record->m_postfx_u07 != 0;
        postfx.u08 = record->m_postfx_u08 != 0;
        postfx.u02 = record->m_postfx_u02 != 0;
        const bool u0e = record->m_postfx_u0e != 0 && desc.unk28 != 0;
        postfx.u0e = u0e;
        postfx.u0a = desc.unk00 == 1;
        state.unk14 = record->m_state_unk14 != 0;
        scene->SetClearColor(AsVector(record->m_clear_color));
        if (parts & PART_LIGHT) {
            for (int i = 0; i < 2; ++i) {
                Eva::EmLight* light = scene->GetLight(i);
                if (light != nullptr) {
                    if (IsZero(record->m_light_dir[i])) {
                        light->m_direction = Eva::EmMathConst::vOne;
                    } else {
                        light->m_direction = AsVector(record->m_light_dir[i]);
                    }
                    reinterpret_cast<Eva::EmVector&>(light->m_diffuse) = AsVector(record->m_light_diffuse[i]);
                    reinterpret_cast<Eva::EmVector&>(light->m_specular) = AsVector(record->m_light_specular[i]);
                }
                scene->SetLightDir(i, record->m_light_dir[i].x, record->m_light_dir[i].y, record->m_light_dir[i].z);
            }
            lighting->SetHemiSphere(0, AsVector(record->m_hemi_upper), AsVector(record->m_hemi_middle),
                                    AsVector(record->m_hemi_lower));
            lighting->SetRimColor(AsVector(record->m_rim_color), record->m_rim_front, record->m_rim_back);
        }
        if (parts & PART_BG_LIGHT) {
            Eva::EmLight* light = scene->GetBGLight();
            if (light != nullptr) {
                if (IsZero(record->m_bg_light_dir)) {
                    light->m_direction = Eva::EmMathConst::vOne;
                } else {
                    light->m_direction = AsVector(record->m_bg_light_dir);
                }
                reinterpret_cast<Eva::EmVector&>(light->m_diffuse) = AsVector(record->m_bg_light_diffuse);
                reinterpret_cast<Eva::EmVector&>(light->m_specular) = AsVector(record->m_bg_light_specular);
            }
            lighting->SetHemiSphere(1, AsVector(record->m_bg_hemi_upper), AsVector(record->m_bg_hemi_middle),
                                    AsVector(record->m_bg_hemi_lower));
            scene->SetAmbOclColor(AsVector(record->m_amb_ocl_color));
        }
        if (parts & PART_FOG) {
            FogParam fog;
            fog.near_z = record->m_fog_near;
            fog.far_z = record->m_fog_far;
            fog.color = AsVector(record->m_fog_color);
            fog.unk20 = AsVector(record->m_fog_unk20);
            fog.enable = record->m_fog_enable;
            scene->SetFog(fog);
        }
        if (parts & PART_HEIGHT_FOG) {
            HeightFogParam fog;
            fog.enable = record->m_height_fog_enable;
            fog.unk04 = record->m_height_fog_unk04;
            fog.range[0] = record->m_height_fog[0];
            fog.range[1] = record->m_height_fog[1];
            fog.range[2] = record->m_height_fog[2];
            fog.range[3] = record->m_height_fog[3];
            fog.color = record->m_height_fog_color;
            fog.unk30 = record->m_height_fog_unk30;
            scene->SetHeightFog(fog);
        }
        if (parts & PART_COLOR_FILTER) {
            postfx.u70 = record->m_color_filter[0];
            postfx.u74 = record->m_color_filter[1];
            postfx.u78 = record->m_color_filter[2];
            postfx.u7c = record->m_color_filter[3];
            postfx.u80 = record->m_color_filter[4];
            postfx.u84 = record->m_color_filter[5];
            postfx.u88 = record->m_color_filter[6];
            postfx.u8c = record->m_color_filter[7];
            postfx.u90 = record->m_color_filter[8];
            postfx.u94 = record->m_color_filter[9];
            postfx.u98 = record->m_color_filter[10];
            postfx.u9c = record->m_color_filter[11];
            postfx.ua0 = record->m_color_filter[12];
            postfx.uc0 = record->m_color_filter[13];
            postfx.ub0.Set(record->m_postfx_ub0.r, record->m_postfx_ub0.g, record->m_postfx_ub0.b, record->m_postfx_ub0.a);
        }
        if (parts & PART_DEPTH_FACTOR) {
            postfx.depth_factor_range_near = record->m_depth_factor_near;
            postfx.u2c = record->m_postfx_u2c;
            postfx.depth_factor_mode = record->m_depth_factor_mode;
            postfx.u34 = record->m_postfx_u34;
        }
        if (parts & PART_GLARE) {
            postfx.u14 = record->m_postfx_u14[0];
            postfx.u18 = record->m_postfx_u14[1];
            postfx.u1c = record->m_postfx_u14[2];
            GlareParam glare;
            scene->GetGlare(glare);
            glare.unk00 = record->m_glare[0];
            glare.color.Set(record->m_glare[1], record->m_glare[2], record->m_glare[3], 1.0f);
            glare.unk20 = record->m_glare[4];
            scene->SetGlare(glare);
        }
        if (parts & PART_GLARE_VFX) {
            GlareParam glare;
            scene->GetGlareVFX(glare);
            glare.unk00 = record->m_glare_vfx[0];
            glare.color.Set(record->m_glare_vfx[1], record->m_glare_vfx[2], record->m_glare_vfx[3], 1.0f);
            glare.unk20 = record->m_glare_vfx[4];
            scene->SetGlareVFX(glare);
        }
        if (parts & PART_GLARE_CHARA) {
            Eva::EmColor glare;
            scene->GetGlareChara(glare);
            glare.r = record->m_glare_chara[0];
            glare.g = record->m_glare_chara[1];
            glare.b = record->m_glare_chara[2];
            scene->SetGlareChara(glare);
        }
        if (parts & PART_TARGET) {
            target.unk24 = record->m_target_unk24;
            target.unk28 = record->m_target_unk28[0];
            target.unk2c = record->m_target_unk28[1];
            SetColor(target.color, record->m_target_color[0], record->m_target_color[1], record->m_target_color[2], 1.0f);
            target.unk64 = record->m_target_unk64;
            target.unk70 = record->m_target_unk70;
            target.unk68 = record->m_target_unk68;
            target.unk6c = record->m_target_unk6c;
            target.unk58 = record->m_target_unk58;
            target.unk5c = record->m_target_unk5c[0];
            target.unk60 = record->m_target_unk5c[1];
        }
        if (parts & PART_SHADOW) {
            ShadowParam shadow;
            scene->GetShadowParam(shadow);
            static_cast<Eva::EmColor&>(shadow.unk00) = record->m_shadow_color0;
            static_cast<Eva::EmColor&>(shadow.unk10) = record->m_shadow_color1;
            shadow.unk44 = record->m_shadow_unk44;
            shadow.unk48 = record->m_shadow_unk48;
            shadow.lispsm = record->m_shadow_lispsm;
            shadow.shadow_far = record->m_shadow_far;
            shadow.shadow_near = record->m_shadow_near;
            shadow.shadow_fade = record->m_shadow_fade;
            shadow.shadow_height = record->m_shadow_height;
            shadow.shadow_height_offset = record->m_shadow_height_offset;
            shadow.unk40 = record->m_shadow_unk40;
            shadow.scene_min_y = record->m_shadow_scene_min_y;
            shadow.aabb_floor_height = record->m_shadow_aabb_floor;
            shadow.aabb_ceiling_height = record->m_shadow_aabb_ceiling;
            shadow.moving_aabb = record->m_shadow_moving_aabb;
            scene->SetShadowParam(shadow);
        }
        if (parts & PART_POSTFX_100) {
            postfx.uf0 = record->m_postfx_uf0 != 0;
            SetColor(postfx.u100, record->m_postfx_u100[0], record->m_postfx_u100[1], record->m_postfx_u100[2],
                     postfx.u100.a);
            postfx.u110 = record->m_postfx_u100[3];
            postfx.u114 = record->m_postfx_u114[0];
            postfx.u118 = record->m_postfx_u114[1];
            postfx.u11c = record->m_postfx_u114[2];
            postfx.u120 = record->m_postfx_u114[3];
            postfx.u124 = record->m_postfx_u114[4];
        }
        if (parts & PART_TARGET_18) {
            target.unk10 = 1;
            target.unk14 = 0;
            target.unk18 = 50.0f;
            target.unk1c = 1.0f;
            target.unk20 = 0.6f;
        }
        if (parts & PART_DFD_AUTO) {
            DfdAaParam dfd;
            scene->GetDfdAutoAdjustment(dfd);
            dfd.enable = 1;
            dfd.v0 = 0.0f;
            dfd.v1 = 20.0f;
            dfd.v2 = 0.04f;
            dfd.v3 = -0.1f;
            scene->SetDfdAutoAdjustment(dfd);
        }
        if (parts & PART_BG_FILL) {
            BgFillParam fill;
            scene->GetBgFill(fill);
            fill.enable = record->m_bg_fill_enable != 0;
            fill.blend_mode = record->m_bg_fill_blend_mode;
            fill.unk0c = record->m_bg_fill_unk0c;
            fill.mode = record->m_bg_fill_mode;
            fill.f10 = record->m_bg_fill_f10[0];
            fill.f14 = record->m_bg_fill_f10[1];
            fill.f18 = record->m_bg_fill_f10[2];
            fill.f1c = record->m_bg_fill_f10[3];
            fill.f20 = record->m_bg_fill_f10[4];
            fill.f24 = record->m_bg_fill_f10[5];
            fill.f28 = record->m_bg_fill_f10[6];
            fill.f2c = record->m_bg_fill_f10[7];
            fill.color0.value = record->m_bg_fill_color[0];
            fill.color1.value = record->m_bg_fill_color[1];
            fill.color2.value = record->m_bg_fill_color[2];
            fill.color3.value = record->m_bg_fill_color[3];
            scene->SetBgFill(fill);
        }
        if (parts & PART_EDGE) {
            HUDCharaEdgeParam edge;
            scene->GetHUDCharaEdge(edge);
            edge.enable = record->m_edge_enable;
            edge.unk08 = record->m_edge_unk08[0];
            edge.unk0c = record->m_edge_unk08[1];
            edge.unk10 = record->m_edge_unk08[2];
            edge.unk14 = record->m_edge_unk08[3];
            edge.color.Set((record->m_edge_color >> 16 & 0xff) * (1.0f / 255.0f), (record->m_edge_color >> 8 & 0xff) * (1.0f / 255.0f),
                           (record->m_edge_color & 0xff) * (1.0f / 255.0f), (record->m_edge_color >> 24 & 0xff) * (1.0f / 255.0f));
            scene->SetHUDCharaEdge(edge);
        }
        if (parts & PART_TARGET_40) {
            target.unk40 = record->m_target_unk40 != 0 && desc.unk08 != 0;
            target.unk44 = record->m_target_unk44[0];
            target.unk48 = record->m_target_unk44[1];
            target.unk4c = record->m_target_unk44[2];
            target.unk50 = record->m_target_unk44[3];
            target.unk54 = record->m_target_unk44[4];
        }
        if (parts & PART_MOTION_BLUR) {
            const bool u03 = record->m_postfx_u03 != 0 && desc.unk10 != 0;
        postfx.u03 = u03;
            postfx.velocity_scale = record->m_velocity_scale[0];
            postfx.u3c = record->m_velocity_scale[1];
            postfx.u40 = 0.5f;
        }
        {
            ShimmerDOFParam shimmer;
            scene->GetShimmerDof(shimmer);
            shimmer.enable = record->m_shimmer_enable;
            shimmer.v = record->m_shimmer;
            scene->SetShimmerDof(shimmer);
        }
        {
            GrassActionManager& grass = scene->GetGrassActionManager();
            grass.SetGrassActionEnable(record->m_grass_action != 0 && desc.grass_action != 0);
            GrassActionManager::WindParam wind;
            GrassActionManager::GrassParam grass_param;
            GrassActionManager::GrassActionRadialParam radial;
            radial.scale = record->m_grass_radial[0];
            radial.uv_scale = record->m_grass_radial[1];
            grass_param.fade_alpha = record->m_grass_fade_alpha;
            wind.speed = record->m_wind[0];
            wind.wave_length = record->m_wind[1];
            wind.dir_x = record->m_wind[2];
            wind.dir_z = record->m_wind[3];
            grass.SetWindParam(wind);
            grass.SetGrassParam(grass_param);
            grass.SetActionRadialParam(radial);
        }
        state.unk54 = desc.unk0c;
        state.unk58 = desc.grass_action;
        state.unk5c = desc.unk2c;
        state.unk1c = record->m_state_unk1c;
        {
            FarBgParam far_bg;
            scene->GetFarBg(far_bg);
            far_bg.enable = record->m_far_bg_enable;
            far_bg.unk1c = record->m_far_bg_unk1c[0];
            far_bg.unk20 = record->m_far_bg_unk1c[1];
            far_bg.unk24 = record->m_far_bg_unk1c[2];
            far_bg.merge_enable = record->m_far_bg_merge;
            far_bg.projection_enable = record->m_far_bg_projection;
            far_bg.fov_y = record->m_far_bg_fov_y;
            far_bg.aspect = record->m_far_bg_aspect;
            far_bg.near_clip = record->m_far_bg_near;
            far_bg.far_clip = record->m_far_bg_far;
            scene->SetFarBg(far_bg);
        }
        if (states->m_states != nullptr && screen < states->m_screen_num) states->m_states[screen] = postfx;
        if (manager != nullptr) {
            manager->UpdateState(state);
            manager->UpdateTargetState(target, screen);
        }
    }
    scene->ChangeSceneParameter(old_id);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
