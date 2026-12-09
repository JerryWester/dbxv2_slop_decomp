#include "XG/Heap.h"
#include "Eva/Skeleton.h"
#include <string.h>

namespace XG {
namespace Eva {

Transform* ComposeTransform(Transform* parent, const Transform* local);  // sub_180010840
void QuatToMatrix(EmMatrix* out, const EmQuat* rotation);                  // sub_1800117c0

namespace {
template <class Vector>
__declspec(noinline) void AppendSocketEntry(Vector& entries, const typename Vector::value_type& entry) {
    entries.push_back(entry);
}
}  // namespace

SkeletonSocketManager::SkeletonSocketManager(const Skeleton* skeleton) : m_skeleton(skeleton) {}

SkeletonSocketManager::~SkeletonSocketManager() {
    for (const Entry& entry : m_sockets) {
        if (entry.owned && entry.socket)
            delete entry.socket;
    }
}

unsigned int SkeletonSocketManager::GetSocketNum() const {
    return static_cast<unsigned int>(m_sockets.size());
}

const SkeletonSocket* SkeletonSocketManager::GetSocket(unsigned int index) const {
    const size_t count = m_sockets.size();
    const size_t slot = index;
    return slot < count ? m_sockets[slot].socket : nullptr;
}

int SkeletonSocketManager::AddSocket(SkeletonSocket* socket, int owned) {
    if (!socket || socket->m_index >= 0)
        return -1;

    const SkeletonCore* core = m_skeleton->m_core;
    socket->m_node_index = core ? core->FindNodeIndex(socket->m_node_name) : -1;
    int index = static_cast<int>(m_sockets.size());
    socket->m_index = index;
    const Entry entry{socket, owned};
    AppendSocketEntry(m_sockets, entry);
    return index;
}

int SkeletonSocketManager::RemoveSocket(unsigned int index) {
    if (index >= m_sockets.size())
        return 0;

    Entry& entry = m_sockets[index];
    if (entry.owned) {
        if (entry.socket)
            delete entry.socket;
    } else {
        entry.socket->m_node_index = -1;
        entry.socket->m_index = -1;
    }

    auto remaining = m_sockets.erase(m_sockets.begin() + index);
    for (auto end = m_sockets.end(); remaining != end; ++remaining)
        remaining->socket->m_index = index++;
    return 1;
}

int SkeletonSocketManager::FindSocketIndex(const char* name) const {
    const size_t count = m_sockets.size();
    for (size_t i = 0; i < count; ++i) {
        const char* socket_name = m_sockets[i].socket->m_name;
        if (_stricmp(name, socket_name) == 0)
            return static_cast<int>(i);
    }
    return -1;
}

void SkeletonSocketManager::ResetSocketLocalTransforms() {
    for (const Entry& entry : m_sockets) {
        SkeletonSocket* socket = entry.socket;
        const Transform bind = socket->m_bind;
        socket->m_local = bind;
    }
}

void SkeletonSocketManager::CalcSocketGlobalTransforms() {
    if (!m_skeleton)
        return;

    const Transform* transforms = m_skeleton->m_global_transforms;
    for (const Entry& entry : m_sockets) {
        SkeletonSocket* socket = entry.socket;
        Transform parent = transforms[socket->m_node_index];
        socket->m_global = *ComposeTransform(&parent, &socket->m_local);
    }
}

void SkeletonSocketManager::CalcSocketGlobalMatrices() {
    for (const Entry& entry : m_sockets) {
        SkeletonSocket* socket = entry.socket;
        const Transform& global = socket->m_global;
        EmMatrix& matrix = socket->m_global_matrix;
        QuatToMatrix(&matrix, reinterpret_cast<const EmQuat*>(&global.rotate));
        matrix.r[0] = _mm_mul_ps(_mm_set1_ps(global.scale.x), matrix.r[0]);
        matrix.r[1] = _mm_mul_ps(_mm_set1_ps(global.scale.y), matrix.r[1]);
        matrix.r[2] = _mm_mul_ps(_mm_set1_ps(global.scale.z), matrix.r[2]);
        matrix.r[3] = global.translate.v;
    }
}

}  // namespace Eva
}  // namespace XG
