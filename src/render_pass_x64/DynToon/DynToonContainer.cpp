// XG::DynToon::DynToonContainer: toon clusters registered under handles.
#include "DynToon/DynToonContainer.h"
#include "XG/Heap.h"

namespace XG {
namespace DynToon {

const unsigned int DynToonContainer::TOON_CLUSTER_HANDLE_INVALID;

DynToonContainer::~DynToonContainer() { ReleaseDynToonClusterAll(); }

DynToonContainer* DynToonContainer::Instantiate(const char* name, int line, const char* file) {
    return new (name, line, file) DynToonContainer;
}

void DynToonContainer::EstimateTextureSize(unsigned int* width, unsigned int* height, unsigned int a,
                                           unsigned int b) {
    DynToonCluster::EstimateClusterSize(height, width, a, b);
}

unsigned int DynToonContainer::CreateAddDynToonCluster(unsigned int handle) {
    if (handle >= kMaxClusterHandle || !allocateClusterHandle(handle)) return TOON_CLUSTER_HANDLE_INVALID;
    DynToonCluster* cluster = XG_NEW DynToonCluster;
    m_clusters.push_back(ClusterEntry(handle, cluster));
    return handle;
}

unsigned int DynToonContainer::CreateAddDynToonCluster() {
    return CreateAddDynToonCluster(findAvailableClusterHandle());
}

unsigned int DynToonContainer::CreateInsertDynToonCluster(ClusterList::iterator position, unsigned int handle) {
    if (handle >= kMaxClusterHandle || !allocateClusterHandle(handle)) return TOON_CLUSTER_HANDLE_INVALID;
    DynToonCluster* cluster = XG_NEW DynToonCluster;
    m_clusters.insert(position, ClusterEntry(handle, cluster));
    return handle;
}

unsigned int DynToonContainer::CreateInsertDynToonCluster(ClusterList::iterator position) {
    return CreateInsertDynToonCluster(position, findAvailableClusterHandle());
}

void DynToonContainer::ReleaseDynToonCluster(unsigned int handle) {
    freeClusterHandle(handle);
    ClusterList::iterator it = std::find_if(m_clusters.begin(), m_clusters.end(),
                                            [handle](const ClusterEntry& entry) { return handle == entry.first; });
    if (it == m_clusters.end()) return;
    if (it->second) {
        delete it->second;
        it->second = nullptr;
    }
    m_clusters.erase(it);
}

void DynToonContainer::ReleaseDynToonClusterAll() {
    for (ClusterList::iterator it = m_clusters.begin(); it != m_clusters.end(); ++it) {
        freeClusterHandle(it->first);
        if (it->second) {
            delete it->second;
            it->second = nullptr;
        }
    }
    m_clusters.clear();
}

int DynToonContainer::GetDynToonClusterNum() const { return (int)std::bitset<32>(m_handles).count(); }

DynToonCluster* DynToonContainer::GetToonCluster(unsigned int handle) {
    ClusterList::iterator it = std::find_if(m_clusters.begin(), m_clusters.end(),
                                            [handle](const ClusterEntry& entry) { return handle == entry.first; });
    if (m_clusters.end() != it) return it->second;
    return nullptr;
}

void DynToonContainer::GetDynToonClusterHandleList(std::vector<unsigned int>& handles) const {
    std::bitset<32> used = m_handles;
    for (ClusterList::const_iterator it = m_clusters.begin(); it != m_clusters.end(); ++it) {
        if (used.test(it->first)) handles.push_back(it->first);
    }
}

DynToonContainer::ClusterList::iterator DynToonContainer::GetClusterRegisteredPositionAtIndex(int index) {
    return m_clusters.begin() + index;
}

unsigned int DynToonContainer::findAvailableClusterHandle() {
    // The lowest clear bit: count the trailing set bits.
    unsigned int used = m_handles;
    return (unsigned int)std::bitset<32>(((used + 1) & ~used) - 1).count();
}

}  // namespace DynToon
}  // namespace XG
