#include "Eva/EmSpriteBatch.h"
#include "Eva/EmDrawContext.h"
#include <string.h>
#include "XG/Heap.h"

namespace XG {
namespace Eva {

static const EmPrimitiveType triangle_strip = static_cast<EmPrimitiveType>(5);

// Queues the visible actions of a node tree (sub_18007c270). GUESS: name.
void CollectSpriteActions(IEmSpriteNode* node);

IEmSpriteBatch::IEmSpriteBatch(const IEmSpriteBatch&) {}

IEmSpriteBatch::~IEmSpriteBatch() {}

IEmSpriteBatch* IEmSpriteBatch::Instantiate(const char* name, int line, const char* file, void* allocator) {
    return CreateSpriteBatch(name, line, file, allocator);
}

__declspec(noinline) void EmSpriteBatchEntry::operator delete(void* p) {
    EmSpriteWork* work = GetSpriteWork();
    work->m_entry_pool.FreeInline(static_cast<EmSpriteBatchEntry*>(p));
}

// By reference: a plain read of the field does not give the retail registers.
static __forceinline const EmSpriteBatchEntry::Fix& GetStepScale() { return GetSpriteWork()->m_step_scale; }

struct EmSpriteBatch::RemoveFunction {
    void operator()(EmSpriteBatchEntry* entry) const {
        entry->Unlink();
        delete entry;
    }
};

struct EmSpriteBatch::ResetFunction {
    void operator()(EmSpriteBatchEntry* entry) const { entry->node->Reset(); }
};

struct EmSpriteBatch::UpdateFunction {
    void operator()(EmSpriteBatchEntry* entry) const {
        if ((entry->flags & FLAG_RELEASE_FINISHED) && entry->node->IsFinished()) {
            entry->Unlink();
            delete entry;
        } else if (entry->time.value >= entry->delay.value) {
            entry->node->Update();
        } else {
            entry->time.value += GetStepScale().value;
        }
    }
};

struct EmSpriteBatch::CollectFunction {
    void operator()(EmSpriteBatchEntry* entry) const {
        if (entry->time.value >= entry->delay.value) CollectSpriteActions(entry->node);
    }
};

struct EmSpriteBatch::SetTechniqueFunction {
    int technique;
    int slot;
    void operator()(EmSpriteBatchEntry* entry) const { entry->node->SetTechnique(technique, slot); }
};

struct EmSpriteBatch::AddFrameFixFunction {
    Fix frame;
    void operator()(EmSpriteBatchEntry* entry) const {
        IEmSpriteNode* node = entry->node;
        node->AddFrameFix(Fix(frame));
    }
};
struct EmSpriteBatch::AddFramePerFunction {
    float per;
    void operator()(EmSpriteBatchEntry* entry) const { entry->node->AddFramePer(per); }
};
struct EmSpriteBatch::SetFrameFixFunction {
    Fix frame;
    void operator()(EmSpriteBatchEntry* entry) const {
        IEmSpriteNode* node = entry->node;
        node->SetFrameFix(Fix(frame));
    }
};
struct EmSpriteBatch::SetFramePerFunction {
    float per;
    void operator()(EmSpriteBatchEntry* entry) const { entry->node->SetFramePer(per); }
};
struct EmSpriteBatch::SetStepFixFunction {
    Fix step;
    void operator()(EmSpriteBatchEntry* entry) const {
        IEmSpriteNode* node = entry->node;
        node->SetStepFix(Fix(step));
    }
};
struct EmSpriteBatch::SetStepCountFunction {
    int count;
    void operator()(EmSpriteBatchEntry* entry) const { entry->node->SetStepCount(count); }
};
struct EmSpriteBatch::IsFinishedFunction {
    int result;
    void operator()(EmSpriteBatchEntry* entry) {
        if (result) result = entry->node->IsFinished();
    }
};
struct EmSpriteBatch::SetFlagFunction {
    unsigned int flag;
    int on;
    void operator()(EmSpriteBatchEntry* entry) const { entry->node->SetFlag(flag, on); }
};

// Calls the function for each selected entry. The function may remove it.
template <class Function>
__declspec(noinline) void EmSpriteBatch::forEach(Function& function, unsigned int index, int eval) const {
    EmSpriteBatchEntry* entry = m_head->next;
    switch (eval) {
        case kBatchEval_Any:
            while (entry != m_tail) {
                EmSpriteBatchEntry* next = entry->next;
                if (entry->index & index) function(entry);
                entry = next;
            }
            break;
        case kBatchEval_All:
            while (entry != m_tail) {
                EmSpriteBatchEntry* next = entry->next;
                if ((entry->index & index) == entry->index) function(entry);
                entry = next;
            }
            break;
        case kBatchEval_Equal:
            while (entry != m_tail) {
                EmSpriteBatchEntry* next = entry->next;
                if (entry->index == index) function(entry);
                entry = next;
            }
            break;
        case kBatchEval_Every:
            while (entry != m_tail) {
                EmSpriteBatchEntry* next = entry->next;
                function(entry);
                entry = next;
            }
            break;
    }
}

inline EmSpriteBatch::EmSpriteBatch() : m_head(0), m_tail(0) {
    m_head = GetSpriteWork()->m_entry_pool.Alloc();
    m_tail = GetSpriteWork()->m_entry_pool.Alloc();
    m_head->next = m_tail;
    m_tail->prev = m_head;
}

inline EmSpriteBatch::~EmSpriteBatch() {
    RemoveFunction function;
    forEach(function, ~0u, kBatchEval_Any);
    if (m_head) {
        delete m_head;
        m_head = 0;
    }
    if (m_tail) {
        delete m_tail;
        m_tail = 0;
    }
}

__declspec(noinline) IEmSpriteBatch* CreateSpriteBatch(const char* name, int line, const char* file, void* allocator) {
    return XG_NEW_ALIGNED(16) EmSpriteBatch;
}

void EmSpriteBatch::Uninstantiate() { delete this; }

void EmSpriteBatch::SetNode(IEmSpriteNode* node, unsigned int index, int flags, float delay) {
    if ((flags & FLAG_UNIQUE) && Contains(node)) return;
    EmSpriteBatchEntry* entry = GetSpriteWork()->m_entry_pool.Alloc();
    entry->node = node;
    entry->index = index;
    entry->delay = Fix::FromFloat(delay);
    entry->time = Fix::FromRaw(0);
    entry->flags |= flags;
    entry->Link(m_tail->prev, m_tail);
}

void EmSpriteBatch::Remove(unsigned int index, int eval) {
    RemoveFunction function;
    forEach(function, index, eval);
}

void EmSpriteBatch::RemoveNode(IEmSpriteNode* node) {
    EmSpriteBatchEntry* entry = m_head->next;
    while (entry != m_tail) {
        EmSpriteBatchEntry* next = entry->next;
        if (node == entry->node) {
            entry->Unlink();
            delete entry;
        }
        entry = next;
    }
}

void EmSpriteBatch::Reset(unsigned int index, int eval) {
    EnterCriticalSection(&g_sprite_lock);
    ResetFunction function;
    forEach(function, index, eval);
    LeaveCriticalSection(&g_sprite_lock);
}

void EmSpriteBatch::Update(unsigned int index, int eval) {
    EnterCriticalSection(&g_sprite_lock);
    UpdateFunction function;
    forEach(function, index, eval);
    LeaveCriticalSection(&g_sprite_lock);
}

void EmSpriteBatch::Draw(EmDrawContext* context, unsigned int index, int eval, int sort) {
    EmSpriteWork* work = GetSpriteWork();
    EnterCriticalSection(&g_sprite_lock);
    CollectFunction function;
    forEach(function, index, eval);
    work->m_draw_queue.Sort(sort);
    work->m_draw_queue.Draw(context);
    work->m_draw_queue.m_count = 0;
    LeaveCriticalSection(&g_sprite_lock);
}

void EmSpriteBatch::SetTechniqueByName(const char* name, int slot, unsigned int index, int eval) {
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    int technique = techniques->GetIndex(name);
    SetTechnique(technique, slot, index, eval);
}

void EmSpriteBatch::SetTechnique(int technique, int slot, unsigned int index, int eval) {
    SetTechniqueFunction function = {technique, slot};
    forEach(function, index, eval);
}

void EmSpriteBatch::AddFrameFix(const Fix& frame, unsigned int index, int eval) {
    AddFrameFixFunction function = {frame};
    forEach(function, index, eval);
}
void EmSpriteBatch::AddFrameInt(int frame, unsigned int index, int eval) {
    AddFrameFix(Fix::FromInt(frame), index, eval);
}
void EmSpriteBatch::AddFramePer(float per, unsigned int index, int eval) {
    AddFramePerFunction function = {per};
    forEach(function, index, eval);
}
void EmSpriteBatch::AddFrameFloat(float frame, unsigned int index, int eval) {
    AddFrameFix(Fix::FromFloat(frame), index, eval);
}

void EmSpriteBatch::SetFrameFix(const Fix& frame, unsigned int index, int eval) {
    SetFrameFixFunction function = {frame};
    forEach(function, index, eval);
}
void EmSpriteBatch::SetFrameInt(int frame, unsigned int index, int eval) {
    SetFrameFix(Fix::FromInt(frame), index, eval);
}
void EmSpriteBatch::SetFramePer(float per, unsigned int index, int eval) {
    SetFramePerFunction function = {per};
    forEach(function, index, eval);
}
void EmSpriteBatch::SetFrameFloat(float frame, unsigned int index, int eval) {
    SetFrameFix(Fix::FromFloat(frame), index, eval);
}

void EmSpriteBatch::SetStepFix(const Fix& step, unsigned int index, int eval) {
    SetStepFixFunction function = {step};
    forEach(function, index, eval);
}
void EmSpriteBatch::SetStepInt(int step, unsigned int index, int eval) {
    SetStepFix(Fix::FromInt(step), index, eval);
}
void EmSpriteBatch::SetStepCount(int count, unsigned int index, int eval) {
    SetStepCountFunction function = {count};
    forEach(function, index, eval);
}
void EmSpriteBatch::SetStepFloat(float step, unsigned int index, int eval) {
    SetStepFix(Fix::FromFloat(step), index, eval);
}

int EmSpriteBatch::IsFinished(unsigned int index, int eval) const {
    IsFinishedFunction function = {1};
    forEach(function, index, eval);
    return function.result;
}

void EmSpriteBatch::SetFlag(unsigned int flag, int on, unsigned int index, int eval) {
    SetFlagFunction function = {flag, on};
    forEach(function, index, eval);
}

int EmSpriteBatch::Contains(IEmSpriteNode* node) const {
    for (EmSpriteBatchEntry* entry = m_head->next; entry != m_tail; entry = entry->next) {
        if (node == entry->node) return 1;
    }
    return 0;
}

int EmSpriteBatch::GetCount() const {
    int count = 0;
    for (EmSpriteBatchEntry* entry = m_head->next; entry != m_tail; entry = entry->next) ++count;
    return count;
}

int IsEqualMatrix(const EmMatrix* a, const EmMatrix* b) {
    const float* x = &a->m[0][0];
    const float* y = &b->m[0][0];
    if (x[0] == y[0] && x[1] == y[1] && x[2] == y[2] && x[3] == y[3] && x[4] == y[4] && x[5] == y[5] &&
        x[6] == y[6] && x[7] == y[7] && x[8] == y[8] && x[9] == y[9] && x[10] == y[10] && x[11] == y[11] &&
        x[12] == y[12] && x[13] == y[13] && x[14] == y[14] && x[15] == y[15])
        return 1;
    return 0;
}

// ---------------------------------------------------------------------------

// Swap is true when b has to be drawn before a.
struct EmSpriteDrawQueue::CompareDescending {
    static bool Swap(const EmSpriteAction* a, const EmSpriteAction* b) {
        return b->EmSpriteAction::GetPolygonConst()->m_sort_z.value > a->EmSpriteAction::GetPolygonConst()->m_sort_z.value;
    }
};
struct EmSpriteDrawQueue::CompareAscending {
    static bool Swap(const EmSpriteAction* a, const EmSpriteAction* b) {
        return b->EmSpriteAction::GetPolygonConst()->m_sort_z.value < a->EmSpriteAction::GetPolygonConst()->m_sort_z.value;
    }
};
struct EmSpriteDrawQueue::CompareTexture {
    static bool Swap(const EmSpriteAction* a, const EmSpriteAction* b) {
        return b->EmSpriteAction::GetContextConst()->m_texture > a->EmSpriteAction::GetContextConst()->m_texture;
    }
};

// EmSpriteContext::IsEqual as LTCG inlined it.
static __forceinline int IsSameState(const EmSpriteContext* a, const EmSpriteContext* b) {
    if (a->m_texture == b->m_texture && a->m_state == b->m_state && a->m_blend.value == b->m_blend.value &&
        a->m_filter == b->m_filter && a->m_alpha_test == b->m_alpha_test && IsEqualMatrix(&a->m_matrix, &b->m_matrix))
        return 1;
    return 0;
}

__declspec(noinline) void EmSpriteDrawQueue::Sort(int sort_type) {
    switch (sort_type) {
        case kBatchSort_Descending:
            if (m_count) sortRange<CompareDescending>(0, m_count - 1);
            break;
        case kBatchSort_Ascending:
            if (m_count) sortRange<CompareAscending>(0, m_count - 1);
            break;
        case kBatchSort_Texture:
            if (m_count) sortRange<CompareTexture>(0, m_count - 1);
            break;
    }
}

template <class Compare>
__forceinline void EmSpriteDrawQueue::sortRange(unsigned int first, unsigned int last) {
    if (last <= first) return;
    unsigned int middle = (first + last) / 2;
    sort<Compare>(first, middle);
    sort<Compare>(middle + 1, last);
    merge<Compare>(first, middle + 1, last);
}

template <class Compare>
__declspec(noinline) void EmSpriteDrawQueue::sort(unsigned int first, unsigned int last) {
    sortRange<Compare>(first, last);
}

template <class Compare>
__declspec(noinline) void EmSpriteDrawQueue::merge(unsigned int first, unsigned int middle, unsigned int last) {
    unsigned int left_end = middle - 1;
    unsigned int count = last - first;
    unsigned int left = first;
    unsigned int right = middle;
    unsigned int out = first;
    while (left <= left_end && right <= last) {
        EmSpriteAction* a = m_actions[left];
        EmSpriteAction* b = m_actions[right];
        if (!Compare::Swap(a, b)) {
            m_work[out] = a;
            ++left;
        } else {
            m_work[out] = b;
            ++right;
        }
        ++out;
    }
    while (left <= left_end) m_work[out++] = m_actions[left++];
    while (right <= last) m_work[out++] = m_actions[right++];
    for (unsigned int i = 0; i <= count; ++i, --last) m_actions[last] = m_work[last];
}

void EmSpriteDrawQueue::Draw(EmDrawContext* context) {
    if (m_count == 0) return;
    GetSpriteWork()->Begin(context);
    EmSpriteContext invalid;
    invalid.SetInvalidValue();
    const EmSpriteContext* prev = &invalid;
    unsigned int i = 0;
    while (i < m_count) {
        EmSpriteAction* action = m_actions[i];
        const EmSpriteContext* current = action->GetContextConst();
        if (action->IsFunctionActive()) {
            action->Draw(context, prev);
            ++i;
            prev = &invalid;
            continue;
        }
        unsigned int last = i + 1;
        while (last < m_count) {
            EmSpriteAction* next = m_actions[last];
            const EmSpriteContext* other = next->GetContextConst();
            if (next->IsFunctionActive()) break;
            if (!IsSameState(other, current)) break;
            ++last;
        }
        current->Apply(context, prev);
        drawStrip(context, i, last);
        i = last;
        prev = current;
    }
    GetSpriteWork()->End(context);
}

// EmSpriteVertex as plain storage: the strip copies whole vertices.
struct StripVertex {
    float data[7];
};
static_assert(sizeof(StripVertex) == sizeof(EmSpriteVertex), "sprite vertex size");

// Joins the quads into one triangle strip: two repeated vertices between
// quads keep the strip going without a visible triangle.
__declspec(noinline) void EmSpriteDrawQueue::drawStrip(EmDrawContext* context, unsigned int first, unsigned int last) {
    if (first == last) return;
    unsigned int vertex_count = (last - first) * 6 - 2;
    unsigned int primitive_count = vertex_count - 2;
    unsigned int size = vertex_count * static_cast<unsigned int>(sizeof(EmSpriteVertex));
    GE::CmdUnit* list = context->m_ge_device_context.m_device.m_command_list;
    StripVertex* vertices = !list ? nullptr : static_cast<StripVertex*>(list->AllocateBuffer(size, 8));
    memcpy(&vertices[0], m_actions[first]->m_polygon.m_vertex, sizeof(m_actions[first]->m_polygon.m_vertex));
    unsigned int n = 4;
    for (unsigned int i = first + 1; i < last; ++i) {
        StripVertex* dst = &vertices[n];
        const StripVertex* src = &vertices[n - 1];
        *dst = *src;
        ++n;
        memcpy(&vertices[n + 1], m_actions[i]->m_polygon.m_vertex, sizeof(m_actions[i]->m_polygon.m_vertex));
        dst = &vertices[n];
        src = &vertices[n + 1];
        *dst = *src;
        n += 5;
    }
    context->m_ge_device_context.DrawPrimitiveDirect(triangle_strip, primitive_count, vertices, sizeof(EmSpriteVertex));
}

}  // namespace Eva
}  // namespace XG
