#pragma once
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
// "#SPX" file. GUESS: all names; the order of the groups is the one of
// SceneShaderParam::Blend, which knows a bit of the parts mask for each.
struct SceneShaderParamRecord {
    SceneShaderParamRecord() : m_blend({0x1220122}) { Clear(); }
    void Clear();  // 0x1402d4300

    char m_unk000[0x20];
    Eva::EmTuple m_unk020;       // blended for every part
    Eva::EmTuple m_light[10];    // +0x030
    Eva::EmTuple m_unk0d0;
    float m_unk0e0[2];
    float m_unk0e8;
    float m_unk0ec;
    Eva::EmTuple m_unk0f0;
    Eva::EmTuple m_unk100;
    float m_unk110;
    float m_unk114;
    float m_unk118[14];
    Eva::EmColor m_unk150;
    float m_unk160[2];
    short m_unk168;
    short m_unk16a;
    float m_unk16c;
    float m_unk170;
    float m_unk174;
    float m_unk178;
    float m_unk17c;
    float m_unk180;
    float m_unk184;
    float m_unk188[2];
    float m_unk190[5];
    float m_unk1a4;
    float m_unk1a8[5];
    float m_unk1bc[2];
    float m_unk1c4[2];
    float m_unk1cc[5];
    char m_unk1e0[0x44];
    short m_id;                   // +0x224
    char m_unk226[0xa];
    Eva::EmTuple m_unk230[3];
    Eva::EmTuple m_unk260[3];
    Eva::EmColor m_unk290;
    Eva::EmColor m_unk2a0;
    float m_unk2b0[4];
    float m_unk2c0[4];
    char m_unk2d0[0x28];
    float m_unk2f8[5];
    int m_unk30c[2];
    GE::Blend m_blend;            // +0x314
    unsigned int m_unk318;        // a color, as is +0x334
    int m_unk31c[2];
    float m_unk324[4];
    unsigned int m_unk334;
    int m_unk338;
    float m_unk33c[5];
    int m_unk350;
    float m_unk354[2];
    int m_unk35c;
    float m_unk360;
    int m_unk364;
    float m_unk368[6];
    char m_unk380[0xe0];
};
static_assert(sizeof(SceneShaderParamRecord) == 0x460, "SceneShaderParamRecord size");
static_assert(offsetof(SceneShaderParamRecord, m_id) == 0x224, "id");
static_assert(offsetof(SceneShaderParamRecord, m_blend) == 0x314, "blend");
static_assert(offsetof(SceneShaderParamRecord, m_unk368) == 0x368, "368");

// A record that is mixed into the first one of its set.
struct SceneShaderParamLayerInfo {
    SceneShaderParamLayerInfo() { Clear(); }
    void Clear();  // 0x1402d4a50

    int m_id;            // of the record
    unsigned int m_parts;
    int m_unk08;
    int m_enable;        // +0x0c
    int m_unk10;
    int m_unk14;
    int m_unk18;
    int m_unk1c;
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
    __forceinline void Reset() {
        m_layer_num = 0;
        m_id = -1;
        m_screen = 0;
        m_unk23c = 0;
        for (int i = 0; i < LAYER_NUM; ++i) m_layers[i] = SceneShaderParamLayer();
    }

    SceneShaderParamLayer m_layers[LAYER_NUM];
    unsigned int m_layer_num;  // +0x230
    int m_id;                  // +0x234
    unsigned int m_screen;     // +0x238
    int m_unk23c;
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
        PART_FOG = 1 << 1,
        PART_HEIGHT_FOG = 1 << 2,
        PART_GLARE = 1 << 3,
        PART_SHADOW = 1 << 4,
        PART_05 = 1 << 5,
        PART_06 = 1 << 6,
        PART_07 = 1 << 7,
        PART_08 = 1 << 8,
        PART_09 = 1 << 9,
        PART_10 = 1 << 10,
        PART_11 = 1 << 11,
        PART_14 = 1 << 14,
        PART_15 = 1 << 15,
        PART_16 = 1 << 16,
        PART_17 = 1 << 17,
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
    void StartSet(int id, int unk, unsigned int bank, unsigned int screen);                 // 0x1402d0fb0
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
    __forceinline void ApplyLayer(int id, unsigned int screen, unsigned int parts, unsigned int bank) {
        if (m_banks != nullptr && parts != 0) {
            const SceneShaderParamRecord* record = FindRecord(id, bank);
            if (record != nullptr) Apply(record, parts, screen);
        }
    }
    SceneShaderParamRecord* FindLayerRecord(int id, int bank);               // 0x1402d0b20
    const SceneShaderParamRecord* FindRecord(int id, unsigned int bank);     // 0x1402d14a0
    void LoadSets(const SceneShaderParamFile* file, unsigned int bank);      // 0x1402d2370
    void StartSet(const SceneShaderParamSet& set, int unk, unsigned int screen);                    // 0x1402d2700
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
