#include <math.h>
#include <string.h>
#include "Eva/EmObject.h"
#include "Eva/EmObjectManager.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmCamera.h"
#include "Eva/EmMaterial.h"

namespace XG {
namespace Eva {

// LTCG-private math helpers.
EmMatrix* MultiplyMatrix(EmMatrix* dst, const EmMatrix* src);  // sub_18000f8e0, dst = dst * src
void QuatFromEuler(EmQuat* out, float x, float y, float z);   // sub_180038120, radians
EmQuat* QuatMultiply(EmQuat* dst, const EmQuat* src);          // sub_1800115e0
void QuatToMatrix(EmMatrix* out, const EmQuat* q);             // sub_1800117c0
void MatrixToQuat(EmQuat* out, const EmMatrix* m);             // sub_18003bf70
void QuatSlerp(EmQuat* out, const EmQuat* a, const EmQuat* b, float t);  // sub_180037e80
void QuatToEuler(const EmQuat* q, float* x, float* y, float* z);         // sub_180037bf0, radians
void MatrixRotationAxis(EmMatrix* out, const EmVector* axis, float s, float c);  // sub_18003c140

// The bounding volume handed to the culling test. Names are GUESSES.
union EMG_BOUNDING {
    struct {
        int type;       // 0x00
        int unk04;
        int unk08;
        float radius;   // 0x0c
        float min[4];   // 0x10  w: radius squared
        float max[4];   // 0x20  w: diameter
    } box;
};

XGCORE_API int emCalcViewFrustumCulling(EmVector* out, const EmMatrix* world, const EmMatrix* view,
                                        const EmFrustum* frustum, const EMG_BOUNDING* bounding);

namespace {

const float kDegToRad = 0.017453292f;
const float kRadToDeg = 57.295776f;

// m * (v.x, v.y, v.z, 1), the order the compiler kept everywhere.
inline __m128 transformCoord(const EmMatrix& m, float x, float y, float z) {
    __m128 r = _mm_mul_ps(_mm_set1_ps(y), m.r[1]);
    r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(x), m.r[0]));
    r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(z), m.r[2]));
    return _mm_add_ps(r, m.r[3]);
}

inline __m128 transformCoord(const EmMatrix& m, const EmVector& v) { return transformCoord(m, v.x, v.y, v.z); }

inline void scaleRows(EmMatrix& m, const EmVector& s) {
    m.r[0] = _mm_mul_ps(_mm_set1_ps(s.x), m.r[0]);
    m.r[1] = _mm_mul_ps(_mm_set1_ps(s.y), m.r[1]);
    m.r[2] = _mm_mul_ps(_mm_set1_ps(s.z), m.r[2]);
}

inline void quatFromDegrees(EmQuat* out, const EmVector& degrees) {
    __m128 e = _mm_mul_ps(_mm_set1_ps(kDegToRad), degrees.v);
    QuatFromEuler(out, _mm_cvtss_f32(e), _mm_cvtss_f32(_mm_shuffle_ps(e, e, 0x55)),
                  _mm_cvtss_f32(_mm_shuffle_ps(e, e, 0xaa)));
}

inline float length3(const EmVector& v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

inline EmVector normalize3(const EmVector& v) {
    float len = length3(v);
    EmVector r = v;
    if (len != 0.0f) r.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / len));
    return r;
}

// cross(a, b), keeping a.w.
inline EmVector cross3(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

inline EmVector lerp(const EmVector& a, const EmVector& b, float t) {
    EmVector r;
    r.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.v, a.v), _mm_set1_ps(t)), a.v);
    return r;
}

const char kBoundingNodeName[] = "Waist";
const char kSm20Technique[] = "SimpleDif_W";

}  // namespace

EmObject* EmObject::Instantiate(const char* file, int line, const char* name, const EMO_HEADER* header,
                                unsigned int a, unsigned int b) {
    return EmObjectManager::GetInstance()->CreateObject(header, a, b);
}

const EMO_HEADER* EmObject::GetResource() const { return m_shared->header; }
const EMO_NODE_HEAD* EmObject::GetNodeHead() const { return m_shared->node_head; }
const EMO_NODE* EmObject::GetNodeList() const { return m_shared->nodes; }
const EmTRSNode* EmObject::GetTRSNodeList() const { return m_shared->trs_nodes; }
const EmTRS* EmObject::GetTransformList() const { return m_transforms; }
const EmObjectValue* EmObject::GetValueList() const { return m_values; }
int EmObject::GetNodeCount() const { return m_node_count; }
int EmObject::GetMaterialCount() const { return m_material_count; }

int EmObject::SearchNodeIndex(const char* name) const {
    const EMO_NODE_HEAD* head = m_shared->node_head;
    if (head) return EmNodeUtil::SearchByName(head, name);
    return -1;
}

int EmObject::SearchNodeGroupIndex(const char* name) const {
    const EMO_NODE_HEAD* head = m_shared->node_head;
    if (head) return EmNodeGroupUtil::SearchByName(head, name);
    return -1;
}

int EmObject::SearchModelGroupIndex(const char* name) const {
    const EMO_MODEL_GROUP_HEAD* head = m_shared->model_group_head;
    if (!head) return -1;
    const unsigned int* table = head->GetNameTable();
    for (int i = 0; i < head->count; i++) {
        if (_stricmp(head->GetName(i, table), name) == 0) return i;
    }
    return -1;
}

int EmObject::GetModelId(int group) const {
    if (group < 0 || group >= m_model_group_count) return -1;
    return m_model_ids[group];
}

int EmObject::GetModelCount(int group) const {
    if (group < 0 || group >= m_model_group_count) return -1;
    return m_model_groups[group]->m_model_count;
}

void EmObject::AssignMaterial(EmMaterialContainer* container) {
    if (m_material_count < container->m_impl->m_material_count) return;
    for (int i = 0; i < m_model_group_count; i++) m_model_groups[i]->AssignMaterial(container);
}

void EmObject::Calculate() {
    if (m_motion_assigned) solveKinematics();
}

void EmObject::ResetCompiled() {
    m_compiled_index = -1;
    m_prev_compiled_index = -1;
    m_compiled_valid = 0;
    m_compiled = 0;
}

unsigned int EmObject::GetCompiledCount() const { return m_compiled_count; }

void EmObject::DrawCompiled(const EmObjectCompiled* compiled, EmObjectConfig::DrawMode mode) const {
    EmObjectCompiledPair pair;
    pair.first = compiled;
    pair.second = compiled;
    (this->*s_DrawMethodTable[mode])(&pair);
}

void EmObject::DrawCompiled(EmDrawContext* context, const EmObjectCompiled* compiled, EmObjectConfig::DrawMode mode) const {
    EmObjectCompiledPair pair;
    pair.first = compiled;
    pair.second = compiled;
    (this->*s_DrawContextMethodTable[mode])(context, &pair);
}

void EmObject::DrawCompiled(const EmObjectCompiledPair* pair, EmObjectConfig::DrawMode mode) const {
    (this->*s_DrawMethodTable[mode])(pair);
}

void EmObject::DrawCompiled(EmDrawContext* context, const EmObjectCompiledPair* pair, EmObjectConfig::DrawMode mode) const {
    (this->*s_DrawContextMethodTable[mode])(context, pair);
}

void EmObject::GetBaseMatrix(EmMatrix& m) const { m = *m_base_matrix; }
void EmObject::GetBasePosition(EmVector& v) const { v = m_base_matrix->Row(3); }

void EmObject::SetBasePosition(const EmVector& v) {
    tryChangeBuffer(0xfffffffd);
    m_base_matrix->Row(3) = v;
    EmMatrixInverse(m_base_inverse_matrix, m_base_matrix);
}

void EmObject::SetBaseNodeIndex(int index) { m_base_node_index = index; }
void EmObject::GetLocalMatrix(EmMatrix& m, int index) const { m = m_local_matrices[index]; }
void EmObject::GetLocalPosition(EmVector& v, int index) const { v = m_local_matrices[index].Row(3); }

int EmObject::GetBoundingNodeIndex() const { return m_bounding_node_index; }
float EmObject::GetBoundingRadius() const { return m_bounding_radius; }
float EmObject::GetBoundingRadius2() const { return m_bounding_radius2; }

void EmObject::SetBoundingRadius(float radius) {
    m_bounding_radius = radius;
    m_bounding_radius2 = radius * radius;
}

void EmObject::GetBoundingLocalPosition(EmVector& v) const {
    if (m_bounding_node_index >= 0) {
        v = m_local_matrices[m_bounding_node_index].Row(3);
        return;
    }
    v = m_bounding_local_position;
}

void EmObject::SetBoundingLocalPosition(const EmVector& v) { m_bounding_local_position = v; }

void EmObject::CalcBoundingBoxInfo(EmVector& min, EmVector& max) const { getBoundingBoxInfo(min, max); }

int EmObject::CheckAssignMotion(int index) const {
    if (m_motion_assigned && m_values) return m_values[index].assigned;
    return 0;
}

void EmObject::calcLocalMatrixLinear() {
    const EMO_NODE* nodes = m_shared->nodes;
    for (int i = 0; i < m_node_count; i++) {
        if (!(nodes[i].flags & 0x8004)) clmMain(i);
    }
}

void EmObject::solveKinematics() {
    const EMO_NODE_HEAD* head = m_shared->node_head;
    if (head->solver_count <= 0) return;
    const EMO_SOLVER_HEAD* solver = reinterpret_cast<const EMO_SOLVER_HEAD*>(reinterpret_cast<const char*>(head) + head->solver_offset);
    for (int i = 0; i < head->solver_count; i++) {
        switch (solver->type) {
        case 0:
            skIK(solver);
            break;
        case 1:
            skMerge(solver);
            break;
        }
        solver = reinterpret_cast<const EMO_SOLVER_HEAD*>(reinterpret_cast<const char*>(solver) + solver->size);
    }
}

void EmObject::skIK(const EMO_SOLVER_HEAD* head) {
    const EMO_SOLVER_IK* ik = &head->ik;
    m_values[ik->node_index].flags |= 0x10000000;
    switch (ik->kind) {
    case 0:
        skik1Bone(ik);
        break;
    case 1:
        skik2Bone(ik);
        break;
    case 2:
        skik2BoneUpVector(ik);
        break;
    }
}

void EmObject::skik2Bone(const EMO_SOLVER_IK* ik) {}

void EmObject::resetMotionObject() {
    EmObjectValue* values = m_values;
    for (int i = 0; i < m_node_count; i++) {
        values[i].flags = 0;
        values[i].assigned = 0;
    }
}

void EmObject::assignMotionMaterial(const EmMotion* motion, EmObjectConfig::MotionMode mode) {
    const EmMotionValueContainer<EmMotionValue>* values = motion->m_values;
    int count = values->count;
    const void* data = values->data;
    if (m_material_count < count) count = m_material_count;
    memcpy(m_material_values, data, count * sizeof(EmMaterialValue));
}

void EmObject::resetMotionMaterial() {
    int count = m_material_count;
    EmMaterialValue* value = m_material_values;
    for (int i = 0; i < count; i++, value++) {
        value->flags = 0;
        value->assigned = 0;
    }
}

void EmObject::drawNorm(const EmObjectCompiledPair* pair) const {
    drawContextNorm(EmDraw::GetInstance()->m_contexts[0], pair);
}

void EmObject::drawSm20(const EmObjectCompiledPair* pair) const {
    drawContextSm20(EmDraw::GetInstance()->m_contexts[0], pair);
}

void EmObject::drawPost(EmDrawContext* context) {
    if (s_Renderer) s_Renderer->Render(context, this);
}

EmMatrix* EmObject::getBaseMatrix(int group) const {
    const EmObjectBuffer* buffer = m_buffers[group];
    return reinterpret_cast<EmMatrix*>(reinterpret_cast<char*>(const_cast<EmObjectBuffer*>(buffer)) + buffer->base_matrix);
}

EmMatrix* EmObject::getBaseInverseMatrix(int group) const {
    const EmObjectBuffer* buffer = m_buffers[group];
    return reinterpret_cast<EmMatrix*>(reinterpret_cast<char*>(const_cast<EmObjectBuffer*>(buffer)) + buffer->base_inverse_matrix);
}

EmMatrix* EmObject::getLocalMatrixList(int group) const {
    return getList<EmMatrix>(group, m_buffers[group]->local_matrices);
}

EmMatrix* EmObject::getPaletteMatrixList(int group) const {
    if (m_shared->palette) {
        const EmObjectBuffer* buffer = m_buffers[group];
        if (buffer->palette_matrices)
            return reinterpret_cast<EmMatrix*>(reinterpret_cast<char*>(const_cast<EmObjectBuffer*>(buffer)) + buffer->palette_matrices);
    }
    return 0;
}

int* EmObject::getModelIndexList(int group) const {
    return getList<int>(group, m_buffers[group]->model_indices);
}

EmMaterialValue* EmObject::getMaterialValueList(int group) const {
    return getList<EmMaterialValue>(group, m_buffers[group]->material_values);
}


// ---------------------------------------------------------------------------
// Construction

static inline char* alignHeap(char* p) {
    return reinterpret_cast<char*>((reinterpret_cast<unsigned long long>(p) + 0xf) & ~0xfull);
}

static inline unsigned long long alignSize(unsigned long long size) { return (size + 0xf) & ~0xfull; }

unsigned long long EmObject::CalcHeapSize(const EmObjectShared* shared, unsigned int buffer_count) {
    unsigned int count = buffer_count + 3;
    unsigned long long size = alignSize(sizeof(EmObject) + count * sizeof(EmObjectCompiled*));
    size = alignSize(size + count * alignSize(EmObjectCompiled::CalcHeapSize(shared->node_count, shared->model_group_count,
                                                                             shared->material_count)));
    size = alignSize(size + shared->model_group_count * sizeof(EmModelGroup*));
    size = alignSize(size + (shared->node_count + 1) * sizeof(EmTRS));
    size = alignSize(size + (shared->node_count + 1) * sizeof(EmObjectValue));
    size = alignSize(size + EmNodeMapManager::CalcHeapSize(shared->node_head));
    for (int i = 0; i < shared->model_group_count; i++)
        size = alignSize(size + EmModelGroup::CalcHeapSize(shared->model_groups[i]));
    return size;
}

// The instance and everything it owns live in one block, laid out as CalcHeapSize counts it.
EmObject::EmObject(const EmObjectShared* shared, unsigned int buffer_count) {
    m_shared = shared;
    m_base_node_index = shared->node_head->base_node_index;
    m_node_count = shared->node_count;
    m_model_group_count = shared->model_group_count;
    m_material_count = shared->material_count;

    char* heap = alignHeap(reinterpret_cast<char*>(this) + sizeof(EmObject));
    m_compiled_count = buffer_count + 3;
    m_buffers = reinterpret_cast<EmObjectCompiled**>(heap);
    heap = alignHeap(heap + m_compiled_count * sizeof(EmObjectCompiled*));
    unsigned long long compiled_size = alignSize(EmObjectCompiled::CalcHeapSize(m_node_count, m_model_group_count,
                                                                                 m_material_count));
    for (unsigned int i = 0; i < m_compiled_count; i++) {
        m_buffers[i] = EmObjectCompiled::Instantiate(0, -1, 0, m_node_count, m_model_group_count, m_material_count, heap);
        heap += compiled_size;
    }

    m_model_groups = reinterpret_cast<EmModelGroup**>(heap);
    heap = alignHeap(heap + m_model_group_count * sizeof(EmModelGroup*));

    m_transforms = reinterpret_cast<EmTRS*>(heap);
    m_transforms->translate = EmMathConst::vW;
    m_transforms->rotate = EmMathConst::qIdentity;
    m_transforms->scale = EmMathConst::vOne;
    m_transforms++;  // index -1 is the root's parent
    heap = alignHeap(heap + (m_node_count + 1) * sizeof(EmTRS));

    m_values = reinterpret_cast<EmObjectValue*>(heap);
    m_values->flags = 0x80000000;
    m_values->assigned = 0;
    m_values->translate = EmMathConst::vW;
    m_values->rotate = EmMathConst::vZero;
    m_values->scale = EmMathConst::vOne;
    m_values++;
    heap = alignHeap(heap + (m_node_count + 1) * sizeof(EmObjectValue));

    m_node_map_manager = EmNodeMapManager::Instantiate(0, -1, 0, shared->node_head, heap);
    heap = alignHeap(heap + EmNodeMapManager::CalcHeapSize(shared->node_head));

    for (int i = 0; i < m_model_group_count; i++) {
        m_model_groups[i] = new (heap) EmModelGroup(shared->model_groups[i], i);
        heap = alignHeap(heap + EmModelGroup::CalcHeapSize(shared->model_groups[i]));
    }

    m_buffer_index = 0;
    m_compiled_index = -1;
    m_prev_compiled_index = -1;
    m_compiled_valid = 0;
    setupBuffer(0);

    const EmMatrix* rest = m_shared->local_matrices;
    for (int i = 0; i < (int)m_compiled_count; i++) {
        *getBaseMatrix(i) = EmMathConst::mIdentity;
        *getBaseInverseMatrix(i) = EmMathConst::mIdentity;
        memcpy(getLocalMatrixList(i), rest, m_node_count * sizeof(EmMatrix));
        EmMatrix* palette = getPaletteMatrixList(i);
        if (palette) memcpy(palette, rest, m_node_count * sizeof(EmMatrix));
    }

    getBoundingBoxInfo(m_bounding_box_max, m_bounding_box_min);

    int index = -1;
    if (m_shared->node_head) index = EmNodeUtil::SearchByName(m_shared->node_head, kBoundingNodeName);
    m_bounding_node_index = index;
    if (index >= 0) {
        EmMatrix m = m_local_matrices[index];
        const EmMatrix& global = *MultiplyMatrix(&m, m_base_matrix);
        m_bounding_local_position = EmVector(0.0f, 0.0f, 0.0f, 1.0f);
        m_bounding_local_position.v = transformCoord(global, m_bounding_local_position);
    } else {
        m_bounding_local_position.v = _mm_add_ps(
            _mm_mul_ps(_mm_sub_ps(m_bounding_box_min.v, m_bounding_box_max.v), _mm_set1_ps(0.5f)), m_bounding_box_max.v);
    }

    EmVector size = m_bounding_box_max - m_bounding_box_min;
    float radius = sqrtf(size.y * size.y + size.x * size.x + size.z * size.z);
    if (radius > 0.0f) {
        SetBoundingRadius(radius * 0.5f);
    } else {
        m_bounding_radius = 1.5f;
        m_bounding_radius2 = 2.25f;
    }
    m_compiled = 0;
    m_motion_assigned = 0;
}

EmObject::~EmObject() {
    for (int i = 0; i < m_model_group_count; i++) {
        EmModelGroup* group = m_model_groups[i];
        if (!group) continue;
        for (int j = 0; j < group->m_model_count; j++) {
            EmModel* model = group->m_models[j];
            if (model) {
                model->~EmModel();
                group->m_models[j] = 0;
            }
        }
        m_model_groups[i] = 0;
    }
    for (unsigned int i = 0; i < m_compiled_count; i++) {
        EmObjectCompiled* compiled = m_buffers[i];
        if (compiled) {
            compiled->Uninstantiate();
            m_buffers[i] = 0;
        }
    }
}

int EmObject::IsMotionAssigned() const { return m_motion_assigned; }

void EmObject::Uninstantiate() {
    if (EmDraw::GetInstance()->m_flags & 2) {
        EmDraw::GetInstance()->m_contexts[0]->m_ge_device_context.m_res_buffer.m_objects.Push(this);
        return;
    }
    EmObjectManager* manager = EmObjectManager::GetInstance();
    if (this) {
        const EmObjectShared* shared = m_shared;
        delete this;
        manager->releaseShared(const_cast<EmObjectShared*>(shared));
    }
}

int EmObject::GetModelGroupCount() const { return m_model_group_count; }

void EmObject::SetModelId(int group, int id) {
    if (group < 0 || group >= m_model_group_count) return;
    tryChangeBuffer(0x3f);
    if (m_model_ids) m_model_ids[group] = id;
}

// ---------------------------------------------------------------------------
// Motion

void EmObject::AssignMotion(const EmMotion* motion, EmObjectConfig::MotionMode mode) {
    const EmMotionInfo* info = motion->m_info;
    int type = info ? info->kind : -1;  // EmMotion::GetType
    switch (type) {
    case 0:
        tryChangeBuffer(0xfffffff3);
        assignMotionObject(motion, mode);
        break;
    case 3:
        tryChangeBuffer(0xffffffdf);
        assignMotionMaterial(motion, mode);
        break;
    }
}

void EmObject::ResetMotion() {
    resetMotionObject();
    resetMotionMaterial();
    const EMO_NODE* nodes = m_shared->nodes;  // calcLocalMatrixLinear
    for (int i = 0; i < m_node_count; i++) {
        if (!(nodes[i].flags & 0x8004)) clmMain(i);
    }
    m_compiled_valid = 0;
    m_compiled = 0;
    m_compiled_index = -1;
    m_prev_compiled_index = -1;
}

void EmObject::assignMotionObject(const EmMotion* motion, EmObjectConfig::MotionMode mode) {
    if (!m_shared->node_head) return;
    m_motion_assigned = 1;
    const IEmNodeMap* map = m_node_map_manager->GetNodeMap(motion->m_node_head);
    EmObjectValue* values = m_values;
    const EmMotionValue* src = motion->m_values->data;
    if (map->IsThrough()) {
        memcpy(values, src, m_node_count * sizeof(EmObjectValue));
    } else {
        for (int i = 0; i < m_node_count; i++) {
            int index = map->Map(i);
            if (index < 0) {
                if (mode != EmObjectConfig::MOTION_KEEP) {
                    values[i].flags = 0;
                    values[i].assigned = 0;
                }
            } else {
                reinterpret_cast<EmMotionValue&>(values[i]) = src[index];
            }
        }
    }
    const EMO_NODE* nodes = m_shared->nodes;  // calcLocalMatrixLinear
    for (int i = 0; i < m_node_count; i++) {
        if (!(nodes[i].flags & 0x8004)) clmMain(i);
    }
    solveKinematics();
}

// ---------------------------------------------------------------------------
// Compiled buffers

void EmObject::Compile() {
    if (m_compiled) return;
    m_buffers[m_buffer_index]->palette_enable = calcPaletteMatrix();
    m_compiled_valid++;
    unsigned int valid = m_compiled_valid;
    unsigned int count = m_compiled_count;
    m_compiled = 1;
    if (valid < count) count = valid;
    int current = m_compiled_index;
    m_compiled_valid = count;
    if (current < 0) current = m_buffer_index;
    m_prev_compiled_index = current;
    m_compiled_index = m_buffer_index;
}

const EmObjectCompiled* EmObject::GetCompiled(unsigned int index) const {
    unsigned int valid = m_compiled_valid;
    unsigned int offset = index < valid ? index : valid - 1;
    int current = m_compiled_index;
    if (current < 0) current = m_buffer_index;
    if (valid > 1) {
        unsigned int last = valid - 1;
        unsigned int back = offset >= last ? last : offset;
        unsigned int count = m_compiled_count;
        current = (count - back % count + current) % count;
    }
    return m_buffers[(unsigned int)current];
}

// Starts writing a new buffer once the current one was compiled; flags pick what Copy keeps.
void EmObject::tryChangeBuffer(unsigned int flags) {
    if (!m_compiled) return;
    m_prev_compiled_index = m_compiled_index;
    m_compiled_index = m_buffer_index;
    m_buffer_index = (unsigned int)(m_buffer_index + 1) % m_compiled_count;
    setupBuffer(m_buffer_index);
    m_compiled = 0;
    m_buffers[m_buffer_index]->Copy(m_buffers[m_compiled_index], flags & ~8u);
}

__declspec(noinline) int EmObject::calcPaletteMatrix() {
    if (!m_palette_matrices) return 0;
    const EmMatrix* inverse = m_shared->palette;
    if (!inverse) return 0;
    for (int i = 0; i < m_node_count; i++) {
        EmMatrix m = inverse[i];
        const EmMatrix& r = *MultiplyMatrix(&m, &m_local_matrices[i]);
        __m128 r0 = r.r[0], r1 = r.r[1], r2 = r.r[2], r3 = r.r[3];
        _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
        EmMatrix& out = m_palette_matrices[i];
        out.r[0] = r0;
        out.r[2] = r2;
        out.r[1] = r1;
        out.r[3] = r3;
    }
    return 1;
}

void EmObject::Traverse(IEmObjectTraverser* traverser) {
    Compile();
    EmObjectCompiledPair pair;
    pair.first = m_buffers[m_compiled_index];
    pair.second = m_buffers[m_compiled_index];
    traverser->VisitObject(this, &pair);
    for (int i = 0; i < m_model_group_count; i++) m_model_groups[i]->Accept(traverser, &pair);
}

// ---------------------------------------------------------------------------
// Drawing

void EmObject::Draw(EmObjectConfig::DrawMode mode) {
    Compile();
    EmObjectCompiledPair pair;
    pair.first = m_buffers[m_compiled_index];
    pair.second = m_buffers[m_prev_compiled_index];
    (this->*s_DrawMethodTable[mode])(&pair);
    EmDrawContext** contexts = EmDraw::GetInstance()->m_contexts;
    if (s_Renderer) s_Renderer->Render(contexts[0], this);  // drawPost
}

void EmObject::Draw(EmDrawContext* context, EmObjectConfig::DrawMode mode) {
    Compile();
    EmObjectCompiledPair pair;
    pair.first = m_buffers[m_compiled_index];
    pair.second = m_buffers[m_prev_compiled_index];
    (this->*s_DrawContextMethodTable[mode])(context, &pair);
    drawPost(context);
}

void EmObject::drawContextNorm(EmDrawContext* context, const EmObjectCompiledPair* pair) const {
    if (pair->first->palette_enable && (context->m_flags & 8)) {
        EmFrustum frustum = context->m_culling_frustum;
        EmMatrix view = context->m_culling_matrix;

        EMG_BOUNDING bounding;
        bounding.box.type = 0;
        bounding.box.unk04 = 0;
        bounding.box.unk08 = 0;
        EmVector center = (m_bounding_box_min + m_bounding_box_max) / EmVector(2.0f, 2.0f, 2.0f, 2.0f);
        float dx = m_bounding_box_max.x - center.x;
        float dy = m_bounding_box_max.y - center.y;
        float dz = m_bounding_box_max.z - center.z;
        float radius2 = dx * dx + dy * dy + dz * dz;
        float radius = sqrtf(radius2);
        memcpy(bounding.box.min, &m_bounding_box_min, sizeof(bounding.box.min));
        memcpy(bounding.box.max, &m_bounding_box_max, sizeof(bounding.box.max));
        bounding.box.radius = radius;
        bounding.box.min[3] = radius2;
        bounding.box.max[3] = radius * 2.0f;

        EmMatrix world;
        if (m_bounding_node_index >= 0) {
            EmMatrix m = m_local_matrices[m_bounding_node_index];
            world = *MultiplyMatrix(&m, m_base_matrix);
        } else {
            world = *m_base_matrix;
            world.r[3] = transformCoord(*m_base_matrix, m_bounding_local_position);
        }
        EmVector out;
        if (!emCalcViewFrustumCulling(&out, &world, &view, &frustum, &bounding)) return;
    }
    for (int i = 0; i < m_model_group_count; i++) m_model_groups[i]->Draw(context, pair);
}

void EmObject::drawContextSm20(EmDrawContext* context, const EmObjectCompiledPair* pair) const {
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->m_techniques[techniques->GetIndex(kSm20Technique)]->ApplyTechnique(context);
    unsigned int flags = context->m_flags;
    int blend = (flags >> 1) & 1;
    if (blend) context->m_flags = flags & ~2u;
    drawContextNorm(EmDraw::GetInstance()->m_contexts[0], pair);
    if (blend) context->m_flags |= 2;
}

// ---------------------------------------------------------------------------
// Matrices

void EmObject::SetBaseMatrix(const EmMatrix& m) {
    tryChangeBuffer(0xfffffffc);
    *m_base_matrix = m;
    EmMatrixInverse(m_base_inverse_matrix, m_base_matrix);
}

void EmObject::SetLocalMatrix(const EmMatrix& m, int index) {
    tryChangeBuffer(0x3f);
    m_local_matrices[index] = m;
}

void EmObject::GetGlobalMatrix(EmMatrix& m, int index) const {
    EmMatrix local = m_local_matrices[index];
    m = *MultiplyMatrix(&local, m_base_matrix);
}

void EmObject::SetGlobalMatrix(const EmMatrix& m, int index) {
    tryChangeBuffer(0x3f);
    EmMatrix global = m;
    m_local_matrices[index] = *MultiplyMatrix(&global, m_base_inverse_matrix);
}

void EmObject::GetGlobalPosition(EmVector& v, int index) const {
    const EmMatrix& base = *m_base_matrix;
    v.v = transformCoord(base, m_local_matrices[index].Row(3));
}

void EmObject::GetBoundingGlobalPosition(EmVector& v) const {
    if (m_bounding_node_index >= 0) {
        GetGlobalPosition(v, m_bounding_node_index);
        return;
    }
    v.v = transformCoord(*m_base_matrix, m_bounding_local_position);
}

void EmObject::SetBoundingGlobalPosition(const EmVector& v) {
    m_bounding_local_position = v;
    m_bounding_local_position.v = transformCoord(*m_base_inverse_matrix, m_bounding_local_position);
}

// The node matrix read is the one of the previous bounding node.
void EmObject::SetBoundingNodeIndex(int index) {
    if (index >= 0) {
        EmMatrix m = m_local_matrices[m_bounding_node_index];
        const EmMatrix& global = *MultiplyMatrix(&m, m_base_matrix);
        m_bounding_local_position = EmVector(0.0f, 0.0f, 0.0f, 1.0f);
        m_bounding_local_position.v = transformCoord(global, m_bounding_local_position);
    } else {
        EmVector max, min;
        getBoundingBoxInfo(max, min);
        m_bounding_local_position.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(min.v, max.v), _mm_set1_ps(0.5f)), max.v);
    }
    m_bounding_node_index = index;
}

// Starts from FLT_MIN rather than -FLT_MAX, as the original does.
__declspec(noinline) void EmObject::getBoundingBoxInfo(EmVector& max, EmVector& min) const {
    max = EmVector(1.17549435e-38f, 1.17549435e-38f, 1.17549435e-38f, 1.0f);
    min = EmVector(3.402823466e+38f, 3.402823466e+38f, 3.402823466e+38f, 1.0f);
    for (long long g = 0; g < m_model_group_count; g++) {
        const EmModelGroup* group = m_model_groups[g];
        for (long long i = 0; i < group->m_model_count; i++) {
            const EmModel* model = group->m_models[i];
            if (!model) continue;
            const EmMatrix& m = m_local_matrices[model->m_shared->m_header->node_index];
            for (long long k = 0; k < model->m_mesh_group_count; k++) {
                const EMO_MESH_GROUP_INFO* info = model->m_mesh_groups[k]->m_shared->info;
                EmVector a(info->min_x, info->min_y, info->min_z, 1.0f);
                EmVector b(info->max_x, info->max_y, info->max_z, 1.0f);
                EmVector p1, p0;
                p1.v = transformCoord(m, b);
                p0.v = transformCoord(m, a);
                if (p1.x > max.x) max.x = p1.x;
                if (p1.y > max.y) max.y = p1.y;
                if (p1.z > max.z) max.z = p1.z;
                if (p0.x > max.x) max.x = p0.x;
                if (p0.y > max.y) max.y = p0.y;
                if (p0.z > max.z) max.z = p0.z;
                if (p1.x < min.x) min.x = p1.x;
                if (p1.y < min.y) min.y = p1.y;
                if (p1.z < min.z) min.z = p1.z;
                if (p0.x < min.x) min.x = p0.x;
                if (p0.y < min.y) min.y = p0.y;
                if (p0.z < min.z) min.z = p0.z;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Local matrices

__declspec(noinline) void EmObject::calcLocalMatrixRecursive(int index) {
    if (clmMain(index)) return;
    calcLocalMatrixRecursive(m_shared->nodes[index].parent);
    clmMain(index);
}

// Returns 0 when the parent is not calculated yet.
__declspec(noinline) int EmObject::clmMain(int index) {
    EmObjectValue& value = m_values[index];
    if ((int)value.flags < 0) return 1;
    const EmTRSNode& node = m_shared->trs_nodes[index];
    int parent = node.parent;
    if ((int)m_values[parent].flags >= 0) return 0;

    EmTRS& trs = m_transforms[index];
    trs.translate = (value.flags & 0x10001) ? value.translate : node.translate;
    if (value.flags & 0x20002)
        quatFromDegrees(&trs.rotate, value.rotate);
    else
        trs.rotate.v = node.rotate.v;
    trs.scale = (value.flags & 0x40004) ? value.scale : EmMathConst::vOne;

    if (!(value.flags & 0x10000)) trs.translate.v = transformCoord(m_local_matrices[parent], trs.translate);
    const EmTRS& up = m_transforms[parent];
    if (!(value.flags & 0x20000)) {
        EmQuat q = up.rotate;
        trs.rotate = *QuatMultiply(&q, &trs.rotate);
    }
    if (!(value.flags & 0x40000)) trs.scale.v = _mm_mul_ps(up.scale.v, trs.scale.v);

    EmMatrix& m = m_local_matrices[index];
    QuatToMatrix(&m, &trs.rotate);
    scaleRows(m, trs.scale);
    m.Row(3) = trs.translate;
    value.flags |= 0x80000000;
    return 1;
}

__declspec(noinline) void EmObject::recalcChildNode(int index) {
    if (index < 0) return;
    const EMO_NODE* nodes = m_shared->nodes;
    do {
        if (recalcChildNodeMain(index)) {
            int child = nodes[index].child;
            if (child >= 0) recalcChildNode(child);
        }
        index = nodes[index].sibling;
    } while (index >= 0);
}

// Recalculates a node below one the solvers moved; nodes the solvers own are skipped.
__declspec(noinline) int EmObject::recalcChildNodeMain(int index) {
    EmObjectValue& value = m_values[index];
    if (value.flags & 0x70000000) return 0;
    EmTRS& trs = m_transforms[index];
    const EmTRSNode& node = m_shared->trs_nodes[index];
    int parent = node.parent;

    if (value.flags & 0x10000) {
        trs.translate = value.translate;
    } else {
        const EmMatrix& pm = m_local_matrices[parent];
        if (value.flags & 1)
            trs.translate.v = transformCoord(pm, value.translate);
        else
            trs.translate.v = transformCoord(pm, node.translate);
    }

    if (value.flags & 0x20000) {
        quatFromDegrees(&trs.rotate, value.rotate);
    } else if (value.flags & 2) {
        quatFromDegrees(&trs.rotate, value.rotate);
        EmQuat q = m_transforms[parent].rotate;
        trs.rotate = *QuatMultiply(&q, &trs.rotate);
    } else {
        EmQuat q = m_transforms[parent].rotate;
        trs.rotate = *QuatMultiply(&q, reinterpret_cast<const EmQuat*>(&node.rotate));
    }

    if (value.flags & 0x40000)
        trs.scale = value.scale;
    else if (value.flags & 4)
        trs.scale.v = _mm_mul_ps(value.scale.v, m_transforms[parent].scale.v);
    else
        trs.scale = m_transforms[parent].scale;

    EmMatrix& m = m_local_matrices[index];
    QuatToMatrix(&m, &trs.rotate);
    scaleRows(m, trs.scale);
    m.Row(3) = trs.translate;
    value.flags |= 0x80000000;
    return 1;
}

// ---------------------------------------------------------------------------
// Solvers

// Points the bone's x axis at the target, keeping its y axis as close to the root's as it can.
void EmObject::skik1Bone(const EMO_SOLVER_IK* ik) {
    int bone = ik->bone[0];
    if (!clmMain(bone)) {
        calcLocalMatrixRecursive(m_shared->nodes[bone].parent);
        clmMain(bone);
    }
    EmMatrix* local = m_local_matrices;
    const EMO_NODE* nodes = m_shared->nodes;
    const EmMatrix& root = local[ik->root];
    EmVector origin = root.Row(3);
    EmVector dir = local[ik->node_index].Row(3) - origin;

    EmVector y(nodes[bone].length * m_transforms[bone].scale.x, 0.0f, 0.0f, 1.0f);
    EmVector up;
    up.v = _mm_sub_ps(transformCoord(root, y), origin.v);
    up = normalize3(up);
    dir = normalize3(dir);

    EmVector d = dir - up;
    if (d.x * d.x + d.y * d.y + d.z * d.z > 1.1920929e-07f) {
        d = normalize3(d);
        EmMatrix& m = local[bone];
        m.Row(0) = dir;
        EmVector z = cross3(dir, d);
        m.Row(1) = cross3(z, dir);
        m.Row(2) = z;
        m.Row(3) = origin;
        m.m[0][3] = 0.0f;
        m.m[1][3] = 0.0f;
        m.m[2][3] = 0.0f;
        m.m[3][3] = 1.0f;
    }
    m_transforms[bone].translate = local[bone].Row(3);
    MatrixToQuat(&m_transforms[bone].rotate, &local[bone]);
    m_values[bone].flags = (m_values[bone].flags & ~3u) | 0xc0030000;
    recalcChildNode(m_shared->nodes[bone].child);
}

// Two-bone IK: places both bones in the plane of the target and the up node by the law of cosines.
void EmObject::skik2BoneUpVector(const EMO_SOLVER_IK* ik) {
    m_values[ik->up].flags |= 0x20000000;
    for (int k = 0; k < 2; k++) {
        int bone = ik->bone[k];
        if (!clmMain(bone)) {
            calcLocalMatrixRecursive(m_shared->nodes[bone].parent);
            clmMain(bone);
        }
    }

    EmMatrix* local = m_local_matrices;
    EmVector origin = local[ik->root].Row(3);
    EmVector target = local[ik->node_index].Row(3) - origin;
    EmVector up = local[ik->up].Row(3) - origin;
    EmVector normal = cross3(up, target);
    EmVector side = cross3(normal, target);
    if (ik->flags & 1) {
        normal.v = _mm_xor_ps(normal.v, _mm_set1_ps(-0.0f));
        side.v = _mm_xor_ps(side.v, _mm_set1_ps(-0.0f));
    }

    const EMO_NODE* nodes = m_shared->nodes;
    float distance = length3(target);
    EmMatrix basis;
    basis.Row(0) = normalize3(target);
    basis.Row(1) = normalize3(side);
    basis.Row(2) = normalize3(normal);
    basis.Row(3) = origin;
    basis.m[0][3] = 0.0f;
    basis.m[1][3] = 0.0f;
    basis.m[2][3] = 0.0f;
    basis.m[3][3] = 1.0f;

    float a = nodes[ik->bone[0]].length * m_transforms[ik->bone[0]].scale.x;
    float b = nodes[ik->bone[1]].length * m_transforms[ik->bone[1]].scale.x;

    // Cosines of the angle at the root and at the middle joint.
    float cos0 = (a * a + distance * distance - b * b) * 0.5f / (a * distance);
    float cos1 = (b * b + a * a - distance * distance) * 0.5f / (b * a);
    if (cos0 < -1.0f) cos0 = -1.0f;
    else if (cos0 > 1.0f) cos0 = 1.0f;
    if (cos1 < -1.0f) cos1 = -1.0f;
    else if (cos1 > 1.0f) cos1 = 1.0f;
    float sin0 = sqrtf(1.0f - cos0 * cos0);
    float sin1 = sqrtf(1.0f - cos1 * cos1);

    EmVector axis(0.0f, 0.0f, -1.0f, 0.0f);
    EmMatrix rot[2];
    MatrixRotationAxis(&rot[0], &axis, sin0, cos0);
    MatrixRotationAxis(&rot[1], &axis, -sin1, -cos1);

    MultiplyMatrix(&rot[0], &basis);
    EmMatrix& m0 = local[ik->bone[0]];
    m0 = rot[0];
    scaleRows(m0, m_transforms[ik->bone[0]].scale);
    basis.Row(0) = rot[0].Row(0);
    basis.Row(1) = rot[0].Row(1);
    basis.Row(2) = rot[0].Row(2);
    basis.r[3] = _mm_add_ps(local[ik->bone[0]].r[3], _mm_mul_ps(_mm_set1_ps(a), rot[0].r[0]));

    MultiplyMatrix(&rot[1], &basis);
    EmMatrix& m1 = local[ik->bone[1]];
    m1 = rot[1];
    scaleRows(m1, m_transforms[ik->bone[1]].scale);

    for (int k = 0; k < 2; k++) {
        int bone = ik->bone[k];
        m_transforms[bone].translate = m_local_matrices[bone].Row(3);
        MatrixToQuat(&m_transforms[bone].rotate, &rot[k]);
        m_values[bone].flags = (m_values[bone].flags & ~3u) | 0xc0030000;
    }

    // The end effector sits at the tip of the second bone.
    const EmMatrix& end = m_local_matrices[ik->bone[1]];
    EmObjectValue& value = m_values[ik->node_index];
    float length = nodes[ik->bone[1]].length;
    value.translate.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(length), end.r[0]), end.r[3]);
    m_transforms[ik->node_index].translate = value.translate;
    m_local_matrices[ik->node_index].Row(3) = value.translate;
    value.flags = (value.flags & ~1u) | 0x10000;

    recalcChildNode(m_shared->nodes[ik->bone[0]].child);
    recalcChildNode(m_shared->nodes[ik->bone[1]].child);
}

// Blends a node between two others.
void EmObject::skMerge(const EMO_SOLVER_HEAD* head) {
    const EMO_SOLVER_MERGE* merge = &head->merge;
    int nodes_to_calc[2] = {merge->a, merge->b};
    for (int k = 0; k < 2; k++) {
        int index = nodes_to_calc[k];
        if (!clmMain(index)) {
            calcLocalMatrixRecursive(m_shared->nodes[index].parent);
            clmMain(index);
        }
    }
    const EMO_NODE* nodes = m_shared->nodes;
    int index = merge->node;
    const EMO_NODE& node = nodes[index];
    int parent = node.parent;
    if (!clmMain(parent)) {
        calcLocalMatrixRecursive(m_shared->nodes[parent].parent);
        clmMain(parent);
    }

    EmTRS* transforms = m_transforms;
    EmTRS& trs = transforms[index];
    if (merge->flags & 1)
        trs.translate = lerp(transforms[merge->a].translate, transforms[merge->b].translate, merge->weight_t);
    else
        trs.translate.v = transformCoord(m_local_matrices[parent], node.matrix.Row(3));

    if (merge->flags & 2) {
        QuatSlerp(&trs.rotate, &transforms[merge->a].rotate, &transforms[merge->b].rotate, merge->weight_r);
    } else {
        EmMatrix m = node.matrix;
        EmMatrix global = *MultiplyMatrix(&m, &m_local_matrices[parent]);
        MatrixToQuat(&trs.rotate, &global);
    }

    if (merge->flags & 4)
        trs.scale = lerp(transforms[merge->a].scale, transforms[merge->b].scale, merge->weight_s);
    else
        trs.scale = transforms[parent].scale;

    EmMatrix& m = m_local_matrices[index];
    QuatToMatrix(&m, &trs.rotate);
    scaleRows(m, trs.scale);
    m_local_matrices[index].Row(3) = trs.translate;

    EmObjectValue& value = m_values[index];
    value.translate = trs.translate;
    QuatToEuler(&trs.rotate, &m_values[index].rotate.x, &m_values[index].rotate.y, &m_values[index].rotate.z);
    m_values[index].rotate.v = _mm_mul_ps(_mm_set1_ps(kRadToDeg), m_values[index].rotate.v);
    m_values[index].scale = trs.scale;
    m_values[index].flags = (m_values[index].flags & ~7u) | 0x80070000;
    recalcChildNode(node.child);
}

}  // namespace Eva
}  // namespace XG
