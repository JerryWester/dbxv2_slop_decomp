#include "Game/Battle/StageVfxOwner.h"
#include "Game/Battle/FpfMath.h"
#include "Eva/Skeleton.h"
#include "XG/Heap.h"
#include <cstddef>

namespace {
// Only observed caller footprints. These are not original provider classes,
// allocation extents, ownership contracts or recovered field semantics.
struct StageContextView {
    unsigned char opaque00[0x20];
    unsigned int word20;
    unsigned char opaque24[0x28];
    short index4c;
    unsigned char opaque4e[2];
    unsigned int word50;
    unsigned char opaque54[0x4c];
    XG::Eva::EmMatrix matrixa0;
};
struct StageSkeletonView { const XG::Eva::Skeleton* value; };
struct StageInstanceView {
    unsigned char opaque00[0x70];
    StageSkeletonView* link70;
};
static_assert(offsetof(StageContextView, word20) == 0x20, "observed DWORD");
static_assert(offsetof(StageContextView, index4c) == 0x4c, "observed signed WORD");
static_assert(offsetof(StageContextView, word50) == 0x50, "observed DWORD/upper WORD view");
static_assert(offsetof(StageContextView, matrixa0) == 0xa0, "observed four matrix rows");
static_assert(offsetof(StageInstanceView, link70) == 0x70, "observed pointer boundary");
}

// Flat external caller-ABI boundaries only; native providers stay unread.
void* sub_140335a60(void* context, int index);
XG::Eva::EmVector* sub_140098350(XG::Eva::EmVector* value,
                                         const XG::Eva::EmVector* other);
int sub_140337480(void* context);

namespace XG { namespace Game { namespace Battle {

StageVfxOwner::~StageVfxOwner() {}

int StageVfxOwner::vf00(void* arg) {
    auto* context = static_cast<StageContextView*>(m_context08);
    if (!context) return -1;
    auto* instance = static_cast<StageInstanceView*>(sub_140335a60(context, context->index4c));
    if (!instance) return -1;
    const Eva::Skeleton* skeleton = instance->link70->value;
    if (!skeleton) return -1;
    return skeleton->FindNodeIndex(static_cast<const char*>(arg));
}

void StageVfxOwner::GetMatrix(Eva::EmMatrix& out) const {
    if (!m_context08) return;
    out = static_cast<StageContextView*>(m_context08)->matrixa0;
    // This reload follows the output stores, as in the owned caller.
    auto* context = static_cast<StageContextView*>(m_context08);
    auto* instance = static_cast<StageInstanceView*>(sub_140335a60(context, context->index4c));
    if (!instance) return;
    const Eva::Skeleton* skeleton = instance->link70->value;
    if (!skeleton) return;
    Eva::EmMatrix nodeMatrix = skeleton->GetNodeGlobalMatrix(skeleton->GetBaseNodeIndex());
    out = *PostMultiplyMatrix(&nodeMatrix, &out);
}

void StageVfxOwner::vf02(void* out, unsigned int node) {
    auto* context = static_cast<StageContextView*>(m_context08);
    if (!context) return;
    auto* instance = static_cast<StageInstanceView*>(sub_140335a60(context, context->index4c));
    if (!instance) return;
    const Eva::Skeleton* skeleton = instance->link70->value;
    if (!skeleton) return;
    auto& matrix = *static_cast<Eva::EmMatrix*>(out);
    GetMatrix(matrix);
    Eva::EmMatrix nodeMatrix = skeleton->GetNodeGlobalMatrix(node);
    matrix = *PostMultiplyMatrix(&nodeMatrix, &matrix);
}

void StageVfxOwner::vf03(void* out, unsigned int node) {
    auto* context = static_cast<StageContextView*>(m_context08);
    if (!context) return;
    auto* instance = static_cast<StageInstanceView*>(sub_140335a60(context, context->index4c));
    if (!instance || !instance->link70->value) return;
    Eva::EmMatrix matrix;
    vf02(&matrix, node);
    *static_cast<Eva::EmVector*>(out) = matrix.Row(3);
}

int StageVfxOwner::vf04() const {
    auto* context = static_cast<StageContextView*>(m_context08);
    if (!context) return 0;
    const unsigned int value = context->word50;
    return (value & 0x10000u) == 0 && (value & 0x20000000u) == 0;
}

void StageVfxOwner::GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) {
    auto* context = static_cast<StageContextView*>(m_context08);
    if (!context) return;
    auto* instance = static_cast<StageInstanceView*>(sub_140335a60(context, context->index4c));
    if (!instance) return;
    const Eva::Skeleton* skeleton = instance->link70->value;
    if (!skeleton) return;
    out = skeleton->GetNodeLocalTransform(node).translate;
}

void StageVfxOwner::vf08(void* out, unsigned int node) {
    auto* context = static_cast<StageContextView*>(m_context08);
    if (!context) return;
    auto* instance = static_cast<StageInstanceView*>(sub_140335a60(context, context->index4c));
    if (!instance) return;
    const Eva::Skeleton* skeleton = instance->link70->value;
    if (!skeleton) return;
    Eva::EmVector basis;
    SetRotationFromBasis(&basis, &static_cast<StageContextView*>(m_context08)->matrixa0);
    const Eva::Transform& transform = skeleton->GetNodeGlobalTransform(node);
    Eva::EmVector value = basis;
    *static_cast<Eva::EmVector*>(out) = *sub_140098350(&value, &transform.rotate);
}

void StageVfxOwner::vf09(void* out, unsigned int node) {
    auto* context = static_cast<StageContextView*>(m_context08);
    if (!context) return;
    auto* instance = static_cast<StageInstanceView*>(sub_140335a60(context, context->index4c));
    if (!instance) return;
    const Eva::Skeleton* skeleton = instance->link70->value;
    if (!skeleton) return;
    *static_cast<Eva::EmVector*>(out) = skeleton->GetNodeLocalTransform(node).rotate;
}

int StageVfxOwner::vf14() {
    auto* context = static_cast<StageContextView*>(m_context08);
    return context ? sub_140337480(context) : -1;
}

int StageVfxOwner::IsVisible() {
    auto* context = static_cast<StageContextView*>(m_context08);
    return context && context->word20 != 0 && (context->word50 & 0x10000u) == 0;
}

}}}
