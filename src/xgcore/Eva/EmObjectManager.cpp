#include <new>
#include <string.h>
#include "Eva/EmObjectManager.h"
#include "Eva/EmDrawContext.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

EmMatrix* MultiplyMatrix(EmMatrix* dst, const EmMatrix* src);  // sub_18000f8e0, dst = dst * src
void MatrixToQuat(EmQuat* out, const EmMatrix* m);             // sub_18003bf70

class XGCORE_API EmModelGroupShared {
public:
    static unsigned __int64 CalcHeapSize(const EMO_MODEL_GROUP* group);
    EmModelGroupShared(const EMO_MODEL_GROUP* group, const EMO_MODEL_GROUP* source);
    ~EmModelGroupShared();
};

namespace {

// Blocks carved out of one allocation start on 16-byte boundaries.
inline unsigned __int64 alignSize(unsigned __int64 size) { return (size + 0xf) & ~0xfull; }
inline unsigned char* alignPtr(unsigned char* p) {
    return reinterpret_cast<unsigned char*>((reinterpret_cast<unsigned __int64>(p) + 0xf) & ~0xfull);
}


}  // namespace

// --- EmObjectShared -------------------------------------------------------

unsigned __int64 EmObjectShared::CalcHeapSize(const EMO_HEADER* header, unsigned int mode) {
    const EMO_MODEL_GROUP_HEAD* groups = reinterpret_cast<const EMO_MODEL_GROUP_HEAD*>(
        reinterpret_cast<const char*>(header) + header->model_group_offset);
    __int64 group_count = groups->count;
    __int64 node_count = reinterpret_cast<const EMO_NODE_HEAD*>(
        reinterpret_cast<const char*>(header) + header->skeleton_offset)->node_count;
    unsigned __int64 size = alignSize(sizeof(EmObjectShared));
    if (mode == 1 && header->size) size = alignSize(size + alignSize(header->size));
    size = alignSize(size + (node_count + 1) * sizeof(EmTRSNode));
    size = alignSize(size + node_count * sizeof(EmMatrix));
    size = alignSize(size + group_count * sizeof(EmModelGroupShared*));
    for (int i = 0; i < group_count; ++i)
        size = alignSize(size + EmModelGroupShared::CalcHeapSize(groups->GetGroup(i)));
    return size;
}

EmObjectShared::EmObjectShared(const EMO_HEADER* src, unsigned int mode) {
    unsigned char* p = alignPtr(reinterpret_cast<unsigned char*>(this) + sizeof(EmObjectShared));
    const EMO_HEADER* source = 0;
    if (mode == 1 && src->size) {
        unsigned char* copy = p;
        unsigned __int64 size = alignSize(src->size);
        p = alignPtr(p + size);
        memcpy(copy, src, size);
        header = reinterpret_cast<const EMO_HEADER*>(copy);
        source = src;
    } else {
        header = src;
    }
    const EMO_NODE_HEAD* head =
        reinterpret_cast<const EMO_NODE_HEAD*>(reinterpret_cast<const char*>(header) + header->skeleton_offset);
    node_head = head;
    nodes = head->node_offset ? reinterpret_cast<const EMO_NODE*>(reinterpret_cast<const char*>(head) + head->node_offset)
                              : 0;
    palette = head->palette_offset
                  ? reinterpret_cast<const EmMatrix*>(reinterpret_cast<const char*>(head) + head->palette_offset)
                  : 0;
    model_group_head = reinterpret_cast<const EMO_MODEL_GROUP_HEAD*>(reinterpret_cast<const char*>(header) +
                                                                     header->model_group_offset);
    node_count = head->node_count;
    model_group_count = model_group_head->count;
    material_count = model_group_head->material_count > 0 ? model_group_head->material_count : 0x100;

    // Node -1 is the root every top-level node hangs from.
    trs_nodes = reinterpret_cast<EmTRSNode*>(p);
    trs_nodes->parent = -1;
    trs_nodes->child = -1;
    trs_nodes->sibling = -1;
    trs_nodes->unk06 = -1;
    trs_nodes->unk08 = 0;
    trs_nodes->unk09 = 0;
    trs_nodes->flags = 0x8000;
    trs_nodes->length = 0.0f;
    trs_nodes->translate = EmMathConst::vW;
    reinterpret_cast<EmQuat&>(trs_nodes->rotate) = EmMathConst::qIdentity;
    ++trs_nodes;
    int i;
    for (i = 0; i < (int)node_count; ++i) {
        trs_nodes[i].parent = nodes[i].parent;
        trs_nodes[i].child = nodes[i].child;
        trs_nodes[i].sibling = nodes[i].sibling;
        trs_nodes[i].unk06 = nodes[i].unk06;
        trs_nodes[i].unk08 = nodes[i].unk08;
        trs_nodes[i].unk09 = nodes[i].unk09;
        trs_nodes[i].flags = nodes[i].flags;
        trs_nodes[i].length = nodes[i].length;
        trs_nodes[i].translate = nodes[i].matrix.Row(3);
        MatrixToQuat(reinterpret_cast<EmQuat*>(&trs_nodes[i].rotate), &nodes[i].matrix);
    }
    local_matrices = reinterpret_cast<EmMatrix*>(alignPtr(p + ((int)node_count + 1) * sizeof(EmTRSNode)));
    model_groups = reinterpret_cast<EmModelGroupShared**>(
        alignPtr(reinterpret_cast<unsigned char*>(local_matrices) + (int)node_count * sizeof(EmMatrix)));
    p = alignPtr(reinterpret_cast<unsigned char*>(model_groups) + model_group_count * sizeof(EmModelGroupShared*));
    for (i = 0; i < model_group_count; ++i) {
        const EMO_MODEL_GROUP* group = model_group_head->GetGroup(i);
        if (source) {
            const EMO_MODEL_GROUP_HEAD* src_head = reinterpret_cast<const EMO_MODEL_GROUP_HEAD*>(
                reinterpret_cast<const char*>(source) + source->model_group_offset);
            model_groups[i] = new (p) EmModelGroupShared(group, src_head->GetGroup(i));
        } else {
            model_groups[i] = new (p) EmModelGroupShared(group, 0);
        }
        p = alignPtr(p + EmModelGroupShared::CalcHeapSize(group));
    }
    for (i = 0; i < (int)node_count; ++i) {
        local_matrices[i] = nodes[i].matrix;
        int parent = nodes[i].parent;
        if (parent >= 0) MultiplyMatrix(&local_matrices[i], &local_matrices[parent]);
    }
    ref_count = 1;
    prev = 0;
    next = 0;
    crc32 = node_head->crc32;
    crc32_2 = node_head->crc32_2;
}

EmObjectShared::~EmObjectShared() {
    for (int i = 0; i < model_group_count; ++i) {
        if (model_groups[i]) {
            model_groups[i]->~EmModelGroupShared();
            model_groups[i] = 0;
        }
    }
}

// --- EmObjectManager ------------------------------------------------------

void EmObjectManager::Finalize() {
    if (!EmDraw::GetInstance()->m_contexts) return;
    EmResQueue<EmObject>& queue = EmDraw::GetInstance()->m_contexts[0]->m_ge_device_context.m_res_buffer.m_objects;
    CRITICAL_SECTION* cs = reinterpret_cast<CRITICAL_SECTION*>(queue.m_cs);
    unsigned int count = queue.m_count;
    for (unsigned int n = 0; n < count; ++n) {
        EmObject* object;
        EnterCriticalSection(cs);
        if (queue.m_count == 0) {
            object = queue.m_data[0];
        } else {
            if (queue.m_pow2)
                queue.m_head = (queue.m_head + 1) & (queue.m_capacity - 1);
            else
                queue.m_head = (queue.m_head + 1) % queue.m_capacity;
            --queue.m_count;
            object = queue.m_data[queue.m_head];
            queue.m_data[queue.m_head] = 0;
        }
        LeaveCriticalSection(cs);
        ReleaseObject(object);
    }
}

EmObject* EmObjectManager::CreateObject(const EMO_HEADER* header, unsigned int buffer_count, unsigned int mode) {
    if (!header) return 0;
    char signature[4] = {'#', 'E', 'M', 'O'};
    if (*reinterpret_cast<const unsigned int*>(header->signature) != *reinterpret_cast<unsigned int*>(signature))
        return 0;
    if (0xfffe != header->endian) return 0;
    EmObjectShared* shared = createShared(header, mode);
    if (!shared) return 0;
    void* memory = xgHeapAlloc(EmObject::CalcHeapSize(shared, buffer_count), 16);
    return new (memory) EmObject(shared, buffer_count);
}

void EmObjectManager::ReleaseObject(EmObject* object) {
    if (!object) return;
    EmObjectShared* shared = const_cast<EmObjectShared*>(object->m_shared);
    delete object;
    releaseShared(shared);
}

EmObjectShared* EmObjectManager::createShared(const EMO_HEADER* header, unsigned int mode) {
    EmScopedLock lock(m_cs);
    EmObjectShared* shared = m_head;
    if (mode == 1 && header->size) {
        const EMO_NODE_HEAD* head =
            reinterpret_cast<const EMO_NODE_HEAD*>(reinterpret_cast<const char*>(header) + header->skeleton_offset);
        for (; shared; shared = shared->next)
            if (shared->crc32 == head->crc32 && head->crc32_2 == shared->crc32_2) break;
    } else {
        for (; shared; shared = shared->next)
            if (shared->header == header) break;
    }
    if (shared) {
        shared->AddRef();
        return shared;
    }
    void* memory = xgHeapAlloc(EmObjectShared::CalcHeapSize(header, mode), 16);
    shared = new (memory) EmObjectShared(header, mode);
    if (shared) {
        if (m_tail) {
            m_tail->SetNext(shared);
            shared->SetPrev(m_tail);
        } else {
            m_head = shared;
            shared->SetPrev(0);
        }
        m_tail = shared;
        shared->SetNext(0);
        ++m_count;
    }
    return shared;
}

void EmObjectManager::releaseShared(EmObjectShared* shared) {
    EnterCriticalSection(&m_cs);
    --shared->ref_count;
    if (shared->ref_count <= 0) {
        if (shared->prev)
            shared->prev->next = shared->next;
        else
            m_head = shared->next;
        if (shared->next)
            shared->next->prev = shared->prev;
        else
            m_tail = shared->prev;
        delete shared;
        --m_count;
    }
    LeaveCriticalSection(&m_cs);
}

__declspec(noinline) EmObjectManager* EmObjectManager::GetInstance() {
    static EmObjectManager s_instance;
    return &s_instance;
}

EmObjectManager* EmObjectManager::Instantiate(const char*, int, const char*) { return GetInstance(); }

}  // namespace Eva
}  // namespace XG
