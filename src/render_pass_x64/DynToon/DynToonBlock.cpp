// XG::DynToon::DynToonBlock: four toon lines laid out as triangle strips,
// joined by degenerate vertices.
#include "DynToon/DynToonCluster.h"

namespace XG {
namespace DynToon {

DynToonBlock::DynToonBlock(const DynToonBlock& other) {
    for (int i = 0; i < NUM_OF_TOON_LINES; ++i) m_lines[i] = other.m_lines[i];
}

DynToonBlock& DynToonBlock::operator=(const DynToonBlock& other) {
    if (this != &other) {
        for (int i = 0; i < NUM_OF_TOON_LINES; ++i) m_lines[i] = other.m_lines[i];
    }
    return *this;
}

void DynToonBlock::CreateVertexData(Eva::EmDUtilVertexPCU0* dst, unsigned int /*size*/, unsigned int x,
                                    unsigned int width, unsigned int height, float u_scale, float v_scale,
                                    unsigned int line_mask, Eva::EmColor32 color) const {
    unsigned int line_width = width / NUM_OF_TOON_LINES;
    unsigned char* cursor = (unsigned char*)dst;
    for (int i = 0; i < NUM_OF_TOON_LINES; ++i) {
        const DynToonLine& line = GetLine((ToonLineIdx)i);
        unsigned int line_size;
        line.EstimateVertexDataSize(&line_size, nullptr, nullptr);
        int degenerate = 0;
        if (i > 0 && line_size) degenerate = 1;
        unsigned int degenerate_size = 0;
        if (degenerate) GetDegeneratedVertexDataSize(&degenerate_size, nullptr);
        Eva::EmDUtilVertexPCU0* joint = (Eva::EmDUtilVertexPCU0*)cursor;
        cursor += degenerate_size;
        line.CreateVertexData((Eva::EmDUtilVertexPCU0*)cursor, line_size, x, line_width, height, u_scale, v_scale,
                              line_mask & (1 << i), color);
        if (degenerate) {
            joint[0] = joint[-1];
            if (line_size > 0) {
                joint[1] = *(Eva::EmDUtilVertexPCU0*)cursor;
            } else {
                joint[1] = joint[0];
            }
        }
        cursor += line_size;
        x += line_width;
    }
}

void DynToonBlock::EstimateBlockSize(unsigned int* width, unsigned int* height, unsigned int line_width,
                                     unsigned int line_height) {
    if (width) *width = line_width * NUM_OF_TOON_LINES;
    if (height) *height = line_height;
}

inline void addDegeneratedVertexDataSize(unsigned int* size, unsigned int* count) {
    unsigned int degenerate_size = 0;
    unsigned int degenerate_count = 0;
    if (*size) GetDegeneratedVertexDataSize(&degenerate_size, &degenerate_count);
    *size += degenerate_size;
    *count += degenerate_count;
}

void DynToonBlock::EstimateVertexDataSize(unsigned int* size, unsigned int* number,
                                          unsigned int* vertex_size) const {
    unsigned int* count = number;
    unsigned int total_size = 0;
    unsigned int total_count = 0;
    if (size || count) {
        for (int i = 0; i < NUM_OF_TOON_LINES; ++i) {
            unsigned int line_size;
            unsigned int line_count;
            m_lines[i].EstimateVertexDataSize(&line_size, &line_count, nullptr);
            if (i > 0) {
                unsigned int degenerate_size = 0;
                unsigned int degenerate_count = 0;
                if (line_size) GetDegeneratedVertexDataSize(&degenerate_size, &degenerate_count);
                line_size += degenerate_size;
                line_count += degenerate_count;
            }
            total_size += line_size;
            total_count += line_count;
        }
        if (size) *size = total_size;
        if (count) *count = total_count;
    }
    if (vertex_size) *vertex_size = GetVertexSize();
}

int DynToonBlock::Regulate(const DynToonRegulationParam* param) {
    int changed = 0;
    DynToonRegulationParam default_param;
    if (!param) param = &default_param;
    for (int i = 0; i < NUM_OF_TOON_LINES; ++i) {
        if (m_lines[i].Regulate(param)) changed = 1;
    }
    return changed;
}

}  // namespace DynToon
}  // namespace XG
