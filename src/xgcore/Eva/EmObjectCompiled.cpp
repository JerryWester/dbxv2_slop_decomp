#include <string.h>
#include "Eva/EmObject.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

namespace {

template <class T>
inline T minValue(T a, T b) { return a < b ? a : b; }

inline unsigned __int64 align16(unsigned __int64 size) { return (size + 0xf) & ~0xfull; }

}  // namespace

// Header, base and inverse base matrices, then the local matrices (with the
// root at index -1), palette, model indices and material values.
unsigned long long EmObjectCompiled::CalcHeapSize(unsigned int nodes, unsigned int groups, unsigned int materials) {
    unsigned __int64 size = sizeof(EmObjectCompiled) + sizeof(EmMatrix) * 2;
    size += sizeof(EmMatrix) * ((unsigned __int64)(nodes + 1) + nodes);
    size += align16(sizeof(int) * groups);
    size += sizeof(EmMaterialValue) * materials;
    return (size + 0x7f) & ~0x7full;
}

void* EmObjectCompiled::operator new(unsigned __int64, const char* file, int line, const char* name,
                                     unsigned int nodes, unsigned int groups, unsigned int materials) {
    return XG::g_heap.Alloc(CalcHeapSize(nodes, groups, materials), 16, file, line, name);
}

void EmObjectCompiled::operator delete(void* p, const char*, int, const char*, unsigned int, unsigned int,
                                       unsigned int) {
    xgHeapFree(p);
}

void EmObjectCompiled::operator delete(void* p) { xgHeapFree(p); }

EmObjectCompiled::EmObjectCompiled(unsigned int nodes, unsigned int groups, unsigned int materials, int heap) {
    local_matrices = 0;
    palette_matrices = 0;
    model_indices = 0;
    material_values = 0;
    model_group_count = groups;
    palette_enable = 0;
    node_count = nodes;
    material_count = materials;
    use_heap = heap;
    base_matrix = sizeof(EmObjectCompiled);
    base_inverse_matrix = sizeof(EmObjectCompiled) + sizeof(EmMatrix);
    unsigned int offset = sizeof(EmObjectCompiled) + sizeof(EmMatrix) * 2;
    if (nodes) {
        local_matrices = offset;
        *at<EmMatrix>(local_matrices) = EmMathConst::mIdentity;
        local_matrices += sizeof(EmMatrix);
        offset += sizeof(EmMatrix) * (nodes + 1);
        palette_matrices = offset;
        offset += sizeof(EmMatrix) * nodes;
    }
    if (groups) {
        model_indices = offset;
        offset += (sizeof(int) * groups + 0xf) & ~0xf;
    } else {
        model_indices = 0;
    }
    material_values = materials ? offset : 0;
    if (material_values) memset(at<EmMaterialValue>(material_values), 0, sizeof(EmMaterialValue) * materials);
    int* indices = GetModelIndexList();
    if (indices) {
        for (unsigned int i = 0; i < groups; ++i) indices[i] = 0;
    }
    SetPaletteMatrixEnable(0);
}

EmObjectCompiled* EmObjectCompiled::Instantiate(const char* file, int line, const char* name, unsigned int nodes,
                                                unsigned int groups, unsigned int materials, void* heap) {
    if (heap) return new (heap) EmObjectCompiled(nodes, groups, materials, 0);
    return new (file, line, name, nodes, groups, materials) EmObjectCompiled(nodes, groups, materials, 1);
}

void EmObjectCompiled::Uninstantiate() {
    if (use_heap) delete this;
}

void EmObjectCompiled::Copy(const EmObjectCompiled* src, unsigned int flags) {
    if (flags & 1) memcpy(GetBaseMatrix(), src->GetBaseMatrix(), sizeof(EmMatrix));
    if (flags & 2) memcpy(GetBaseInverseMatrix(), src->GetBaseInverseMatrix(), sizeof(EmMatrix));
    if (flags & 0xc) {
        unsigned __int64 size = minValue(sizeof(EmMatrix) * node_count, sizeof(EmMatrix) * src->node_count);
        if (flags & 4) memcpy(GetLocalMatrixList(), src->GetLocalMatrixList(), size);
        if (flags & 8) {
            memcpy(GetPaletteMatrixList(), src->GetPaletteMatrixList(), size);
            SetPaletteMatrixEnable(src->GetPaletteMatrixEnable());
        }
    }
    if (flags & 0x10) {
        unsigned __int64 size =
            minValue(align16(sizeof(int) * model_group_count), align16(sizeof(int) * src->model_group_count));
        const int* from = src->GetModelIndexList();
        int* to = GetModelIndexList();
        if (from && to && size) memcpy(to, from, size);
    }
    if (flags & 0x20) {
        unsigned __int64 size =
            minValue(sizeof(EmMaterialValue) * material_count, sizeof(EmMaterialValue) * src->material_count);
        const EmMaterialValue* from = src->GetMaterialValueList();
        EmMaterialValue* to = GetMaterialValueList();
        if (from && to && size) memcpy(to, from, size);
    }
}

}  // namespace Eva
}  // namespace XG
