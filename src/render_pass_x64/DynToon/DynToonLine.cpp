// XG::DynToon::DynToonLine: a toon line's tones, regulated and laid out as
// a triangle strip (four vertices a tone).
#include "DynToon/DynToonLine.h"

namespace XG {
namespace DynToon {

DynToonLine::DynToonLine(const DynToonLine& other) { m_tones = other.m_tones; }

DynToonLine& DynToonLine::operator=(const DynToonLine& other) {
    if (this != &other) {
        DeleteAllTones(0);
        m_tones = other.m_tones;
    }
    return *this;
}

void DynToonLine::CreateVertexData(Eva::EmDUtilVertexPCU0* dst, unsigned int /*size*/, unsigned int x,
                                   unsigned int width, unsigned int length, float u_scale, float v_scale,
                                   int use_color, Eva::EmColor32 color) const {
    if (m_tones.empty()) return;
    float scale = (float)length;
    float top = (float)(x + width);
    float bottom = (float)x;
    float top_v = top * v_scale;
    float bottom_v = bottom * v_scale;
    for (ToneList::const_iterator it = m_tones.begin(); it != m_tones.end(); ++it) {
        float start = it->start;
        float end = it->end;
        unsigned int c = it->color.value;
        if (use_color) c = color.value;
        dst[0].x = scale * start;
        dst[0].y = top;
        dst[0].z = 0.0f;
        dst[0].color = c;
        dst[0].u = dst[0].x * u_scale;
        dst[0].v = top_v;
        dst[1].x = scale * start;
        dst[1].y = bottom;
        dst[1].z = 0.0f;
        dst[1].color = c;
        dst[1].u = dst[1].x * u_scale;
        dst[1].v = bottom_v;
        dst[2].x = scale * end;
        dst[2].y = top;
        dst[2].z = 0.0f;
        dst[2].color = c;
        dst[2].u = dst[2].x * u_scale;
        dst[2].v = top_v;
        dst[3].x = scale * end;
        dst[3].y = bottom;
        dst[3].z = 0.0f;
        dst[3].color = c;
        dst[3].u = dst[3].x * u_scale;
        dst[3].v = bottom_v;
        dst += 4;
    }
}

void DynToonLine::EstimateVertexDataSize(unsigned int* size, unsigned int* count,
                                         unsigned int* vertex_size) const {
    if (size) *size = GetNumberOfTones() * GetVertexSize() * 4;
    if (count) *count = (std::max)(GetNumberOfTones() * 4 - 2, 0);
    if (vertex_size) *vertex_size = GetVertexSize();
}

int DynToonLine::Regulate(const DynToonRegulationParam* param) {
    int changed = 0;
    DynToonRegulationParam default_param;
    if (!param) param = &default_param;
    if (param->mode) {
        float last_start = 0.0f;
        float last_end = 0.0f;
        for (ToneList::iterator it = m_tones.begin(); it != m_tones.end(); ++it) {
            ToneList::iterator next = it + 1;
            float* start = &last_start;
            float* end = &last_end;
            if (next != m_tones.end()) {
                start = &next->start;
                end = &next->end;
            }
            if (regulateRangeInterference(*start, *end, it->end, it->start, *param)) changed = 1;
        }
    } else {
        float first_start = 1.0f;
        float first_end = 1.0f;
        for (ToneList::reverse_iterator it = ToneListRBegin(); it != ToneListREnd(); ++it) {
            ToneList::reverse_iterator next = it + 1;
            float* start = &first_start;
            float* end = &first_end;
            if (next != ToneListREnd()) {
                start = &next->start;
                end = &next->end;
            }
            if (regulateRangeInterference(*start, *end, it->start, it->end, *param)) changed = 1;
        }
    }
    if (regulateRangeEnds(*param)) changed = 1;
    return changed;
}

}  // namespace DynToon
}  // namespace XG
