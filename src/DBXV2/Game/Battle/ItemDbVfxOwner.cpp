#include "XG/Heap.h"
#include "Game/Battle/ItemDbVfxOwner.h"
#include "Eva/Skeleton.h"
#include "Eva/EmMatrixMath.h"
#include "Game/Battle/FpfMath.h"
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

namespace {
inline Eva::EmMatrix ComposeNodeMatrix(const Eva::EmMatrix& local, const Eva::EmMatrix& world) {
    Eva::EmMatrix result;
    for (unsigned int i = 0; i != 4; ++i) {
        result.r[i] = Eva::MultiplyMatrixRow(local.m[i], world.r[0], world.r[1], world.r[2], world.r[3]);
    }
    return result;
}
}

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

void ItemDbVfxOwner::vf02(void* out, unsigned int node) {
    if (m_context08 != nullptr) {
        Eva::Skeleton* skeleton = sub_1401f3c80(m_context08);
        if (skeleton != nullptr) {
            Eva::EmMatrix temporary;
            const Eva::EmMatrix* backing;
            if (m_context08 != nullptr) {
                backing = sub_1401f3bb0(m_context08, &temporary);
            } else {
                temporary = Eva::EmMathConst::mIdentity;
                backing = &temporary;
            }
            const Eva::EmMatrix world = *backing;
            const Eva::EmMatrix local = skeleton->GetNodeGlobalMatrix(node);
            temporary = ComposeNodeMatrix(local, world);
            std::memcpy(out, &temporary, sizeof(temporary));
        }
    }
}

void ItemDbVfxOwner::vf03(void* out, unsigned int node) {
    if (m_context08 != nullptr) {
        Eva::Skeleton* skeleton = sub_1401f3c80(m_context08);
        if (skeleton != nullptr) {
            Eva::EmMatrix temporary;
            const Eva::EmMatrix* backing;
            if (m_context08 != nullptr) {
                backing = sub_1401f3bb0(m_context08, &temporary);
            } else {
                temporary = Eva::EmMathConst::mIdentity;
                backing = &temporary;
            }
            const Eva::EmMatrix world = *backing;
            const Eva::EmMatrix local = skeleton->GetNodeGlobalMatrix(node);
            const __m128 x = _mm_mul_ps(_mm_set1_ps(local.m[3][0]), world.r[0]);
            const __m128 y = _mm_mul_ps(_mm_set1_ps(local.m[3][1]), world.r[1]);
            const __m128 z = _mm_mul_ps(_mm_set1_ps(local.m[3][2]), world.r[2]);
            const __m128 position = _mm_add_ps(_mm_add_ps(_mm_add_ps(x, y), z), world.r[3]);
            _mm_storeu_ps(static_cast<float*>(out), position);
        }
    }
}

void ItemDbVfxOwner::vf08(void* out, unsigned int node) {
    if (m_context08 != nullptr) {
        Eva::Skeleton* skeleton = sub_1401f3c80(m_context08);
        if (skeleton != nullptr) {
            Eva::EmMatrix temporary;
            const Eva::EmMatrix* backing;
            if (m_context08 != nullptr) {
                backing = sub_1401f3bb0(m_context08, &temporary);
            } else {
                temporary = Eva::EmMathConst::mIdentity;
                backing = &temporary;
            }
            const Eva::EmMatrix world = *backing;
            const Eva::EmMatrix local = skeleton->GetNodeGlobalMatrix(node);
            temporary = ComposeNodeMatrix(local, world);
            SetRotationFromBasis(static_cast<Eva::EmVector*>(out), &temporary);
        }
    }
}

void ItemDbVfxOwner::vf09(void* out, unsigned int node) {
    if (m_context08 != nullptr) {
        Eva::Skeleton* skeleton = sub_1401f3c80(m_context08);
        if (skeleton != nullptr) {
            Eva::EmMatrix matrix = skeleton->GetNodeGlobalMatrix(node);
            SetRotationFromBasis(static_cast<Eva::EmVector*>(out), &matrix);
        }
    }
}

}}}
