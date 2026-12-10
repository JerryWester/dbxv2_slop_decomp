#include "Eva/EmMotion.h"
#include <string.h>

namespace XG {
namespace Eva {

int EmMotion::GetIdCount() const {
    if (m_header) return m_header->motion_count;
    return -1;
}

int EmMotion::SearchMotionId(const char* name) const {
    if (!m_header) return -1;
    size_t len = strlen(name);
    for (int i = 0; i < m_header->motion_count; ++i) {
        const EmMotionName* n = GetMotionInfo(i)->GetName();
        if (len == n->length && _strnicmp(name, n->str, n->length) == 0) return i;
    }
    return -1;
}

int EmMotion::SearchNodeIndex(const char* name) const {
    if (m_node_head) return EmNodeUtil::SearchByName(m_node_head, name);
    return -1;
}

int EmMotion::SearchNodeGroupIndex(const char* name) const {
    if (m_node_head) return EmNodeGroupUtil::SearchByName(m_node_head, name);
    return -1;
}

const char* EmMotion::GetName() const {
    if (m_info) return m_info->GetName()->str;
    return nullptr;
}

int EmMotion::GetType() const {
    if (m_info) return m_info->kind;
    return -1;
}

unsigned char EmMotion::GetParam() const {
    if (m_info) return m_info->param;
    return 0;
}

int EmMotion::GetMethod() const { return m_method; }

int EmMotion::SetMethod(int method) {
    m_method = method;
    return 1;
}

int EmMotion::SetBaseNodeIndex(int index) {
    m_base_node_index = index;
    return 1;
}

int EmMotion::IsCalculated() const { return m_calculated; }

const EmMotionValueContainer<EmMotionValue>* EmMotion::GetValueList() const { return m_values; }

unsigned int EmMotion::GetFixFrame() const { return m_fix_frame; }

unsigned int EmMotion::GetFixFrameCount() const {
    if (m_info) return m_info->frame_count << 16;
    return 0;
}

int EmMotion::SetFixFrame(unsigned int frame) {
    if (m_info) {
        unsigned int last = (m_info->frame_count << 16) - 0x10000;
        unsigned int f = frame < last ? frame : last;
        if (m_fix_frame != f) {
            m_fix_frame = f;
            m_calculated = 0;
        }
        return 1;
    }
    return 0;
}

float EmMotion::GetFltFrame() const {
    unsigned int frame = m_fix_frame;
    return (float)(frame & 0xffff) / 65535.0f + (float)(frame >> 16);
}

float EmMotion::GetFltFrameCount() const {
    if (m_info) return (float)m_info->frame_count;
    return 0.0f;
}

int EmMotion::SetFltFrame(float frame) { return SetFixFrame((unsigned int)(frame * 65536.0f)); }

unsigned short EmMotion::GetIntFrame() const { return (unsigned short)(m_fix_frame >> 16); }

unsigned short EmMotion::GetIntFrameCount() const {
    if (m_info) return m_info->frame_count;
    return 0;
}

int EmMotion::SetIntFrame(unsigned short frame) { return SetFixFrame(frame << 16); }

int EmMotion::SetId(int id) {
    if (!m_header) return 0;
    if (id >= 0 && id < m_header->motion_count) {
        m_id = id;
        m_info = GetMotionInfo(id);
    } else {
        m_id = -1;
        m_info = nullptr;
    }
    m_calculated = 0;
    m_method = (m_info && m_info->track_count > 0) ? (m_info->GetTrack(0)->flags & 0xc) : 0;
    SetFixFrame(0);
    return 1;
}

void EmMotion::setResource(const EMA_HEADER* header) {
    m_header = header;
    m_motion_table = reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(header) + header->motion_table_offset);
    m_info = GetMotionInfo(0);
    m_node_head = header->skeleton_offset
        ? reinterpret_cast<const EMO_NODE_HEAD*>(reinterpret_cast<const char*>(header) + header->skeleton_offset) : nullptr;
    if (m_node_head) {
        m_nodes = m_node_head->node_offset ? reinterpret_cast<const char*>(m_node_head) + m_node_head->node_offset : nullptr;
        m_node_names = m_node_head->name_offset ? reinterpret_cast<const char*>(m_node_head) + m_node_head->name_offset : nullptr;
        m_base_node_index = m_node_head->base_node_index;
        m_node_count = m_node_head->node_count;
    } else {
        m_base_node_index = -1;
        m_node_count = 1;
    }
    m_type = GetType();
}

int EmMotion::SetResource(const EMA_HEADER* header) {
    if (!header || header->motion_count <= 0) return 0;
    char signature[4] = {'#', 'E', 'M', 'A'};
    if (*reinterpret_cast<const int*>(header->signature) != *reinterpret_cast<int*>(signature)) return 0;
    const unsigned int* table = reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(header) + header->motion_table_offset);
    const EmMotionInfo* info = reinterpret_cast<const EmMotionInfo*>(reinterpret_cast<const char*>(header) + table[0]);
    if (info->kind != m_type) return 0;
    int result = 0;
    switch (info->kind) {
    case 1:
    case 2:
        result = 1;
        setResource(header);
        SetId(0);
        SetFixFrame(0);
        break;
    }
    return result;
}

int EmMotion::Calculate(EmMotionConfig::CalcFlag flag) {
    if (!m_calculated || (flag & EmMotionConfig::CALC_FORCE)) {
        m_values = m_buffers[m_buffer_index];
        extractFunctionCurve();
        switch (m_type) {
        case 0: workAfterCalcNode(); break;
        case 1: workAfterCalcCamera(); break;
        case 2: workAfterCalcLight(); break;
        }
        m_calculated = 1;
        m_unk84 = 0;
    }
    return 1;
}

void EmMotion::Copy(const EmMotion* src) {
    if (!src) return;
    if (src->m_header != m_header) return;
    for (int i = 0; i < 2; ++i) {
        if (m_buffers[i])
            memcpy(m_buffers[i]->data, src->m_buffers[i]->data, m_buffers[i]->stride * m_buffers[i]->count * 16);
    }
    m_info = src->m_info;
    m_method = src->m_method;
    m_id = src->m_id;
    m_fix_frame = src->m_fix_frame;
    m_buffer_index = src->m_buffer_index;
    m_calculated = src->m_calculated;
    m_unk84 = src->m_unk84;
    m_values = m_buffers[m_buffer_index];
}

void EmMotion::extractFunctionCurve() {
    memset(m_values->data, 0, m_values->stride * m_values->count * 16);
    m_curve_count = -1;
    if (m_info) {
        if (m_info->flags & 1)
            efcSetupBlend();
        else
            efcSetupDirect();
        efcCalcCurve();
    }
}

// LTCG inlined the three evaluators into efcCalcCurve; /Ob2 alone does not,
// so __forceinline stands in for that here.
__forceinline void EmMotion::efcCalcCurveByConstant() {
    EmFunctionCurve* curve = m_curves;
    int n = m_curve_count;
    do {
        efcStore(curve, curve->p0);
        ++curve;
    } while (--n > 0);
}

__forceinline void EmMotion::efcCalcCurveByLinear() {
    EmFunctionCurve* curve = m_curves;
    int n = m_curve_count;
    EmVector t;
    t.x = t.y = t.z = t.w = curve->frame;
    do {
        efcStore(curve, ((curve->p1 - curve->p0) * (t - curve->t0) / (curve->t1 - curve->t0) + curve->p0).v);
        ++curve;
    } while (--n > 0);
}

__forceinline void EmMotion::efcCalcCurveByHermite() {
    EmFunctionCurve* curve = m_curves;
    int n = m_curve_count;
    EmVector t;
    t.x = t.y = t.z = t.w = curve->frame;
    do {
        EmVector* rec = efcValue(curve);
        __m128 dt = _mm_sub_ps(curve->t1.v, curve->t0.v);
        __m128 d = _mm_sub_ps(t.v, curve->t0.v);
        __m128 s = _mm_div_ps(d, dt);
        __m128 dp = _mm_sub_ps(curve->p0.v, curve->p1.v);
        __m128 s1 = _mm_sub_ps(s, EmMathConst::vOne.v);
        __m128 ss = _mm_mul_ps(s, s);
        __m128 sds1 = _mm_mul_ps(_mm_mul_ps(s, d), s1);
        __m128 s1d = _mm_mul_ps(s1, d);
        __m128 coefficient = _mm_sub_ps(_mm_add_ps(s1, s1), EmMathConst::vOne.v);
        __m128 value = _mm_add_ps(curve->p0.v,
                                  _mm_mul_ps(_mm_mul_ps(coefficient, ss), dp));
        value = _mm_add_ps(value, _mm_mul_ps(_mm_sub_ps(sds1, s1d), curve->m0.v));
        rec[curve->component + 1].v = _mm_add_ps(value, _mm_mul_ps(curve->m1.v, sds1));
        efcMark(rec, curve);
        ++curve;
    } while (--n > 0);
}

void EmMotion::efcCalcCurve() {
    if (m_curve_count <= 0) return;
    switch (m_method) {
    case 0: efcCalcCurveByHermite(); break;
    case 4: efcCalcCurveByConstant(); break;
    case 8: efcCalcCurveByLinear(); break;
    }
}

void EmMotion::workAfterCalcLight() {
    EmMotionValue* value = m_values->data;
    if (value->flags & 0x20002) value->v1.v = _mm_sub_ps(value->v1.v, value->v0.v);
}

}  // namespace Eva
}  // namespace XG
