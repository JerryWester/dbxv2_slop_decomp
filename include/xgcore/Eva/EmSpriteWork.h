#pragma once
#include <windows.h>
#include "Eva/EmSprite.h"

// Internal sprite system state shared by the EmSprite* units. Nothing here is
// exported; names and layouts are GUESSES from how the exported functions use
// it.

namespace XG {
namespace GE {

struct SamplerCreationDesc {
    unsigned int filter_min;      // 0x00
    unsigned int filter_mag;      // 0x04
    unsigned int filter_mip;      // 0x08
    unsigned int unk0c;
    unsigned int address_u;       // 0x10
    unsigned int address_v;       // 0x14
    unsigned int address_w;       // 0x18
    float mip_lod_bias;           // 0x1c
    unsigned int max_anisotropy;  // 0x20
    unsigned int comparison;      // 0x24
    unsigned int border_color;    // 0x28
    float min_lod;                // 0x2c
    float max_lod;                // 0x30
};

}  // namespace GE

namespace Eva {

class XGCORE_API EmSamplerMemoryPool {
    friend class EmSpriteContext;

public:
    unsigned int CreateAddSampler(const GE::SamplerCreationDesc& desc);
    void Remove(unsigned int id) throw();
    void SetSampler(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot, unsigned int id);

private:
    static EmSamplerMemoryPool* m_pInstance;
};

template <class T>
struct EmFixedStack {
    void* m_unk00;
    T* m_data;               // 0x08
    unsigned int m_capacity; // 0x10
    unsigned int m_count;    // 0x14

    void Push(const T& value);
};

// Sampler settings of a sprite, used to look up a shared sampler.
struct EmSpriteSamplerKey {
    unsigned int address_u;
    unsigned int address_v;
    unsigned int filter_min;
    unsigned int filter_mag;
    unsigned int filter_mip;
};

struct EmSpriteSamplerHandle {
    EmSpriteSamplerHandle() : index(0) {}
    void Find(const EmSpriteSamplerKey& key);
    int IsValid() const { return ~(index >> 31) & 1; }

    unsigned int index;
};

struct EmSpriteWork {
    void Begin(EmDrawContext* context);
    void End(EmDrawContext* context);
    void DebugBegin(EmDrawContext* context);
    void DebugEnd(EmDrawContext* context);

    char m_unk000[0x110];
    EmFixedStack<EmSpriteAccum> m_accum_stack;  // 0x110
    char m_unk128[0x28];
    unsigned int* m_sampler_ids;                // 0x150
    char m_unk158[8];
    int m_sampler_enable;                       // 0x160
};

EmSpriteWork* GetSpriteWork();
EmSpriteAccum* GetDefaultSpriteAccum();
extern CRITICAL_SECTION g_sprite_lock;

// Out of line in the original (not exported).
int IsEqualMatrix(const EmMatrix* a, const EmMatrix* b);
void TransposeMatrix(EmMatrix* dst, const EmMatrix* src);

}  // namespace Eva
}  // namespace XG
