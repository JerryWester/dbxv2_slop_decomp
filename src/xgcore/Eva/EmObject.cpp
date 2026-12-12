#include <algorithm>
#include <math.h>
#include <string.h>
#include "Eva/EmObject.h"
#include "Eva/EmMatrixMath.h"
#include "Eva/EmQuatMath.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmObjectManager.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmCamera.h"
#include "Eva/EmMaterial.h"

namespace XG {
namespace Eva {

// LTCG-private math helpers.
void MatrixRotationAxis(EmMatrix* out, const EmVector* axis, float s, float c);  // sub_18003c140
void QuatSlerp(EmQuat* out, const EmQuat* a, const EmQuat* b, float t);  // sub_180037e80
void QuatToEuler(const EmQuat* q, float* x, float* y, float* z);         // sub_180037bf0, radians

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

inline EmVector& operator*=(EmVector& v, float factor) {
    v.v = _mm_mul_ps(v.v, _mm_set1_ps(factor));
    return v;
}

inline void scaleAxes(EmMatrix& m, float x, float y, float z) {
    m.Row(0) *= x;
    m.Row(1) *= y;
    m.Row(2) *= z;
}

inline void quatFromDegrees(EmQuat* out, const EmVector& degrees) {
    EmVector e;
    e.v = _mm_mul_ps(_mm_set1_ps(kDegToRad), degrees.v);
    QuatFromEuler(out, e.x, e.y, e.z);
}

// The rotation of a rest pose node is a quaternion stored as a vector.
inline const EmQuat& asQuat(const EmVector& v) { return reinterpret_cast<const EmQuat&>(v); }

inline float length3(const EmVector& v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

inline EmVector normalize3(const EmVector& v) {
    float len = length3(v);
    EmVector r = v;
    if (len != 0.0f) r.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / len));
    return r;
}

inline void normalizeInPlace(EmVector& v) {
    const float length = length3(v);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
}

// cross(a, b), keeping a.w.
inline EmVector cross3(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

inline EmVector negate(const EmVector& v) { return EmVector(-v.x, -v.y, -v.z, -v.w); }

inline EmVector transformPosition(const EmMatrix& m, const EmVector& v) {
    EmVector r;
    r.v = transformCoord(m, v);
    return r;
}

// v by the rotation part of m.
inline __m128 rotateTip(const EmMatrix& m, EmVector v) {
    __m128 r = _mm_mul_ps(_mm_set1_ps(v.x), m.r[0]);
    r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(v.y), m.r[1]));
    return _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
}

inline EmVector transformTip(const EmMatrix& m, EmVector v) {
    EmVector r;
    r.v = _mm_add_ps(rotateTip(m, v), m.r[3]);
    return r;
}

inline __m128 lerpValue(const EmVector& a, const EmVector& b, float t) {
    return _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.v, a.v), _mm_set1_ps(t)), a.v);
}

template <class T>
inline T minOf(const T& a, const T& b) { return a < b ? a : b; }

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
    if (m_material_count < (int)container->m_impl->m_materials.m_count) return;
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
    const void* data = values->data;
    memcpy(m_material_values, data, minOf(m_material_count, values->count) * sizeof(EmMaterialValue));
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
        const EmMatrix global = m_local_matrices[index] * *m_base_matrix;
        m_bounding_local_position.Set(0.0f, 0.0f, 0.0f, 1.0f);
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
    const EmObjectValue* src = reinterpret_cast<const EmObjectValue*>(motion->m_values->data);
    if (map->IsThrough()) {
        memcpy(values, src, m_node_count * sizeof(EmObjectValue));
    } else {
        EmObjectValue* value = values;
        for (int i = 0; i < m_node_count; i++, value++) {
            int index = map->Map(i);
            if (index < 0) {
                if (mode != EmObjectConfig::MOTION_KEEP) {
                    value->flags = 0;
                    value->assigned = 0;
                }
            } else {
                memcpy(&values[i], &src[index], sizeof(EmObjectValue));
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
    if (index >= m_compiled_valid) index = m_compiled_valid - 1;
    int current = m_compiled_index;
    if (current < 0) current = m_buffer_index;
    if (m_compiled_valid > 1) {
        if (index >= m_compiled_valid - 1) index = m_compiled_valid - 1;
        current = (m_compiled_count - index % m_compiled_count + current) % m_compiled_count;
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
        Transpose(m_palette_matrices[i], inverse[i] * m_local_matrices[i]);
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
    if (pair->first->palette_enable && (context->m_state.m_flags & 8)) {
        EmFrustum frustum = context->m_state.m_culling_frustum;
        EmMatrix view = context->m_state.m_culling_matrix;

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

// EmTechniqueContainer::GetIndex, which the target inlines here.
inline int findTechnique(const EmTechniqueContainer* techniques, const char* name) {
    for (int i = techniques->m_techniques.m_count - 1; i >= 0; i--) {
        if (_stricmp(techniques->m_techniques[i]->m_name, name) == 0) return i;
    }
    return -1;
}

void EmObject::drawContextSm20(EmDrawContext* context, const EmObjectCompiledPair* pair) const {
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    const int index = findTechnique(techniques, kSm20Technique);
    techniques->m_techniques[index]->ApplyTechnique(context);
    unsigned int flags = context->m_state.m_flags;
    int blend = (flags >> 1) & 1;
    if (blend) context->m_state.m_flags = flags & ~2u;
    drawContextNorm(EmDraw::GetInstance()->m_contexts[0], pair);
    if (blend) context->m_state.m_flags |= 2;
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
    m = m_local_matrices[index] * *m_base_matrix;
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
        const EmMatrix global = m_local_matrices[m_bounding_node_index] * *m_base_matrix;
        m_bounding_local_position.Set(0.0f, 0.0f, 0.0f, 1.0f);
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
    const long long group_count = m_model_group_count;
    for (long long g = 0; g < group_count; g++) {
        const EmModelGroup* group = m_model_groups[g];
        const long long model_count = group->m_model_count;
        for (long long i = 0; i < model_count; i++) {
            const EmModel* model = group->m_models[i];
            if (!model) continue;
            const EmMatrix& m = m_local_matrices[model->m_shared->m_header->node_index];
            const long long mesh_group_count = model->m_mesh_group_count;
            for (long long k = 0; k < mesh_group_count; k++) {
                const EMO_MESH_GROUP_INFO* info = model->m_mesh_groups[k]->m_shared->info;
                EmVector b(info->max_x, info->max_y, info->max_z, 1.0f);
                EmVector a(info->min_x, info->min_y, info->min_z, 1.0f);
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
    EmObjectValue* values = m_values;
    if (m_values[index].flags & 0x80000000) return 1;
    const EmTRSNode* nodes = m_shared->trs_nodes;
    const int parent = nodes[index].parent;
    if (!(values[parent].flags & 0x80000000)) return 0;

    EmTRS* transforms = m_transforms;
    if (values[index].flags & 0x10001)
        transforms[index].translate = values[index].translate;
    else
        transforms[index].translate = nodes[index].translate;
    if (values[index].flags & 0x20002)
        quatFromDegrees(&transforms[index].rotate, values[index].rotate);
    else
        transforms[index].rotate = asQuat(nodes[index].rotate);
    if (values[index].flags & 0x40004)
        transforms[index].scale = values[index].scale;
    else
        transforms[index].scale = EmMathConst::vOne;

    if (!(values[index].flags & 0x10000))
        transforms[index].translate.v = transformCoord(m_local_matrices[parent], transforms[index].translate);
    const EmTRS& up = transforms[parent];
    if (!(values[index].flags & 0x20000)) {
        EmQuat q = up.rotate;
        transforms[index].rotate = *QuatMultiply(&q, &transforms[index].rotate);
    }
    if (!(values[index].flags & 0x40000))
        transforms[index].scale.v = _mm_mul_ps(up.scale.v, transforms[index].scale.v);

    EmMatrix& m = m_local_matrices[index];
    QuatToMatrix(&m, &transforms[index].rotate);
    scaleAxes(m, transforms[index].scale.x, transforms[index].scale.y, transforms[index].scale.z);
    m.Row(3) = transforms[index].translate;
    values[index].flags |= 0x80000000;
    return 1;
}

__declspec(noinline) void EmObject::recalcChildNode(int index) {
    const EMO_NODE* nodes = m_shared->nodes;
    while (index >= 0) {
        if (recalcChildNodeMain(index)) {
            const int child = nodes[index].child;
            if (child >= 0) recalcChildNode(child);
        }
        index = nodes[index].sibling;
    }
}

// Recalculates a node below one the solvers moved; nodes the solvers own are skipped.
__declspec(noinline) int EmObject::recalcChildNodeMain(int index) {
    EmObjectValue* values = m_values;
    if (m_values[index].flags & 0x70000000) return 0;
    const EmTRSNode* nodes = m_shared->trs_nodes;
    EmTRS* transforms = m_transforms;
    const int parent = nodes[index].parent;
    if (values[index].flags & 0x10000) {
        transforms[index].translate = values[index].translate;
    } else {
        const EmMatrix& pm = m_local_matrices[parent];
        if (values[index].flags & 1)
            transforms[index].translate.v = transformCoord(pm, values[index].translate);
        else
            transforms[index].translate.v = transformCoord(pm, nodes[index].translate);
    }
    if (values[index].flags & 0x20000) {
        quatFromDegrees(&transforms[index].rotate, values[index].rotate);
    } else {
        const EmTRS& up = transforms[parent];
        if (values[index].flags & 2) {
            quatFromDegrees(&transforms[index].rotate, values[index].rotate);
            EmQuat q = up.rotate;
            transforms[index].rotate = *QuatMultiply(&q, &transforms[index].rotate);
        } else {
            EmQuat q = up.rotate;
            transforms[index].rotate = *QuatMultiply(&q, &asQuat(nodes[index].rotate));
        }
    }
    if (values[index].flags & 0x40000)
        transforms[index].scale = values[index].scale;
    else if (values[index].flags & 4)
        transforms[index].scale = values[index].scale * transforms[parent].scale;
    else
        transforms[index].scale = transforms[parent].scale;
    EmMatrix& m = m_local_matrices[index];
    QuatToMatrix(&m, &transforms[index].rotate);
    scaleAxes(m, transforms[index].scale.x, transforms[index].scale.y, transforms[index].scale.z);
    m.Row(3) = transforms[index].translate;
    values[index].flags |= 0x80000000;
    return 1;
}

// ---------------------------------------------------------------------------
// Solvers

// Points the bone's x axis at the target, keeping its y axis as close to the root's as it can.
void EmObject::skik1Bone(const EMO_SOLVER_IK* ik) {
    const int bone = ik->bone[0];
    if (!clmMain(bone)) {
        calcLocalMatrixRecursive(m_shared->nodes[bone].parent);
        clmMain(bone);
    }
    const EmVector origin = m_local_matrices[ik->root].Row(3);
    EmVector dir = m_local_matrices[ik->node_index].Row(3) - origin;
    const EMO_NODE* nodes = m_shared->nodes;
    EmVector tip(nodes[ik->bone[0]].length, 0.0f, 0.0f, 1.0f);
    tip.x *= m_transforms[ik->bone[0]].scale.x;
    EmVector up;
    up.v = _mm_sub_ps(transformCoord(m_local_matrices[ik->root], tip), origin.v);
    normalizeInPlace(up);
    normalizeInPlace(dir);
    EmVector diff, d;
    diff = dir - up;
    d = diff;
    if (diff.x * diff.x + diff.y * diff.y + diff.z * diff.z > 1.1920929e-07f) {
        normalizeInPlace(d);
        const EmVector z = cross3(dir, d);
        m_local_matrices[ik->bone[0]].Row(0) = dir;
        m_local_matrices[ik->bone[0]].Row(1) = cross3(z, dir);
        m_local_matrices[ik->bone[0]].Row(2) = z;
        m_local_matrices[ik->bone[0]].Row(3) = origin;
        m_local_matrices[ik->bone[0]].m[0][3] = 0.0f;
        m_local_matrices[ik->bone[0]].m[1][3] = 0.0f;
        m_local_matrices[ik->bone[0]].m[2][3] = 0.0f;
        m_local_matrices[ik->bone[0]].m[3][3] = 1.0f;
    }
    m_transforms[ik->bone[0]].translate = m_local_matrices[ik->bone[0]].Row(3);
    MatrixToQuat(&m_transforms[ik->bone[0]].rotate, &m_local_matrices[ik->bone[0]]);
    m_values[ik->bone[0]].flags = (m_values[ik->bone[0]].flags & ~3u) | 0xc0030000;
    int i = nodes[ik->bone[0]].child;
    const EMO_NODE* list = m_shared->nodes;
    for (; i >= 0; i = list[i].sibling) {
        if (recalcChildNodeMain(i)) {
            const int child = list[i].child;
            if (child >= 0) recalcChildNode(child);
        }
    }
}

// Two-bone IK: places both bones in the plane of the target and the up node by the law of cosines.
void EmObject::skik2BoneUpVector(const EMO_SOLVER_IK* ik) {
    m_values[ik->up].flags |= 0x20000000;
    const int upper = ik->bone[0];
    if (!clmMain(upper)) {
        calcLocalMatrixRecursive(m_shared->nodes[upper].parent);
        clmMain(upper);
    }
    const int lower = ik->bone[1];
    if (!clmMain(lower)) {
        calcLocalMatrixRecursive(m_shared->nodes[lower].parent);
        clmMain(lower);
    }

    const EmVector origin = m_local_matrices[ik->root].Row(3);
    const EmVector target = m_local_matrices[ik->node_index].Row(3) - origin;
    const EmVector up = m_local_matrices[ik->up].Row(3) - origin;
    EmVector normal = cross3(up, target);
    EmVector side = cross3(normal, target);
    if (ik->flags & 1) {
        normal = negate(normal);
        side = negate(side);
    }

    const EMO_NODE* nodes = m_shared->nodes;
    const float distance = length3(target);
    EmMatrix basis;
    basis.Row(0) = target;
    normalizeInPlace(basis.Row(0));
    basis.Row(1) = side;
    normalizeInPlace(basis.Row(1));
    basis.Row(2) = normal;
    normalizeInPlace(basis.Row(2));
    basis.r[3] = origin.v;
    basis.m[0][3] = 0.0f;
    basis.m[1][3] = 0.0f;
    basis.m[2][3] = 0.0f;
    basis.m[3][3] = 1.0f;

    const float length0 = nodes[ik->bone[0]].length * m_transforms[ik->bone[0]].scale.x;
    const float length1 = nodes[ik->bone[1]].length * m_transforms[ik->bone[1]].scale.x;

    // Law of cosines for the angles at the root (x) and at the middle joint (y).
    EmMatrix rot[2];
    {
        const EmVector a(distance, length0, 0.0f, 0.0f);
        const EmVector b(length0, length1, 0.0f, 0.0f);
        const EmVector c(length1, distance, 0.0f, 0.0f);
        EmVector cosine;
        cosine.v = _mm_mul_ps(_mm_sub_ps(_mm_add_ps(_mm_mul_ps(b.v, b.v), _mm_mul_ps(a.v, a.v)), _mm_mul_ps(c.v, c.v)), _mm_set1_ps(0.5f));
        cosine.x /= a.x * b.x;
        cosine.y /= a.y * b.y;
        for (int i = 0; i < 2; i++) {
            float& value = (&cosine.x)[i];
            if (value < -1.0f) value = -1.0f;
            else if (value > 1.0f) value = 1.0f;
        }
        EmVector sine;
        sine.v = _mm_sub_ps(_mm_setr_ps(1.0f, 1.0f, 0.0f, 0.0f), _mm_mul_ps(cosine.v, cosine.v));
        sine.x = sqrtf(sine.x);
        sine.y = sqrtf(sine.y);
        const EmVector axis(0.0f, 0.0f, -1.0f, 0.0f);
        MatrixRotationAxis(&rot[0], &axis, sine.x, cosine.x);
        MatrixRotationAxis(&rot[1], &axis, -sine.y, -cosine.y);
    }

    MultiplyMatrix(&rot[0], &basis);
    const EmMatrix upperMatrix = rot[0];
    m_local_matrices[ik->bone[0]] = upperMatrix;
    const EmVector tip(length0, 0.0f, 0.0f, 1.0f);
    basis.r[0] = upperMatrix.r[0];
    basis.r[1] = upperMatrix.r[1];
    basis.r[2] = upperMatrix.r[2];
    scaleAxes(m_local_matrices[ik->bone[0]], m_transforms[ik->bone[0]].scale.x, m_transforms[ik->bone[0]].scale.y, m_transforms[ik->bone[0]].scale.z);
    basis.r[3] = _mm_add_ps(m_local_matrices[ik->bone[0]].r[3], rotateTip(upperMatrix, tip));

    MultiplyMatrix(&rot[1], &basis);
    m_local_matrices[ik->bone[1]] = rot[1];
    scaleAxes(m_local_matrices[ik->bone[1]], m_transforms[ik->bone[1]].scale.x, m_transforms[ik->bone[1]].scale.y, m_transforms[ik->bone[1]].scale.z);

    for (int k = 0; k < 2; k++) {
        m_transforms[ik->bone[k]].translate = m_local_matrices[ik->bone[k]].Row(3);
        MatrixToQuat(&m_transforms[ik->bone[k]].rotate, &rot[k]);
        m_values[ik->bone[k]].flags = (m_values[ik->bone[k]].flags & ~3u) | 0xc0030000;
    }

    // The end effector sits at the tip of the second bone.
    const EmVector end(nodes[ik->bone[1]].length, 0.0f, 0.0f, 1.0f);
    m_values[ik->node_index].translate = transformTip(m_local_matrices[ik->bone[1]], end);
    m_transforms[ik->node_index].translate = m_values[ik->node_index].translate;
    m_local_matrices[ik->node_index].Row(3) = m_values[ik->node_index].translate;
    m_values[ik->node_index].flags = (m_values[ik->node_index].flags & ~1u) | 0x10000;

    int i = nodes[ik->bone[0]].child;
    const EMO_NODE* list = m_shared->nodes;
    for (; i >= 0; i = list[i].sibling) {
        if (recalcChildNodeMain(i)) {
            const int child = list[i].child;
            if (child >= 0) recalcChildNode(child);
        }
    }
    int j = nodes[ik->bone[1]].child;
    const EMO_NODE* others = m_shared->nodes;
    for (; j >= 0; j = others[j].sibling) {
        if (recalcChildNodeMain(j)) {
            const int child = others[j].child;
            if (child >= 0) recalcChildNode(child);
        }
    }
}

// Blends a node between two others.
void EmObject::skMerge(const EMO_SOLVER_HEAD* head) {
    const EMO_SOLVER_MERGE* merge = &head->merge;
    const int a = merge->a;
    if (!clmMain(a)) {
        calcLocalMatrixRecursive(m_shared->nodes[a].parent);
        clmMain(a);
    }
    const int b = merge->b;
    if (!clmMain(b)) {
        calcLocalMatrixRecursive(m_shared->nodes[b].parent);
        clmMain(b);
    }
    const EMO_NODE* nodes = m_shared->nodes;
    const int index = merge->node;
    const int parent = nodes[index].parent;
    if (!clmMain(parent)) {
        calcLocalMatrixRecursive(m_shared->nodes[parent].parent);
        clmMain(parent);
    }

    EmTRS* transforms = m_transforms;
    if (merge->flags & 1)
        transforms[index].translate.v = lerpValue(transforms[merge->a].translate, transforms[merge->b].translate, merge->weight_t);
    else
        transforms[index].translate = transformPosition(m_local_matrices[parent], nodes[index].matrix.Row(3));

    if (merge->flags & 2) {
        QuatSlerp(&transforms[index].rotate, &transforms[merge->a].rotate, &transforms[merge->b].rotate, merge->weight_r);
    } else {
        const EmMatrix global = nodes[index].matrix * m_local_matrices[parent];
        MatrixToQuat(&transforms[index].rotate, &global);
    }

    if (merge->flags & 4)
        transforms[index].scale.v = lerpValue(transforms[merge->a].scale, transforms[merge->b].scale, merge->weight_s);
    else
        transforms[index].scale = transforms[parent].scale;

    QuatToMatrix(&m_local_matrices[index], &transforms[index].rotate);
    scaleAxes(m_local_matrices[index], transforms[index].scale.x, transforms[index].scale.y, transforms[index].scale.z);
    m_local_matrices[index].Row(3) = transforms[index].translate;

    m_values[(size_t)index].translate = transforms[index].translate;
    EmVector& euler = m_values[(size_t)index].rotate;
    QuatToEuler(&transforms[index].rotate, &euler.x, &euler.y, &euler.z);
    m_values[(size_t)index].rotate.v = _mm_mul_ps(_mm_set1_ps(kRadToDeg), m_values[(size_t)index].rotate.v);
    m_values[(size_t)index].scale = transforms[index].scale;
    m_values[(size_t)index].flags = (m_values[(size_t)index].flags & ~7u) | 0x80070000;
    const EMO_NODE* list = m_shared->nodes;
    for (int i = nodes[index].child; i >= 0; i = list[i].sibling) {
        if (recalcChildNodeMain(i)) {
            const int child = list[i].child;
            if (child >= 0) recalcChildNode(child);
        }
    }
}

}  // namespace Eva
}  // namespace XG
