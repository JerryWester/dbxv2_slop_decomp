#include "Eva/EmMotion.h"
#include "Eva/EmNodeMapManager.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Eva {

EmMotion::EmMotion(EMA_MOTIONTYPE type) {
    m_header = nullptr;
    m_motion_table = nullptr;
    m_info = nullptr;
    m_node_head = nullptr;
    m_nodes = nullptr;
    m_node_names = nullptr;
    m_buffer = nullptr;
    m_buffers[0] = nullptr;
    m_buffers[1] = nullptr;
    m_curves = nullptr;
    m_node_map = nullptr;
    m_values = nullptr;
    m_method = 0;
    m_id = -1;
    m_fix_frame = 0;
    m_base_node_index = -1;
    m_node_count = 0;
    m_curve_count = -1;
    m_buffer_index = 0;
    m_calculated = 0;
    m_unk84 = 0;
    switch (type) {
    case EMA_MOTIONTYPE_CAMERA:
        createMotionBuffer(3, 1);
        m_type = EMA_MOTIONTYPE_CAMERA;
        break;
    case EMA_MOTIONTYPE_LIGHT:
        createMotionBuffer(4, 1);
        m_type = EMA_MOTIONTYPE_LIGHT;
        break;
    default:
        m_type = -1;
        break;
    }
}

EmMotion::~EmMotion() { Release(); }

EmResult EmMotion::Create(const EMA_HEADER* header) {
    if (m_header != header) {
        Release();
        if (header) {
            char signature[4] = {'#', 'E', 'M', 'A'};
            if (*reinterpret_cast<const int*>(header->signature) != *reinterpret_cast<int*>(signature))
                return static_cast<EmResult>(-4);
            if (0xfffe != header->byte_order) return static_cast<EmResult>(-4);
            setResource(header);
            createMotionBuffer(header->value_count, m_node_count);
        }
    }
    SetId(0);
    SetFixFrame(0);
    return static_cast<EmResult>(0);
}

void EmMotion::Release() {
    releaseMotionBuffer();
    m_header = nullptr;
    m_motion_table = nullptr;
    m_info = nullptr;
    m_node_head = nullptr;
    m_nodes = nullptr;
    m_node_names = nullptr;
}

// Flips a float's sign through its bits rather than with a float negate.
static inline void FlipSign(float& value) {
    float copy = value;
    reinterpret_cast<unsigned int&>(value) = reinterpret_cast<unsigned int&>(copy) ^ 0x80000000u;
}

static inline void MirrorAngle(float& value, unsigned int mode) {
    switch (mode) {
    case 1:
        FlipSign(value);
        break;
    case 2:
        value = 180.0f - value;
        break;
    case 3:
        value = -180.0f - value;
        break;
    }
}

int EmMotion::Mirroring() {
    const EmMirrorEntry* entry = static_cast<const EmMirrorEntry*>(m_node_names);
    if (!entry) return 0;
    if (!m_unk84) {
        EmMotionValueContainer<EmMotionValue>* src = m_buffers[m_buffer_index];
        EmMotionValueContainer<EmMotionValue>* dst = m_buffers[1 - m_buffer_index];
        for (int i = 0; i < m_node_count; ++i, ++entry) {
            EmMotionValue* out =
                reinterpret_cast<EmMotionValue*>(reinterpret_cast<EmVector*>(dst->data) + i * dst->stride);
            int from = entry->mirror >= 0 ? entry->mirror : i;
            memcpy(out, reinterpret_cast<EmVector*>(src->data) + src->stride * from, 0x40);
            if (entry->mirror < 0) continue;
            unsigned int flags = out->flags;
            if (flags & 0x10000) {
                FlipSign(out->v0.x);
            } else if (flags & 1) {
                if (entry->bits & 0x1f0000) FlipSign(out->v0.x);
                if (entry->bits & 0x3e00000) FlipSign(out->v0.y);
                if (entry->bits & 0x7c000000) FlipSign(out->v0.z);
            }
            if (flags & 0x20000) {
                out->v1.y = -out->v1.y;
                out->v1.z = -out->v1.z;
            } else if (flags & 2) {
                MirrorAngle(out->v1.x, entry->bits & 0x1f);
                MirrorAngle(out->v1.y, entry->bits >> 5 & 0x1f);
                MirrorAngle(out->v1.z, entry->bits >> 10 & 0x1f);
            }
        }
        m_buffer_index = 1 - m_buffer_index;
        m_values = m_buffers[m_buffer_index];
        m_unk84 = 1;
    }
    return 1;
}

int EmMotion::Merge(const EmMotion* src, float weight, unsigned int flags) {
    EmMergeDesc desc;
    desc.offset = EmMathConst::vW;
    desc.v10.v = EmMathConst::vW.v;
    desc.groups = nullptr;
    desc.group_count = 0;
    desc.weight = weight;
    desc.flags = flags;
    return Merge(src, &desc);
}

int EmMotion::Merge(const EmMotion* src, const EmMergeDesc* desc) {
    if (!src || !desc) return 0;
    if (GetType() != EMA_MOTIONTYPE_NODE || src->GetType() != EMA_MOTIONTYPE_NODE) return 0;
    float weight = desc->weight < 0.0f ? 0.0f : (desc->weight < 1.0f ? desc->weight : 1.0f);
    float own = 1.0f - weight;
    EmMotionValueContainer<EmMotionValue>* dst = m_values;
    EmMotionValueContainer<EmMotionValue>* src_values = src->m_values;
    EmMergeSetup setup;
    setup.dst = dst;
    setup.src = src_values;
    setup.src_nodes = src->m_nodes;
    setup.node_map = m_node_map->GetNodeMap(src->m_node_head);
    int base = m_base_node_index;
    setup.base_node = base;
    int src_base;
    if (base >= 0) {
        src_base = setup.node_map->Map(base);
        setup.src_base_node = src_base;
    } else {
        src_base = -1;
        setup.src_base_node = src_base;
    }
    if (base >= 0)
        setup.dst_base.v = reinterpret_cast<EmVector*>(dst->data)[(long long)(dst->stride * base) + 1].v;
    else
        setup.dst_base.v = EmMathConst::vW.v;
    if (src_base >= 0)
        setup.src_base = reinterpret_cast<EmVector*>(src_values->data)[(long long)(src_values->stride * src_base) + 1];
    else
        setup.src_base = EmMathConst::vW;
    unsigned int flags = desc->flags;
    setup.base.x = flags & 4 ? setup.dst_base.x : setup.src_base.x + desc->offset.x;
    setup.base.y = flags & 8 ? setup.dst_base.y : setup.src_base.y + desc->offset.y;
    setup.base.z = flags & 0x10 ? setup.dst_base.z : setup.src_base.z + desc->offset.z;
    setup.base.v = _mm_add_ps(setup.base.v, _mm_mul_ps(_mm_sub_ps(setup.dst_base.v, setup.base.v), _mm_set1_ps(own)));
    setup.unk78 = (flags & 0x20) == 0;
    setup.v00 = desc->v10;
    setup.base.w = 1.0f;
    if (flags & 2) {
        const char* groups = reinterpret_cast<const char*>(m_node_head) + m_node_head->node_group_offset;
        for (int i = 0; i < desc->group_count; ++i) {
            const EmMergeGroupWeight& entry = desc->groups[i];
            const EmNodeGroup* group = reinterpret_cast<const EmNodeGroup*>(groups) + entry.group;
            setup.nodes = reinterpret_cast<const short*>(reinterpret_cast<const char*>(group) + group->offset);
            setup.node_count = group->count;
            float group_weight = entry.weight < 0.0f ? 0.0f : (entry.weight < 1.0f ? entry.weight : 1.0f);
            setup.weight = 1.0f - group_weight;
            merge(&setup);
        }
    } else {
        setup.node_count = m_node_count;
        setup.weight = own;
        setup.nodes = nullptr;
        merge(&setup);
    }
    m_calculated = 0;
    m_unk84 = 0;
    return 1;
}

void EmMotion::createMotionBuffer(int value_count, int node_count) {
    int components = value_count > 1 ? value_count : 1;
    int stride = components + 1;
    unsigned long long value_size = (static_cast<long long>(stride) * node_count + 2) * 16;
    unsigned long long curve_size = static_cast<long long>(components) * node_count * sizeof(EmFunctionCurve);
    unsigned long long map_size = m_node_head ? EmNodeMapManager::CalcHeapSize(m_node_head) : 0;
    int buffer_count = (m_node_names != nullptr) + 1;
    unsigned long long size = (buffer_count * value_size + map_size + curve_size + 15) & ~15ULL;
    m_buffer = XG_NEW unsigned char[size];
    if (!m_buffer) return;
    memset(m_buffer, 0, size);
    unsigned char* p = m_buffer;
    for (int i = 0; i < buffer_count; ++i) {
        m_buffers[i] = EmMotionValueContainer<EmMotionValue>::Instantiate(nullptr, -1, nullptr, node_count, stride, p);
        p += value_size;
    }
    m_curves = reinterpret_cast<EmFunctionCurve*>(p);
    p += curve_size;
    if (m_node_head) m_node_map = EmNodeMapManager::Instantiate(nullptr, -1, nullptr, m_node_head, p);
    m_buffer_index = 0;
    m_values = m_buffers[0];
}

void EmMotion::releaseMotionBuffer() {
    m_values = nullptr;
    if (m_buffer) {
        delete[] m_buffer;
        m_buffer = nullptr;
    }
    m_buffers[0] = nullptr;
    m_buffers[1] = nullptr;
    m_curves = nullptr;
    m_node_map = nullptr;
}

EmMotion* EmMotion::Instantiate(const char* name, int line, const char* file, EMA_MOTIONTYPE type) {
    return new (name, line, file) EmMotion(type);
}

EmMotion* EmMotion::Instantiate(const char* name, int line, const char* file, const EmMotion* src) {
    EmMotion* motion = new (name, line, file) EmMotion(static_cast<EMA_MOTIONTYPE>(src->GetType()));
    if (motion) motion->Create(src->m_header);
    return motion;
}

void EmMotion::Uninstantiate() { delete this; }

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
