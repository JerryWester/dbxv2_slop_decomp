#pragma once
#include <windows.h>
#include <new>
#include "Eva/EmSprite.h"
#include "Eva/EmHandlePool.h"
#include "Eva/EmSampler.h"
#include "Eva/IEmSpriteSystem.h"

// Internal sprite system state shared by the EmSprite* units. Nothing here is
// exported; names and layouts are GUESSES from how the exported functions use
// it.

namespace XG {
namespace Eva {

template <class T>
struct EmFixedStack {
    EmFixedStack() : m_buffer(nullptr), m_data(nullptr), m_capacity(0), m_count(0) {}
    ~EmFixedStack() { Finalize(); }

    __declspec(noinline) void Initialize(unsigned int capacity) {
        Finalize();
        m_capacity = capacity;
        m_buffer = XG_NEW_ALIGNED(16) T[capacity];
        m_data = m_buffer;
    }
    __forceinline void Finalize() {
        if (m_buffer) {
            delete[] m_buffer;
            m_buffer = nullptr;
        }
        m_data = nullptr;
        m_capacity = 0;
        m_count = 0;
    }
    __declspec(noinline) void Push(const T& value) { PushInline(value); }
    __forceinline void PushInline(const T& value) {
        if (m_count < m_capacity) m_data[m_count++] = value;
    }

    T* m_buffer;             // 0x00
    T* m_data;               // 0x08
    unsigned int m_capacity; // 0x10
    unsigned int m_count;    // 0x14
};

template <class T>
struct EmFixedArray {
    EmFixedArray() : m_data(nullptr), m_size(0) {}
    ~EmFixedArray() { Finalize(); }

    __forceinline void Initialize(unsigned int size) {
        Finalize();
        m_size = size;
        m_data = XG_NEW_ALIGNED(16) T[size];
    }
    __forceinline void Finalize() {
        if (m_data) {
            delete[] m_data;
            m_data = nullptr;
        }
        m_size = 0;
    }

    T* m_data;            // 0x00
    unsigned int m_size;  // 0x08
};

// Sampler settings of a sprite, used to look up a shared sampler.
struct EmSpriteSamplerHandle;
struct EmSpriteSamplerKey {
    void Set(const EmSpriteSamplerHandle& handle);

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

// One shared sampler for each combination of the sprite sampler settings, then
// the default sampler.
class EmSpriteSamplerTable {
public:
    EmSpriteSamplerTable() : m_ids(nullptr), m_count(0) {}
    ~EmSpriteSamplerTable() {
        if (m_ids) {
            delete[] m_ids;
            m_ids = nullptr;
        }
        m_count = 0;
    }
    void Initialize();
    void Finalize();

    unsigned int* m_ids;   // 0x00
    unsigned int m_count;  // 0x08
};

// Fixed pool of sprite objects inside the sprite system. GUESS: name.
template <class T>
struct EmSpriteObjectPool {
    EmSpriteObjectPool()
        : m_buffer(nullptr), m_data(nullptr), m_free(nullptr), m_used(nullptr), m_capacity(0), m_count(0), m_peak(0) {
        InitializeCriticalSectionAndSpinCount(&m_cs, 0);
    }
    ~EmSpriteObjectPool() {
        Finalize();
        DeleteCriticalSection(&m_cs);
    }

    // One block holds the objects, the free list and the used flags.
    __declspec(noinline) void Initialize(unsigned int capacity) {
        Finalize();
        m_capacity = capacity;
        m_buffer = XG_NEW_ALIGNED(16) char[(sizeof(T) + sizeof(T*) + 1) * static_cast<size_t>(capacity)];
        T* data = reinterpret_cast<T*>(m_buffer);
        m_data = data;
        m_free = reinterpret_cast<T**>(m_buffer + sizeof(T) * m_capacity);
        m_used = reinterpret_cast<unsigned char*>(m_buffer + (sizeof(T) + sizeof(T*)) * m_capacity);
        for (unsigned int i = 0; i < m_capacity; ++i) {
            m_free[i] = &data[i];
            m_used[i] = 0;
        }
    }
    __forceinline void Finalize() {
        if (m_buffer) {
            delete[] m_buffer;
            m_buffer = nullptr;
        }
        m_data = nullptr;
        m_free = nullptr;
        m_used = nullptr;
        m_capacity = 0;
        m_count = 0;
        m_peak = 0;
    }

    char* m_buffer;           // 0x00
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
    EmSpriteDrawQueue() : m_actions(nullptr), m_work(nullptr), m_capacity(0), m_count(0) {}
    ~EmSpriteDrawQueue() { Finalize(); }
    void Initialize(unsigned int capacity);
    __forceinline void Finalize() {
        if (m_actions) {
            delete[] m_actions;
            m_actions = nullptr;
        }
        if (m_work) {
            delete[] m_work;
            m_work = nullptr;
        }
        m_capacity = 0;
        m_count = 0;
    }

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
    EmSpriteWork();
    ~EmSpriteWork();

    void Uninstantiate();
    int Initialize(const EmSpriteSystemDesc* desc);
    void Finalize();
    int IsInitialized() const;
    const EmMatrix& GetMatrix() const;
    void GetScreen(EmSpriteScreen* screen) const;
    void GetLayoutRect(EmSpriteLayoutRect* rect) const;
    float GetStepScale() const;
    int GetDefaultTechnique(int slot);
    void GetZBufferState(EmSpriteZBuffer* state) const;
    void GetInfo(EmSpriteSystemInfo* info) const;
    IEmSpriteFunction* FindFunction(int id);
    const IEmSpriteFunction* FindFunctionConst(int id) const;
    int IsTransform3DEnable();
    EmSpriteTransform3D* GetTransform3D();
    void SetMatrix(const EmMatrix& matrix);
    void SetScreen(const EmSpriteScreen* screen);
    void SetLayoutRect(const EmSpriteLayoutRect* rect);
    void SetStepScale(float scale);
    void SetDefaultTechniqueByName(const char* name, int slot);
    void SetDefaultTechnique(int technique, int slot);
    void SetZBufferState(const EmSpriteZBuffer* state);
    void SetFunction(int id, IEmSpriteFunction* function);
    void SetTransform3DEnable(int enable);
    void SetTransform3D(const EmSpriteTransform3D& transform);
    IEmSpriteAction* GetPooledAction(unsigned int index);

    void Begin(EmDrawContext* context);
    void End(EmDrawContext* context);
    void DebugBegin(EmDrawContext* context);
    void DebugEnd(EmDrawContext* context);

    EmSpriteObjectPool<EmSpriteAction> m_action_pool;      // 0x008
    EmSpriteObjectPool<EmSpriteNode> m_node_pool;          // 0x060
    EmSpriteObjectPool<EmSpriteBatchEntry> m_entry_pool;   // 0x0b8
    EmFixedStack<EmSpriteAccum> m_accum_stack;             // 0x110
    EmFixedArray<IEmSpriteFunction*> m_functions;          // 0x128: draw hooks by id
    EmSpriteDrawQueue m_draw_queue;                        // 0x138
    EmSpriteSamplerTable m_samplers;                       // 0x150
    int m_sampler_enable;                                  // 0x160
    char m_unk164[4];
    EmSpriteScreen m_screen;                               // 0x168
    EmSpriteLayoutRect m_layout_rect;                      // 0x178
    EmSpriteZBuffer m_zbuffer;                             // 0x188
    EmSpriteControl::Fix m_step_scale;                     // 0x198: action frame step
    int m_techniques[3];                                   // 0x1a0: -1 for the default of the slot
    EmMatrix m_base_matrix;                                // 0x1b0
    EmMatrix m_projection;                                 // 0x1f0: screen pixels to clip space
    EmMatrix m_matrix;                                     // 0x230: m_base_matrix * m_projection
    EmSpriteOrigin m_origins[3];                           // 0x270: left/top, right/bottom, centre
    int m_transform3d_enable;                              // 0x288
    EmSpriteTransform3D m_transform3d;                     // 0x290
    int m_initialized;                                     // 0x320

private:
    void updateProjection();
    void updateOrigins();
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
