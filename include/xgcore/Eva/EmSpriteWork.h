#pragma once
#include <windows.h>
#include <new>
#include "Eva/EmSprite.h"
#include "Eva/EmHandlePool.h"
#include "Eva/IEmSpriteSystem.h"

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

// Fixed pool of sprite objects inside the sprite system. GUESS: name.
template <class T>
struct EmSpriteObjectPool {
    void* m_unk00;
    T* m_data;                // 0x08
    T** m_free;               // 0x10
    unsigned char* m_used;    // 0x18
    unsigned int m_capacity;  // 0x20
    unsigned int m_count;     // 0x24
    unsigned int m_peak;      // 0x28
    CRITICAL_SECTION m_cs;    // 0x30

    __declspec(noinline) T* Alloc() {
        EmScopedLock lock(m_cs);
        if (m_count >= m_capacity) return nullptr;
        T* object = new (m_free[m_count++]) T;
        m_used[static_cast<size_t>(reinterpret_cast<char*>(object) - reinterpret_cast<char*>(m_data)) / sizeof(T)] = 1;
        if (m_peak < m_count) m_peak = m_count;
        return object;
    }

    __declspec(noinline) void Free(T* object) { FreeInline(object); }
    __forceinline void FreeInline(T* object) {
        if (!object) return;
        EmScopedLock lock(m_cs);
        if (m_count > 0) {
            object->~T();
            m_free[--m_count] = object;
            m_used[static_cast<size_t>(reinterpret_cast<char*>(object) - reinterpret_cast<char*>(m_data)) / sizeof(T)] = 0;
        }
    }
};

class EmSpriteAction;
class EmSpriteNode;
struct EmSpriteBatchEntry;

// Actions collected for one Draw of a sprite batch (Eva/IEmSpriteBatch.cpp).
class EmSpriteDrawQueue {
public:
    __forceinline void Add(EmSpriteAction* action);
    void Sort(int sort);
    void Draw(EmDrawContext* context);

    EmSpriteAction** m_actions;  // 0x00
    EmSpriteAction** m_work;     // 0x08: second array of the merge sort
    unsigned int m_capacity;     // 0x10
    unsigned int m_count;        // 0x14

private:
    struct CompareDescending;
    struct CompareAscending;
    struct CompareTexture;

    template <class Compare>
    void sortRange(unsigned int first, unsigned int last);
    template <class Compare>
    void sort(unsigned int first, unsigned int last);
    template <class Compare>
    void merge(unsigned int first, unsigned int middle, unsigned int last);
    void drawStrip(EmDrawContext* context, unsigned int first, unsigned int last);
};

// Screen position a node can be laid out from.
struct EmSpriteOrigin {
    float x, y;
};

// The concrete sprite system.
struct EmSpriteWork : public IEmSpriteSystem {
    void Begin(EmDrawContext* context);
    void End(EmDrawContext* context);
    void DebugBegin(EmDrawContext* context);
    void DebugEnd(EmDrawContext* context);

    EmSpriteObjectPool<EmSpriteAction> m_action_pool;      // 0x008
    EmSpriteObjectPool<EmSpriteNode> m_node_pool;          // 0x060
    EmSpriteObjectPool<EmSpriteBatchEntry> m_entry_pool;   // 0x0b8
    EmFixedStack<EmSpriteAccum> m_accum_stack;  // 0x110
    char m_unk128[0x10];
    EmSpriteDrawQueue m_draw_queue;             // 0x138
    unsigned int* m_sampler_ids;                // 0x150
    char m_unk158[8];
    int m_sampler_enable;                       // 0x160
    char m_unk164[0x34];
    EmSpriteControl::Fix m_step_scale;          // 0x198: action frame step
    char m_unk1a0[0x90];
    EmMatrix m_matrix;                          // 0x230: default sprite matrix
    EmSpriteOrigin m_origins[3];                // 0x270: left/top, right/bottom, centre (GUESS)
};
static_assert(offsetof(EmSpriteWork, m_action_pool) == 0x8, "EmSpriteWork layout");
static_assert(offsetof(EmSpriteWork, m_accum_stack) == 0x110, "EmSpriteWork layout");
static_assert(offsetof(EmSpriteWork, m_draw_queue) == 0x138, "EmSpriteWork layout");
static_assert(offsetof(EmSpriteWork, m_step_scale) == 0x198, "EmSpriteWork layout");
static_assert(offsetof(EmSpriteWork, m_origins) == 0x270, "EmSpriteWork layout");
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

__forceinline void EmSpriteDrawQueue::Add(EmSpriteAction* action) {
    EnterCriticalSection(&g_sprite_lock);
    m_actions[m_count] = action;
    m_count++;
    LeaveCriticalSection(&g_sprite_lock);
}

// Inline bodies of EmSpriteAccum::GetTop, Push(nullptr) and Pop: the original
// inlines them in other units (link-time inlining).
__forceinline EmSpriteAccum* GetTopSpriteAccum() {
    EmSpriteWork* work = GetSpriteWork();
    if (work->m_accum_stack.m_count == 0) return GetDefaultSpriteAccum();
    return &work->m_accum_stack.m_data[work->m_accum_stack.m_count - 1];
}
__forceinline void PushSpriteAccum() {
    EnterCriticalSection(&g_sprite_lock);
    EmFixedStack<EmSpriteAccum>& stack = GetSpriteWork()->m_accum_stack;
    stack.Push(stack.m_count == 0 ? *GetDefaultSpriteAccum() : stack.m_data[stack.m_count - 1]);
}
__forceinline void PopSpriteAccum() {
    EmSpriteWork* work = GetSpriteWork();
    if (work->m_accum_stack.m_count == 0) GetDefaultSpriteAccum();
    else work->m_accum_stack.m_count--;
    LeaveCriticalSection(&g_sprite_lock);
}

// Out of line in the original (not exported).
int IsEqualMatrix(const EmMatrix* a, const EmMatrix* b);
void TransposeMatrix(EmMatrix* dst, const EmMatrix* src);
// Matrix helpers, out of line in the original. GUESS: names.
void TranslateMatrix(EmMatrix* dst, const EmMatrix* src, float x, float y, float z);  // sub_180081600
void RotationAxisMatrix(EmMatrix* dst, const EmVector* axis, float s, float c);      // sub_18003c140
EmMatrix* MultiplyMatrix(EmMatrix* dst, const EmMatrix* src);                          // sub_18000f8e0

}  // namespace Eva
}  // namespace XG
