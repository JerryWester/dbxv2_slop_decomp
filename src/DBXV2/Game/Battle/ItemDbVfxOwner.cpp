#include "XG/Heap.h"
#include "Game/Battle/ItemDbVfxOwner.h"
#include "Eva/Skeleton.h"
#include <cstring>

// Caller-ABI-only external declarations from the owned call sites. These do
// not recover original provider names/types/constness/ownership or bodies.
extern "C" const XG::Eva::EmMatrix* sub_1401f3bb0(void* context, XG::Eva::EmMatrix* output);
extern "C" XG::Eva::Skeleton* sub_1401f3c80(void* context);

// These external helpers retain their existing address identities. Their
// provider implementations and original nominal signatures stay unrecovered.
extern "C" int sub_140eb0e80(const char* a, const char* b);
extern "C" void nt_battle_styles_140032A20(char* output, const char* format, ...);

namespace XG { namespace Game { namespace Battle {

ItemDbVfxOwner::~ItemDbVfxOwner() {}

int ItemDbVfxOwner::vf00(void* arg) {
    const char* name = static_cast<const char*>(arg);
    Eva::Skeleton* skeleton = m_context08 != nullptr ? sub_1401f3c80(m_context08) : nullptr;
    int index = skeleton != nullptr ? skeleton->FindNodeIndex(name) : -1;
    if (sub_140eb0e80(name, "SCENE_ROOT") == 0 && m_context08 != nullptr) {
        int context_index;
        std::memcpy(&context_index, static_cast<const unsigned char*>(m_context08) + 4,
                    sizeof(context_index));
        if (context_index >= 0) {
            char formatted[256];
            nt_battle_styles_140032A20(formatted, "DBL_DBLball%02d", context_index + 1);
            return skeleton != nullptr ? skeleton->FindNodeIndex(formatted) : -1;
        }
    }
    return index;
}

void ItemDbVfxOwner::GetMatrix(Eva::EmMatrix& out) const {
    if (m_context08 != nullptr) {
        Eva::EmMatrix matrix;
        out = *sub_1401f3bb0(m_context08, &matrix);
    }
}

void ItemDbVfxOwner::GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) {
    if (m_context08 != nullptr) {
        Eva::Skeleton* skeleton = sub_1401f3c80(m_context08);
        if (skeleton != nullptr) {
            Eva::EmMatrix matrix = skeleton->GetNodeGlobalMatrix(node);
            out = matrix.Row(3);
        }
    }
}

}}}
