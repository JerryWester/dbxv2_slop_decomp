#include "Eva/Skeleton.h"
#include <string.h>

namespace XG {
namespace Eva {

// SkeletonSocket

const char* SkeletonSocket::GetSocketName() const { return m_name; }
int SkeletonSocket::GetSocketIndex() const { return m_index; }
void SkeletonSocket::SetSocketIndex(int index) { m_index = index; }
const Transform& SkeletonSocket::GetSocketBindTransform() const { return m_bind; }
const Transform& SkeletonSocket::GetSocketLocalTransform() const { return m_local; }
void SkeletonSocket::ResetSocketLocalTransform() { m_local = m_bind; }
const Transform& SkeletonSocket::GetSocketGlobalTransform() const { return m_global; }

// SkeletonCore

const Node& SkeletonCore::GetNode(unsigned int index) const { return m_nodes[index]; }

const char* SkeletonCore::GetNodeName(unsigned int index) const {
    return index < m_node_count ? m_node_names[index] : 0;
}

const Transform& SkeletonCore::GetNodeBindTransform(unsigned int index) const { return m_bind_transforms[index]; }
const EmMatrix& SkeletonCore::GetOffsetMatrix(unsigned int index) const { return m_offset_matrices[index]; }
unsigned int SkeletonCore::GetMirrorNum() const { return m_mirror ? m_node_count : 0; }
unsigned int SkeletonCore::GetCRC32() const { return m_crc32; }
unsigned int SkeletonCore::GetAdler32() const { return m_adler32; }

// Skeleton

namespace {
inline const Transform* getCoreBindTransforms(const SkeletonCore* core) {
    return core ? core->m_bind_transforms : 0;
}
}  // namespace

const Node* Skeleton::GetNodes() const { return m_core ? m_core->m_nodes : 0; }
const Node& Skeleton::GetNode(unsigned int index) const { return GetNodes()[index]; }

const char* Skeleton::GetNodeName(unsigned int index) const {
    return m_core ? m_core->GetNodeName(index) : 0;
}

int Skeleton::FindNodeIndex(const char* name) const {
    return m_core ? m_core->FindNodeIndex(name) : -1;
}

void Skeleton::SetBaseNodeIndex(int index) {
    m_base_node_index = index;
    m_node_map_manager->m_head->SetBaseNodeIndex(index);
}

const Transform& Skeleton::GetNodeLocalTransform(unsigned int index) const { return m_local_transforms[index]; }
const Transform& Skeleton::GetNodeGlobalTransform(unsigned int index) const { return m_global_transforms[index]; }
const EmMatrix& Skeleton::GetNodeGlobalMatrix(unsigned int index) const { return m_global_matrices[index]; }
const EmMatrix& Skeleton::GetNodeSkinMatrix(unsigned int index) const { return m_skin_matrices[index]; }
const NodeMapManager& Skeleton::GetNodeMapManager() const { return *m_node_map_manager; }
const SkeletonSocketManager& Skeleton::GetSocketManager() const { return *m_socket_manager; }
const NodeHead& Skeleton::GetNodeHead() const { return *m_node_map_manager->m_head; }

void Skeleton::ResetNodeBindTransforms() {
    const Transform* bind = getCoreBindTransforms(m_core);
    if (bind) memcpy(m_bind_transforms, bind, m_node_count * sizeof(Transform));
}

void Skeleton::ResetNodeLocalTransforms() {
    memcpy(m_local_transforms, m_bind_transforms, m_node_count * sizeof(Transform));
}

int Skeleton::HasModel(unsigned int slot) const { return m_models.count(slot) != 0; }

const Model* Skeleton::GetModel(unsigned int slot) const {
    std::map<unsigned int, ModelEntry>::const_iterator it = m_models.find(slot);
    return m_models.end() != it ? it->second.model : 0;
}

void Skeleton::SolveMerges() {
    if (!m_core) return;
    const ESK_SOLVER_MERGE* merges = m_core->m_merges;
    if (!merges) return;
    unsigned int count = m_core->m_merge_count;
    for (unsigned int i = 0; i < count; i++) SolveMerge(merges[i]);
}

}  // namespace Eva
}  // namespace XG
