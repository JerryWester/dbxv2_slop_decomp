#pragma once
// XG::DynToon::DynToonCustomColor: per-block replacement colours of a toon
// cluster. Minimal declarations: only what other units call so far.
#include <bitset>
#include "XG/Api.h"
#include "DynToon/DynToonCluster.h"

namespace XG {
namespace DynToon {

// Exported in the DLL; RENDERPASS_API is left off until the class is complete
// (dllexport would emit its implicit copy members here).
class DynToonCustomColor {
public:
    int IsEnabled(unsigned int block) const;
    int GetColor(unsigned int* colors, int num, unsigned int block) const;
    int SetEnable(unsigned int block, int enable);
    int SetColor(unsigned int block, const unsigned int* colors, int num);
    int IsUpToDate() const;
    void MarkUpToDate();

    unsigned char m_unk00[8];
    std::bitset<8> m_enables;   // 0x08 one bit per block
    DynToonCluster m_cluster;   // 0x10 the cluster the custom colours are drawn from
};

}  // namespace DynToon
}  // namespace XG
