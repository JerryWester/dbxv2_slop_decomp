#pragma once
// XG::DynToon::DynToonContainer: the toon clusters of one DynToon texture,
// each registered under a small handle.
#include <algorithm>
#include <bitset>
#include <utility>
#include <vector>
#include "XG/Api.h"
#include "DynToon/DynToonCluster.h"

namespace XG {
namespace DynToon {

class RENDERPASS_API DynToonContainer {
public:
    typedef std::pair<unsigned int, DynToonCluster*> ClusterEntry;
    typedef std::vector<ClusterEntry> ClusterList;

    static const unsigned int TOON_CLUSTER_HANDLE_INVALID = 0xffffffff;
    enum { kMaxClusterHandle = 31 };  // GUESS: name

    DynToonContainer() : m_handles(0) {}
    ~DynToonContainer();

    static DynToonContainer* Instantiate(const char* name, int line, const char* file);
    void Uninstantiate() { delete this; }

    static void EstimateTextureSize(unsigned int* width, unsigned int* height, unsigned int a, unsigned int b);

    unsigned int CreateAddDynToonCluster(unsigned int handle);
    unsigned int CreateAddDynToonCluster();
    unsigned int CreateInsertDynToonCluster(ClusterList::iterator position, unsigned int handle);
    unsigned int CreateInsertDynToonCluster(ClusterList::iterator position);
    void ReleaseDynToonCluster(unsigned int handle);
    void ReleaseDynToonClusterAll();

    DynToonCluster* GetToonCluster(unsigned int handle);
    int GetDynToonClusterNum() const { return (int)std::bitset<32>(m_handles).count(); }
    unsigned int GetFirstDynToonClusterHandle() const {
        return GetDynToonClusterHandleAtIndex(0);
    }
    unsigned int GetDynToonClusterHandleAtIndex(int index) const {
        if (IsDynToonClusterIndexValid(index)) return m_clusters[index].first;
        return TOON_CLUSTER_HANDLE_INVALID;
    }
    void GetDynToonClusterHandleList(std::vector<unsigned int>& handles) const;
    int IsDynToonClusterIndexValid(int index) const {
        return index >= 0 && (unsigned int)index < m_clusters.size();
    }

    int GetClusterRegisteredIndex(unsigned int handle) {
        ClusterList::iterator it = GetClusterRegisteredPosition(handle);
        if (it == m_clusters.end()) return -1;
        return GetClusterRegisteredIndex(it);
    }
    int GetClusterRegisteredIndex(ClusterList::iterator position) { return (int)(position - m_clusters.begin()); }
    ClusterList::iterator GetClusterRegisteredPosition(unsigned int handle) {
        return std::find_if(m_clusters.begin(), m_clusters.end(),
                            [handle](const ClusterEntry& entry) { return handle == entry.first; });
    }
    ClusterList::iterator GetClusterRegisteredPositionAtIndex(int index);

protected:
    unsigned int findAvailableClusterHandle();
    int allocateClusterHandle(unsigned int handle) {
        if (m_handles & (1u << handle)) return 0;
        m_handles |= 1u << handle;
        return 1;
    }
    void freeClusterHandle(unsigned int handle) { m_handles &= ~(1u << handle); }

private:
    ClusterList m_clusters;     // 0x00
    unsigned int m_handles;     // 0x18 one bit per handle in use
};

// GUESS: not a DynToonContainer member (it would be exported). Fills a new
// container from a .dyt image; the shipped body is empty.
void SetupDynToonContainerFromDyt(DynToonContainer* container, const void* dyt, int size);

}  // namespace DynToon
}  // namespace XG
