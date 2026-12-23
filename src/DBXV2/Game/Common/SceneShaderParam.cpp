// XG::Game::Common::SceneShaderParam
#include "XG/Heap.h"
#include <string.h>
#include <string>
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/GameRenderPassStateMgr.h"
#include "Game/Common/SceneShaderParam.h"
#include "PostFx/PostFxInterface.h"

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

static inline std::string GetMagic(const SceneShaderParamFile* file) {
    char text[5];
    text[4] = 0;
    memcpy(text, file->m_magic, 4);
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

void SceneShaderParam::StartSet(int id, int unk, unsigned int bank, unsigned int screen) {
    if (bank < BANK_NUM && m_banks != nullptr) {
        const unsigned int num = m_banks[bank].m_set_num;
        for (unsigned int i = 0; i < num; ++i) {
            const SceneShaderParamSet& set = m_banks[bank].m_sets[i];
            if (set.m_id == id) {
                StartSet(set, unk, screen);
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
    out.m_unk020 = Mix(out.m_unk020, to.m_unk020, rate);
    if (parts & PART_LIGHT) {
        for (int i = 0; i < 2; ++i) {
            out.m_light[i + 0] = Mix(out.m_light[i + 0], to.m_light[i + 0], rate);
            out.m_light[i + 2] = Mix(out.m_light[i + 2], to.m_light[i + 2], rate);
            out.m_light[i + 4] = Mix(out.m_light[i + 4], to.m_light[i + 4], rate);
        }
        out.m_light[6] = Mix(out.m_light[6], to.m_light[6], rate);
        out.m_light[7] = Mix(out.m_light[7], to.m_light[7], rate);
        out.m_light[8] = Mix(out.m_light[8], to.m_light[8], rate);
        out.m_light[9] = Mix(out.m_light[9], to.m_light[9], rate);
    }
    if (parts & PART_FOG) {
        out.m_unk260[0] = Mix(out.m_unk260[0], to.m_unk260[0], rate);
        out.m_unk260[1] = Mix(out.m_unk260[1], to.m_unk260[1], rate);
        out.m_unk260[2] = Mix(out.m_unk260[2], to.m_unk260[2], rate);
        out.m_unk230[0] = Mix(out.m_unk230[0], to.m_unk230[0], rate);
        out.m_unk230[1] = Mix(out.m_unk230[1], to.m_unk230[1], rate);
        out.m_unk230[2] = Mix(out.m_unk230[2], to.m_unk230[2], rate);
        out.m_unk0d0 = Mix(out.m_unk0d0, to.m_unk0d0, rate);
    }
    if (parts & PART_HEIGHT_FOG) {
        out.m_unk110 = Mix(out.m_unk110, to.m_unk110, rate);
        out.m_unk114 = Mix(out.m_unk114, to.m_unk114, rate);
        out.m_unk0f0.v = _mm_add_ps(out.m_unk0f0.v, _mm_mul_ps(_mm_set1_ps(rate), _mm_sub_ps(to.m_unk0f0.v, out.m_unk0f0.v)));
        out.m_unk100.v = _mm_add_ps(out.m_unk100.v, _mm_mul_ps(_mm_set1_ps(rate), _mm_sub_ps(to.m_unk100.v, out.m_unk100.v)));
    }
    if (parts & PART_09) {
        for (int i = 0; i < 4; ++i) out.m_unk2c0[i] = Mix(out.m_unk2c0[i], to.m_unk2c0[i], rate);
    }
    if (parts & PART_GLARE) {
        for (int i = 0; i < 14; ++i) out.m_unk118[i] = Mix(out.m_unk118[i], to.m_unk118[i], rate);
        MixColor(out.m_unk150, to.m_unk150, rate);
    }
    if (parts & PART_SHADOW) {
        out.m_unk160[0] = Mix(out.m_unk160[0], to.m_unk160[0], rate);
        out.m_unk160[1] = Mix(out.m_unk160[1], to.m_unk160[1], rate);
        out.m_unk168 = static_cast<short>(Mix(static_cast<float>(out.m_unk168), static_cast<float>(to.m_unk168), rate));
        out.m_unk16a = static_cast<short>(Mix(static_cast<float>(out.m_unk16a), static_cast<float>(to.m_unk16a), rate));
    }
    if (parts & PART_05) {
        out.m_unk17c = Mix(out.m_unk17c, to.m_unk17c, rate);
        out.m_unk180 = Mix(out.m_unk180, to.m_unk180, rate);
        out.m_unk184 = Mix(out.m_unk184, to.m_unk184, rate);
        out.m_unk190[0] = Mix(out.m_unk190[0], to.m_unk190[0], rate);
        out.m_unk190[1] = Mix(out.m_unk190[1], to.m_unk190[1], rate);
        out.m_unk190[2] = Mix(out.m_unk190[2], to.m_unk190[2], rate);
        out.m_unk190[3] = Mix(out.m_unk190[3], to.m_unk190[3], rate);
        out.m_unk190[4] = Mix(out.m_unk190[4], to.m_unk190[4], rate);
    }
    if (parts & PART_06) {
        out.m_unk1a8[0] = Mix(out.m_unk1a8[0], to.m_unk1a8[0], rate);
        out.m_unk1a8[1] = Mix(out.m_unk1a8[1], to.m_unk1a8[1], rate);
        out.m_unk1a8[2] = Mix(out.m_unk1a8[2], to.m_unk1a8[2], rate);
        out.m_unk1a8[3] = Mix(out.m_unk1a8[3], to.m_unk1a8[3], rate);
        out.m_unk1a8[4] = Mix(out.m_unk1a8[4], to.m_unk1a8[4], rate);
    }
    if (parts & PART_07) {
        out.m_unk1bc[0] = Mix(out.m_unk1bc[0], to.m_unk1bc[0], rate);
        out.m_unk1bc[1] = Mix(out.m_unk1bc[1], to.m_unk1bc[1], rate);
    }
    if (parts & PART_08) {
        out.m_unk1cc[0] = Mix(out.m_unk1cc[0], to.m_unk1cc[0], rate);
        out.m_unk1cc[1] = Mix(out.m_unk1cc[1], to.m_unk1cc[1], rate);
        out.m_unk1cc[2] = Mix(out.m_unk1cc[2], to.m_unk1cc[2], rate);
        out.m_unk1cc[3] = Mix(out.m_unk1cc[3], to.m_unk1cc[3], rate);
        out.m_unk1cc[4] = Mix(out.m_unk1cc[4], to.m_unk1cc[4], rate);
    }
    if (parts & PART_10) {
        MixColor(out.m_unk290, to.m_unk290, rate);
        MixColor(out.m_unk2a0, to.m_unk2a0, rate);
        out.m_unk0ec = Mix(out.m_unk0ec, to.m_unk0ec, rate);
        out.m_unk0e8 = Mix(out.m_unk0e8, to.m_unk0e8, rate);
        out.m_unk170 = Mix(out.m_unk170, to.m_unk170, rate);
        for (int i = 0; i < 4; ++i) out.m_unk368[i] = Mix(out.m_unk368[i], to.m_unk368[i], rate);
        out.m_unk178 = Mix(out.m_unk178, to.m_unk178, rate);
        out.m_unk16c = Mix(out.m_unk16c, to.m_unk16c, rate);
        out.m_unk368[4] = Mix(out.m_unk368[4], to.m_unk368[4], rate);
        out.m_unk368[5] = Mix(out.m_unk368[5], to.m_unk368[5], rate);
    }
    if (parts & PART_11) {
        for (int i = 0; i < 4; ++i) out.m_unk2b0[i] = Mix(out.m_unk2b0[i], to.m_unk2b0[i], rate);
        out.m_unk2f8[0] = Mix(out.m_unk2f8[0], to.m_unk2f8[0], rate);
        out.m_unk2f8[1] = Mix(out.m_unk2f8[1], to.m_unk2f8[1], rate);
        out.m_unk2f8[2] = Mix(out.m_unk2f8[2], to.m_unk2f8[2], rate);
        out.m_unk2f8[3] = Mix(out.m_unk2f8[3], to.m_unk2f8[3], rate);
        out.m_unk2f8[4] = Mix(out.m_unk2f8[4], to.m_unk2f8[4], rate);
    }
    if (parts & PART_14) {
        MixColor(out.m_unk318, to.m_unk318, rate);
    }
    if (parts & PART_15) {
        out.m_unk324[2] = Mix(out.m_unk324[2], to.m_unk324[2], rate);
        out.m_unk324[3] = Mix(out.m_unk324[3], to.m_unk324[3], rate);
        out.m_unk324[0] = Mix(out.m_unk324[0], to.m_unk324[0], rate);
        out.m_unk324[1] = Mix(out.m_unk324[1], to.m_unk324[1], rate);
        MixColor(out.m_unk334, to.m_unk334, rate);
    }
    if (parts & PART_16) {
        out.m_unk33c[0] = Mix(out.m_unk33c[0], to.m_unk33c[0], rate);
        out.m_unk33c[1] = Mix(out.m_unk33c[1], to.m_unk33c[1], rate);
        out.m_unk33c[2] = Mix(out.m_unk33c[2], to.m_unk33c[2], rate);
        out.m_unk33c[3] = Mix(out.m_unk33c[3], to.m_unk33c[3], rate);
        out.m_unk33c[4] = Mix(out.m_unk33c[4], to.m_unk33c[4], rate);
    }
    if (parts & PART_17) {
        out.m_unk354[0] = Mix(out.m_unk354[0], to.m_unk354[0], rate);
        out.m_unk354[1] = Mix(out.m_unk354[1], to.m_unk354[1], rate);
    }
    out.m_unk360 = Mix(out.m_unk360, to.m_unk360, rate);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
