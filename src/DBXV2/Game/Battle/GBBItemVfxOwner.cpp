#include "Game/Battle/GBBItemVfxOwner.h"
#include "Eva/Skeleton.h"
#include "XG/Heap.h"

// Caller-ABI-only external declarations from the owned call sites. These do
// not recover original provider names/types/constness/ownership or bodies.
const XG::Eva::EmMatrix* sub_14019c170(void* context, XG::Eva::EmMatrix* output);
XG::Eva::Skeleton* sub_14019c1f0(void* context);
int sub_140eb0e80(const char* a, const char* b);
void sub_140032a20(char* output, const char* format, int value);

namespace XG { namespace Game { namespace Battle {

GBBItemVfxOwner::~GBBItemVfxOwner() {}

int GBBItemVfxOwner::vf00(void* arg) {
    const char* name = static_cast<const char*>(arg); // inherited opaque caller view
    Eva::Skeleton* skeleton = nullptr;
    int result = -1;
    if (m_context08 != nullptr) {
        skeleton = sub_14019c1f0(m_context08);
        if (skeleton != nullptr) result = skeleton->FindNodeIndex(name);
    }
    if (sub_140eb0e80(name, "SCENE_ROOT") == 0 && m_context08 != nullptr) {
        // Owned caller reads a signed DWORD at opaque context+0. This is a
        // data-prefix view, not the original context nominal type/ownership.
        const int contextWord = *static_cast<const int*>(m_context08);
        if (contextWord >= 0) {
            char buffer[256];
            sub_140032a20(buffer, "DBL_DBLball%02d", contextWord + 1);
            return skeleton != nullptr ? skeleton->FindNodeIndex(buffer) : -1;
        }
    }
    return result;
}

void GBBItemVfxOwner::GetMatrix(Eva::EmMatrix& out) const {
    if (m_context08 != nullptr) {
        Eva::EmMatrix matrix;
        out = *sub_14019c170(m_context08, &matrix);
    }
}

void GBBItemVfxOwner::GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) {
    if (m_context08 != nullptr) {
        Eva::Skeleton* skeleton = sub_14019c1f0(m_context08);
        if (skeleton != nullptr) {
            Eva::EmMatrix matrix = skeleton->GetNodeGlobalMatrix(node);
            out = matrix.Row(3);
        }
    }
}

}}}
