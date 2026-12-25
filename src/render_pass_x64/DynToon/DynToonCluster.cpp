// XG::DynToon::DynToonCluster: eight toon blocks side by side.
#include "DynToon/DynToonCluster.h"

namespace XG {
namespace DynToon {

void DynToonCluster::ClearAllBlocks() {
    DynToonBlock empty;
    for (unsigned int i = 0; i < NUM_OF_TOON_BLOCKS; ++i) m_blocks[i] = empty;
}

void DynToonCluster::CreateVertexData(Eva::EmDUtilVertexPCU0* dst, unsigned int /*size*/, unsigned int width,
                                      unsigned int height, float u_scale, float v_scale, unsigned int line_mask,
                                      Eva::EmColor32 color) const {
    unsigned int block_width = width / NUM_OF_TOON_BLOCKS;
    unsigned int x = 0;
    unsigned char* cursor = (unsigned char*)dst;
    for (int i = 0; i < NUM_OF_TOON_BLOCKS; ++i) {
        const DynToonBlock& block = GetBlock(i);
        unsigned int block_size;
        block.EstimateVertexDataSize(&block_size, nullptr, nullptr);
        int degenerate = 0;
        if (i > 0 && block_size) degenerate = 1;
        unsigned int degenerate_size = 0;
        if (degenerate) GetDegeneratedVertexDataSize(&degenerate_size, nullptr);
        Eva::EmDUtilVertexPCU0* joint = (Eva::EmDUtilVertexPCU0*)cursor;
        cursor += degenerate_size;
        block.CreateVertexData((Eva::EmDUtilVertexPCU0*)cursor, block_size, x, block_width, height, u_scale,
                               v_scale, line_mask, color);
        if (degenerate) {
            joint[0] = joint[-1];
            if (block_size > 0) {
                joint[1] = *(Eva::EmDUtilVertexPCU0*)cursor;
            } else {
                joint[1] = joint[0];
            }
        }
        cursor += block_size;
        x += block_width;
    }
}

void DynToonCluster::EstimateClusterSize(unsigned int* width, unsigned int* height, unsigned int line_width,
                                         unsigned int line_height) {
    unsigned int block_width;
    unsigned int block_height;
    DynToonBlock::EstimateBlockSize(&block_width, &block_height, line_width, line_height);
    if (width) *width = block_width * NUM_OF_TOON_BLOCKS;
    if (height) *height = block_height;
}

void DynToonCluster::EstimateVertexDataSize(unsigned int* size, unsigned int* number,
                                            unsigned int* vertex_size) const {
    unsigned int* count = number;
    unsigned int total_size = 0;
    unsigned int total_count = 0;
    if (size || count) {
        for (int i = 0; i < NUM_OF_TOON_BLOCKS; ++i) {
            unsigned int block_size;
            unsigned int block_count;
            GetBlock(i).EstimateVertexDataSize(&block_size, &block_count, nullptr);
            if (i > 0) {
                unsigned int degenerate_size = 0;
                unsigned int degenerate_count = 0;
                if (block_size) GetDegeneratedVertexDataSize(&degenerate_size, &degenerate_count);
                block_size += degenerate_size;
                block_count += degenerate_count;
            }
            total_size += block_size;
            total_count += block_count;
        }
        if (size) *size = total_size;
        if (count) *count = total_count;
    }
    if (vertex_size) *vertex_size = GetVertexSize();
}

int DynToonCluster::IsFullyFilled() const {
    for (unsigned int i = 0; i < NUM_OF_TOON_BLOCKS; ++i) {
        for (int j = 0; j < DynToonBlock::NUM_OF_TOON_LINES; ++j) {
            if (GetBlock(i).GetLine((DynToonBlock::ToonLineIdx)j).GetNumberOfTones() <= 0) return 0;
        }
    }
    return 1;
}

int DynToonCluster::Regulate(const DynToonRegulationParam* param) {
    int changed = 0;
    DynToonRegulationParam default_param;
    if (!param) param = &default_param;
    for (unsigned int i = 0; i < NUM_OF_TOON_BLOCKS; ++i) {
        if (m_blocks[i].Regulate(param)) changed = 1;
    }
    return changed;
}

}  // namespace DynToon
}  // namespace XG
