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

// Screen area sprites are laid out in.
struct EmSpriteScreen {
    float width;   // 0x00
    float height;  // 0x04
    float x;       // 0x08
    float y;       // 0x0c
};

struct EmSpriteWork {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual EmSpriteScreen GetScreen();  // [5] GUESS

    void Begin(EmDrawContext* context);
    void End(EmDrawContext* context);
    void DebugBegin(EmDrawContext* context);
    void DebugEnd(EmDrawContext* context);

    char m_unk008[0x108];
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
// Matrix helpers, out of line in the original. GUESS: names.
void TranslateMatrix(EmMatrix* dst, const EmMatrix* src, float x, float y, float z);  // sub_180081600
void RotationAxisMatrix(EmMatrix* dst, const EmVector* axis, float s, float c);      // sub_18003c140
EmMatrix* MultiplyMatrix(EmMatrix* dst, const EmMatrix* src);                          // sub_18000f8e0

}  // namespace Eva
}  // namespace XG
