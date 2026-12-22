#pragma once
// XG::DynToon::DynToonCustomColor: per-block replacement colours of a toon
// cluster. DynToonRendererInterface keeps a pool of them; a rendering unit
// with colour customizing borrows one (TRUColorCustomizer).
#include <bitset>
#include "XG/Api.h"
#include "DynToon/DynToonCluster.h"

namespace XG {
namespace DynToon {

class RENDERPASS_API DynToonCustomColor {
public:
    // The colour of a line nobody has customized.
    static const unsigned int TOON_CUSTOM_DEFAULT_COLOR = 0xffffffff;  // GUESS: name

    DynToonCustomColor();
    ~DynToonCustomColor() {}

    int IsValid() const { return m_valid; }
    int GetColor(Eva::EmColor32& color, unsigned int block, DynToonBlock::ToonLineIdx line) const;
    int GetColor(unsigned int* colors, int num, unsigned int block) const;
    int SetColor(unsigned int block, const unsigned int* colors, int num);
    int SetColor(unsigned int block, DynToonBlock::ToonLineIdx line, Eva::EmColor32 color);
    int SetEnable(unsigned int block, int enable);
    int IsEnabled(unsigned int block) const;
    int IsUpToDate() const;
    void MarkUpToDate();
    void Reset();
    const DynToonCluster& GetDynToonCluster() const { return m_cluster; }

private:
    // Not copyable: the DLL exports neither of these two for this class.
    DynToonCustomColor(const DynToonCustomColor&) = delete;
    DynToonCustomColor& operator=(const DynToonCustomColor&) = delete;

    void setup();
    void clear();
    void reset();

    int m_valid;                 // 0x00 set by setup, cleared by clear
    int m_modified;              // 0x04 set by every change, cleared by MarkUpToDate
    std::bitset<8> m_enables;    // 0x08 one bit per block
    DynToonCluster m_cluster;    // 0x10 one tone per line, holding the colour

    friend class DynToonRendererInterface;
    friend class TRUColorCustomizer;
};

}  // namespace DynToon
}  // namespace XG
