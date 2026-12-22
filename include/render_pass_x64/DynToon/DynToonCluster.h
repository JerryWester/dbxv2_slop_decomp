#pragma once
// XG::DynToon::DynToonBlock and DynToonCluster: a toon cluster is eight
// blocks side by side, a block is four toon lines.
#include "XG/Api.h"
#include "DynToon/DynToonLine.h"

namespace XG {
namespace DynToon {

class RENDERPASS_API DynToonBlock {
public:
    enum ToonLineIdx {  // GUESS: enumerator names
        TOON_LINE_0,
        TOON_LINE_1,
        TOON_LINE_2,
        TOON_LINE_3,
        NUM_OF_TOON_LINES
    };

    DynToonBlock() {}
    DynToonBlock(const DynToonBlock& other);
    ~DynToonBlock() {}
    DynToonBlock& operator=(const DynToonBlock& other);

    static void EstimateBlockSize(unsigned int* width, unsigned int* height, unsigned int line_width,
                                  unsigned int line_height);
    void EstimateVertexDataSize(unsigned int* size, unsigned int* count, unsigned int* vertex_size) const;
    void CreateVertexData(Eva::EmDUtilVertexPCU0* dst, unsigned int size, unsigned int x, unsigned int width,
                          unsigned int height, float u_scale, float v_scale, unsigned int line_mask,
                          Eva::EmColor32 color) const;
    int Regulate(const DynToonRegulationParam* param);

    const DynToonLine& GetLine(ToonLineIdx idx) const { return m_lines[idx]; }
    unsigned int GetLineNum() const { return NUM_OF_TOON_LINES; }

private:
    DynToonLine m_lines[NUM_OF_TOON_LINES];  // 0x00

    friend class DynToonCustomColor;
};

class RENDERPASS_API DynToonCluster {
public:
    static const unsigned int NUM_OF_TOON_BLOCKS = 8;

    DynToonCluster() {}
    ~DynToonCluster() {}

    static void EstimateClusterSize(unsigned int* width, unsigned int* height, unsigned int line_width,
                                    unsigned int line_height);
    void EstimateVertexDataSize(unsigned int* size, unsigned int* count, unsigned int* vertex_size) const;
    void CreateVertexData(Eva::EmDUtilVertexPCU0* dst, unsigned int size, unsigned int width, unsigned int height,
                          float u_scale, float v_scale, unsigned int line_mask, Eva::EmColor32 color) const;
    int Regulate(const DynToonRegulationParam* param);
    void ClearAllBlocks();
    int IsFullyFilled() const;

    const DynToonBlock& GetBlock(unsigned int index) const { return m_blocks[index]; }

private:
    // Not copyable: the DLL exports neither of these two for this class.
    DynToonCluster(const DynToonCluster&) = delete;
    DynToonCluster& operator=(const DynToonCluster&) = delete;

    DynToonBlock m_blocks[NUM_OF_TOON_BLOCKS];  // 0x00

    friend class DynToonCustomColor;
};

}  // namespace DynToon
}  // namespace XG
