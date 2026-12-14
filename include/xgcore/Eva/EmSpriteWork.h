#pragma once
#include <windows.h>
#include "Eva/EmSprite.h"

// Internal sprite system state shared by the EmSprite* units. Nothing here is
// exported; names and layouts are GUESSES from how the exported functions use
// it.

namespace XG {
namespace GE {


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
    virtual void vf06();
    virtual void vf07();
    virtual int GetDefaultTechnique(int slot);                  // [8] GUESS
    virtual void vf09();
    virtual void vf10();
    virtual class IEmSpriteFunction* FindFunction(int id);      // [11] GUESS
    virtual void vf12();
    virtual int IsTransform3DEnable();                          // [13] GUESS
    virtual EmSpriteTransform3D* GetTransform3D();              // [14] GUESS

    void Begin(EmDrawContext* context);
    void End(EmDrawContext* context);
    void DebugBegin(EmDrawContext* context);
    void DebugEnd(EmDrawContext* context);

    // m_matrix makes the struct 16-byte aligned, so MSVC pads the vfptr to 0x10.
    char m_unk010[0x100];
    EmFixedStack<EmSpriteAccum> m_accum_stack;  // 0x110
    char m_unk128[0x28];
    unsigned int* m_sampler_ids;                // 0x150
    char m_unk158[8];
    int m_sampler_enable;                       // 0x160
    char m_unk164[0x34];
    EmSpriteControl::Fix m_step_scale;          // 0x198: action frame step
    char m_unk1a0[0x90];
    EmMatrix m_matrix;                          // 0x230: default sprite matrix
};
static_assert(offsetof(EmSpriteWork, m_accum_stack) == 0x110, "EmSpriteWork layout");
static_assert(offsetof(EmSpriteWork, m_matrix) == 0x230, "EmSpriteWork layout");

// Per-action draw hook the sprite system looks up by the function track's id.
// GUESS: name and method names.
class IEmSpriteFunction {
public:
    virtual void Attach(class IEmSpriteAction* action) = 0;
    virtual void PreDraw(class IEmSpriteAction* action, EmDrawContext* context) = 0;
    virtual void PostDraw(class IEmSpriteAction* action, EmDrawContext* context) = 0;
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
