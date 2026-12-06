#include <string.h>
#include "Eva/EmObject.h"
#include "Eva/EmDrawContext.h"

namespace XG {
namespace Eva {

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
    m_compiled_index[0] = -1;
    m_compiled_index[1] = -1;
    m_unk90 = 0;
    m_unke0 = 0;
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

}  // namespace Eva
}  // namespace XG
