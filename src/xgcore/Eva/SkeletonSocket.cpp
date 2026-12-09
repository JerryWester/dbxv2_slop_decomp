#define _CRT_SECURE_NO_WARNINGS
#include "XG/Heap.h"
#include "Eva/Skeleton.h"
#include <new>
#include <string.h>

namespace XG {
namespace Eva {

static_assert(sizeof(SkeletonSocket) == 0xf0, "SkeletonSocket size");

Transform* ComposeTransform(Transform* parent, const Transform* local);  // sub_180010840
void QuatToMatrix(EmMatrix* out, const EmQuat* rotation);                  // sub_1800117c0

namespace {

inline void SetIdentity(Transform& transform) {
    _mm_storeu_ps(&transform.translate.x, EmMathConst::vW.v);
    _mm_storeu_ps(&transform.rotate.x, EmMathConst::qIdentity.v);
    _mm_storeu_ps(&transform.scale.x, EmMathConst::vOne.v);
}

inline void MakeSocketMatrix(EmMatrix& matrix, const Transform& transform) {
    QuatToMatrix(&matrix, reinterpret_cast<const EmQuat*>(&transform.rotate));
    matrix.r[0] = _mm_mul_ps(_mm_set1_ps(transform.scale.x), matrix.r[0]);
    matrix.r[1] = _mm_mul_ps(_mm_set1_ps(transform.scale.y), matrix.r[1]);
    matrix.r[2] = _mm_mul_ps(_mm_set1_ps(transform.scale.z), matrix.r[2]);
    matrix.r[3] = transform.translate.v;
}

}  // namespace

SkeletonSocket::SkeletonSocket(const char* node_name, const char* name, const Transform& bind)
    : m_node_name(nullptr), m_node_index(-1), m_name(nullptr), m_index(-1) {
    SetIdentity(m_bind);
    SetIdentity(m_local);
    SetIdentity(m_global);
    memset(&m_global_matrix, 0, sizeof(m_global_matrix));

    // The strings follow the object in its allocation.
    char* names = reinterpret_cast<char*>(this + 1);
    if (node_name) {
        m_node_name = names;
        size_t length = strlen(node_name);
        strcpy(names, node_name);
        names += length + 1;
    }
    if (name) {
        m_name = names;
        strcpy(names, name);
    }

    m_bind = bind;
    m_local = bind;
    m_global = bind;
    MakeSocketMatrix(m_global_matrix, m_global);
}

SkeletonSocket* SkeletonSocket::Allocate(const char* node_name, const char* name, const Transform& bind) {
    size_t size = sizeof(SkeletonSocket);
    if (node_name)
        size += strlen(node_name) + 1;
    if (name)
        size += strlen(name) + 1;

    const size_t alignment = 16;
    size = (size + alignment - 1) & ~(alignment - 1);
    void* storage = xgHeapAlloc(size, alignment);
    if (!storage)
        return nullptr;
    return new (storage) SkeletonSocket(node_name, name, bind);
}

SkeletonSocket* CreateSkeletonSocket(const char* node_name, const char* name, const Transform& bind) {
    return SkeletonSocket::Allocate(node_name, name, bind);
}

SkeletonSocket* DuplicateSkeletonSocket(const SkeletonSocket* socket) {
    SkeletonSocket* copy = nullptr;
    if (socket) {
        copy = SkeletonSocket::Allocate(socket->m_node_name, socket->m_name, socket->m_bind);
        if (copy) {
            copy->m_local = socket->m_local;
            copy->m_global = socket->m_global;
            copy->m_global_matrix = socket->m_global_matrix;
        }
    }
    return copy;
}

void SkeletonSocket::CalcSocketGlobalTransform(const Transform& parent) {
    Transform global = parent;
    m_global = *ComposeTransform(&global, &m_local);
}

void SkeletonSocket::CalcSocketGlobalMatrix() {
    MakeSocketMatrix(m_global_matrix, m_global);
}

}  // namespace Eva
}  // namespace XG
