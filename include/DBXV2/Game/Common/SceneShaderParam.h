#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include "Eva/EmMath.h"
#include "Eva/EmCanvas.h"
#include "GE/Device.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {

// One set of parameters for the shaders of a scene, a record of an "#SPE" or
// "#SPX" file. The names come from the calls in SceneShaderParam::Apply; a
// field that goes to an unnamed field there keeps the name of its offset.
struct SceneShaderParamRecord {
    SceneShaderParamRecord() : m_blend({0x1220122}) { Clear(); }
    void Clear();  // 0x1402d4300

    char m_unk000[0x10];         // not cleared
    short m_unk010;
    short m_postfx_u07;
    short m_unk014;
    short m_postfx_u02;
    short m_postfx_u08;          // +0x018
    short m_state_unk14;
    short m_postfx_u0e;          // only with the light shafts of the settings
    short m_unk01e[1];
    Eva::EmTuple m_clear_color;  // +0x020, blended for every part
    Eva::EmTuple m_light_dir[2];
    Eva::EmTuple m_light_diffuse[2];
    Eva::EmTuple m_light_specular[2];
    Eva::EmTuple m_hemi_upper;   // +0x090
    Eva::EmTuple m_hemi_middle;
    Eva::EmTuple m_hemi_lower;
    Eva::EmTuple m_rim_color;    // +0x0c0
    Eva::EmTuple m_amb_ocl_color;
    float m_rim_front;           // +0x0e0
    float m_rim_back;
    float m_shadow_unk48;
    float m_shadow_unk44;
    Eva::EmTuple m_fog_color;    // +0x0f0
    Eva::EmTuple m_fog_unk20;
    float m_fog_near;            // +0x110
    float m_fog_far;
    float m_color_filter[14];    // +0x118, u70 to ua0 and uc0 of the post effects
    Eva::EmColor m_postfx_ub0;   // +0x150
    float m_depth_factor_near;   // +0x160
    float m_postfx_u2c;
    short m_depth_factor_mode;
    short m_postfx_u34;
    float m_shadow_scene_min_y;  // +0x16c
    float m_shadow_far;
    float m_unk174;
    float m_shadow_unk40;
    float m_postfx_u14[3];       // +0x17c
    float m_unk188[2];
    float m_glare[5];            // +0x190 strength, color, unk20
    float m_unk1a4[1];
    float m_glare_vfx[5];        // +0x1a8
    float m_glare_chara[3];      // +0x1bc
    int m_target_unk24;          // +0x1c8
    float m_target_unk28[2];
    float m_target_color[3];     // +0x1d4
    float m_unk1e0[4];
    float m_unk1f0[8];
    float m_unk210[4];
    int m_unk220;
    short m_id;                  // +0x224
    short m_unk226;
    short m_fog_enable;
    short m_unk22a;
    short m_height_fog_enable;   // +0x22c
    short m_height_fog_unk04;
    Eva::EmTuple m_bg_hemi_upper;  // +0x230
    Eva::EmTuple m_bg_hemi_middle;
    Eva::EmTuple m_bg_hemi_lower;
    Eva::EmTuple m_bg_light_dir;  // +0x260
    Eva::EmTuple m_bg_light_diffuse;
    Eva::EmTuple m_bg_light_specular;
    Eva::EmColor m_shadow_color0;  // +0x290
    Eva::EmColor m_shadow_color1;
    float m_postfx_u100[4];      // +0x2b0 a color and u110
    float m_height_fog[4];       // +0x2c0 unk08, unk0c, near, far
    float m_unk2d0[8];
    float m_unk2f0;
    short m_unk2f4;
    short m_postfx_uf0;
    float m_postfx_u114[5];      // +0x2f8
    int m_unk30c;                // not cleared
    int m_bg_fill_enable;        // +0x310
    GE::Blend m_blend;           // +0x314
    unsigned int m_bg_fill_unk0c;  // +0x318, a color, as is +0x334
    int m_unk31c;                // not cleared
    int m_edge_enable;           // +0x320
    float m_edge_unk08[4];
    unsigned int m_edge_color;   // +0x334
    int m_target_unk40;
    float m_target_unk44[5];     // +0x33c
    int m_postfx_u03;            // +0x350, only with the motion blur of the settings
    float m_velocity_scale[2];
    int m_shimmer_enable;        // +0x35c
    float m_shimmer;
    int m_unk364;
    float m_shadow_near;         // +0x368
    float m_shadow_fade;
    float m_shadow_height;
    float m_shadow_height_offset;
    float m_shadow_aabb_floor;   // +0x378
    float m_shadow_aabb_ceiling;
    int m_shadow_lispsm;         // +0x380
    int m_unk384[3];             // not cleared
    int m_grass_action;          // +0x390
    float m_wind[4];
    unsigned char m_grass_fade_alpha;  // +0x3a4
    float m_grass_radial[2];     // +0x3a8
    int m_state_unk1c;           // +0x3b0
    int m_far_bg_enable;
    int m_far_bg_merge;
    float m_far_bg_unk1c[3];     // +0x3bc
    int m_far_bg_projection;     // +0x3c8
    float m_far_bg_fov_y;
    float m_far_bg_aspect;
    float m_far_bg_near;
    float m_far_bg_far;
    int m_shadow_moving_aabb;    // +0x3dc
    int m_bg_fill_mode;          // +0x3e0
    float m_bg_fill_f10[8];
    unsigned int m_bg_fill_color[4];  // +0x404
    char m_unk414[0xc];          // not cleared
    Eva::EmVector m_height_fog_color;  // +0x420
    Eva::EmVector m_height_fog_unk30;
    int m_bg_fill_blend_mode;    // +0x440
    int m_target_unk64;          // +0x444
    float m_target_unk70;
    float m_target_unk68;
    float m_target_unk6c;        // +0x450
    int m_target_unk58;
    float m_target_unk5c[2];     // +0x458
};
static_assert(sizeof(SceneShaderParamRecord) == 0x460, "SceneShaderParamRecord size");
static_assert(offsetof(SceneShaderParamRecord, m_id) == 0x224, "id");
static_assert(offsetof(SceneShaderParamRecord, m_blend) == 0x314, "blend");
static_assert(offsetof(SceneShaderParamRecord, m_shadow_near) == 0x368, "shadow near");
static_assert(offsetof(SceneShaderParamRecord, m_far_bg_projection) == 0x3c8, "far bg");
static_assert(offsetof(SceneShaderParamRecord, m_bg_fill_blend_mode) == 0x440, "bg fill");

// A record that is mixed into the first one of its set.
struct SceneShaderParamLayerInfo {
    SceneShaderParamLayerInfo() { Clear(); }
    void Clear();  // 0x1402d4a50

    int m_id;            // of the record
    unsigned int m_parts;
    int m_unk08;
    int m_enable;        // +0x0c
    int m_move;          // +0x10 whether the rate moves
    float m_speed;       // +0x14
    float m_start;       // +0x18
    float m_end;         // +0x1c
};
struct SceneShaderParamLayer : public SceneShaderParamLayerInfo {
    enum Mode { MODE_NONE = 0, MODE_STOP = 1, MODE_MOVE = 2 };

    SceneShaderParamLayer() : m_bank(0), m_mode(MODE_NONE), m_rate(1.0f), m_from(0.0f), m_to(1.0f), m_step(0.0f) {
        SceneShaderParamLayerInfo::Clear();
    }

    int Advance() {
        if (m_mode == MODE_NONE) return 0;
        switch (m_mode) {
        case MODE_STOP:
            return 0;
        case MODE_MOVE:
            m_rate += m_step;
            break;
        }
        const float upper = (std::max)(m_to, m_from);
        const float lower = (std::min)(m_to, m_from);
        if (m_rate >= upper) {
            m_rate = upper;
            m_mode = MODE_NONE;
        } else if (m_rate <= lower) {
            m_rate = lower;
            m_mode = MODE_NONE;
        }
        return 1;
    }

    int m_bank;    // +0x20
    int m_mode;    // +0x24
    float m_rate;  // +0x28
    float m_from;
    float m_to;
    float m_step;
};
static_assert(sizeof(SceneShaderParamLayer) == 0x38, "SceneShaderParamLayer size");

struct SceneShaderParamSet {
    enum { LAYER_NUM = 10 };

    SceneShaderParamSet() { Clear(); }
    void Clear();  // 0x1402d0b90
    // Clear, expanded in the constructor and in Clear of the bank.
    __forceinline void Reset() {
        m_layer_num = 0;
        m_id = -1;
        m_screen = 0;
        m_flags = 0;
        for (int i = 0; i < LAYER_NUM; ++i) m_layers[i] = SceneShaderParamLayer();
    }

    SceneShaderParamLayer m_layers[LAYER_NUM];
    unsigned int m_layer_num;  // +0x230
    int m_id;                  // +0x234
    unsigned int m_screen;     // +0x238
    int m_flags;      // bit 0: run backwards
};
static_assert(sizeof(SceneShaderParamSet) == 0x240, "SceneShaderParamSet size");

struct SceneShaderParamBankInfo {
    SceneShaderParamBankInfo() { Clear(); }
    void Clear();  // 0x1402d4a70

    int m_unk00[8];
};
// What one file holds.
struct SceneShaderParamBank {
    enum { RECORD_NUM = 64, SET_NUM = 32 };

    SceneShaderParamBank() { Clear(); }
    void Clear();  // 0x1402d0e50

    SceneShaderParamBankInfo m_info;
    SceneShaderParamRecord m_records[RECORD_NUM];  // +0x00020
    SceneShaderParamSet m_sets[SET_NUM];           // +0x11820
    unsigned int m_record_num;                     // +0x16020
    unsigned int m_set_num;
};
static_assert(sizeof(SceneShaderParamBank) == 0x16030, "SceneShaderParamBank size");

struct SceneShaderParamFile {
    char m_magic[4];
    int m_unk04;
    unsigned int m_record_num;     // +0x08
    unsigned int m_record_size;    // +0x0c
    int m_record_offset;           // +0x10
    unsigned int m_list_num;       // +0x14, the rest only in "#SPX"
    long long m_list_offset;       // +0x18, of a table of offsets
};
// "#DSC": the sets of a file. Offsets count from the start of their table.
struct SceneShaderParamFileSets {
    char m_magic[4];
    unsigned int m_set_num;
    int m_unk08[2];
    long long m_set_offset;        // +0x10, of a table of offsets
};
struct SceneShaderParamFileSet {
    int m_unk00[4];
    unsigned int m_layer_num;      // +0x10
    size_t m_layer_size;           // +0x18
    long long m_layer_offset;      // +0x20
    int m_id;                      // +0x28
};

class SceneShaderParamLayoutFixer {
public:
    virtual ~SceneShaderParamLayoutFixer() {}  // 0x1402d0740
};

// The shader parameters of the scenes. Class names from the RTTI, all other
// names are guesses.
class SceneShaderParam : public Singleton<SceneShaderParam>, public SceneShaderParamLayoutFixer {
public:
    enum { BANK_NUM = 2 };
    enum Part {
        PART_LIGHT = 1 << 0,
        PART_BG_LIGHT = 1 << 1,
        PART_FOG = 1 << 2,
        PART_COLOR_FILTER = 1 << 3,
        PART_DEPTH_FACTOR = 1 << 4,
        PART_GLARE = 1 << 5,
        PART_GLARE_VFX = 1 << 6,
        PART_GLARE_CHARA = 1 << 7,
        PART_TARGET = 1 << 8,
        PART_HEIGHT_FOG = 1 << 9,
        PART_SHADOW = 1 << 10,
        PART_POSTFX_100 = 1 << 11,
        PART_TARGET_18 = 1 << 12,
        PART_DFD_AUTO = 1 << 13,
        PART_BG_FILL = 1 << 14,
        PART_EDGE = 1 << 15,
        PART_TARGET_40 = 1 << 16,
        PART_MOTION_BLUR = 1 << 17,
    };
    struct LayerRates {
        LayerRates() { memset(this, 0, sizeof(*this)); }
        float m_rates[SceneShaderParamSet::LAYER_NUM];
        unsigned int m_num;  // +0x28
    };

    SceneShaderParam();           // 0x1402d03f0
    virtual ~SceneShaderParam();  // inlined into 0x1402d0650

    void Load(const SceneShaderParamFile* file, unsigned int bank);                         // 0x1402d0780
    void Clear();                                                                           // 0x1402d09b0
    SceneShaderParamRecord* GetWork(unsigned int index);                                    // 0x1402d0a10
    LayerRates GetLayerRates() const;                                                       // 0x1402d0a30
    void ClearBank(unsigned int bank);                                                      // 0x1402d0f50
    void ClearBanks();                                                                      // 0x1402d0f70
    void StartSet(int id, int flags, unsigned int bank, unsigned int screen);                 // 0x1402d0fb0
    void ApplyToAll(int id, unsigned int parts, unsigned int bank);                         // 0x1402d1040
    void ApplyToCurrent(int id, unsigned int parts, unsigned int bank);                     // 0x1402d10f0
    void ApplyToScreen(int id, unsigned int screen, unsigned int parts, unsigned int bank);  // 0x1402d1160
    void Update();                                                                          // 0x1402d11c0

private:
    void ResetBank(unsigned int bank) {
        if (bank < BANK_NUM && m_banks != nullptr) m_banks[bank].Clear();
    }
    void ResetBanks() {
        for (unsigned int i = 0; i < BANK_NUM; ++i) ResetBank(i);
    }
    void Reset() {
        ResetBanks();
        if (m_set != nullptr) m_set->Clear();
    }
    // Both forms are in the game: called for one layer, expanded in the loop of
    // StartSet.
    __forceinline void StartLayerInline(SceneShaderParamLayer* layer, int flags) {
        if (layer == nullptr) return;
        if (layer->m_move != 0) {
            if (flags & 1) {
                layer->m_rate = 1.0f - layer->m_start;
                layer->m_from = 1.0f - layer->m_start;
                layer->m_to = 1.0f - layer->m_end;
                layer->m_step = -layer->m_speed;
            } else {
                layer->m_rate = layer->m_start;
                layer->m_from = layer->m_start;
                layer->m_to = layer->m_end;
                layer->m_step = layer->m_speed;
            }
            layer->m_mode = SceneShaderParamLayer::MODE_MOVE;
        } else {
            layer->m_mode = SceneShaderParamLayer::MODE_NONE;
            layer->m_rate = layer->m_start;
        }
    }
    // The same search as FindLayerRecord, expanded in the loop of Update.
    __forceinline SceneShaderParamRecord* LookUpLayerRecord(int id, int bank) {
        if (bank < BANK_NUM && m_banks != nullptr) {
            if (m_banks[bank].m_record_num == 0) return nullptr;
            for (unsigned int i = 0; i < m_banks[bank].m_record_num; ++i) {
                if (m_banks[bank].m_records[i].m_id == id) return &m_banks[bank].m_records[i];
            }
        }
        return nullptr;
    }
    // ApplyToScreen, expanded in Update.
    __forceinline void ApplyLayer(int id, unsigned int screen, unsigned int parts, unsigned int bank) {
        if (m_banks != nullptr && parts != 0) {
            const SceneShaderParamRecord* record = FindRecord(id, bank);
            if (record != nullptr) Apply(record, parts, screen);
        }
    }
    SceneShaderParamRecord* FindLayerRecord(int id, int bank);               // 0x1402d0b20
    const SceneShaderParamRecord* FindRecord(int id, unsigned int bank);     // 0x1402d14a0
    void StartLayer(SceneShaderParamLayer* layer, int flags);       // 0x1402d4290
    void LoadSets(const SceneShaderParamFile* file, unsigned int bank);      // 0x1402d2370
    void StartSet(const SceneShaderParamSet& set, int flags, unsigned int screen);                    // 0x1402d2700
    void Apply(const SceneShaderParamRecord* record, unsigned int parts, unsigned int screen);      // 0x1402d2fa0
    void Blend(SceneShaderParamRecord& out, const SceneShaderParamRecord& to, float rate, unsigned int parts);  // 0x1402d1510

    SceneShaderParamBank* m_banks;           // +0x010 [BANK_NUM]
    SceneShaderParamRecord m_work[BANK_NUM];  // +0x020
    SceneShaderParamSet* m_set;              // +0x8e0
    int m_changed;                           // +0x8e8
};
static_assert(sizeof(SceneShaderParam) == 0x8f0, "SceneShaderParam size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
