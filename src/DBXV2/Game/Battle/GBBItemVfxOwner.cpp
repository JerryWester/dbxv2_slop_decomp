#include "Game/Battle/GBBItemVfxOwner.h"
#include "Eva/Skeleton.h"
#include "XG/Heap.h"
#include "Eva/EmMatrixMath.h"
#include "Game/Battle/FpfMath.h"
#include <cstring>

// Caller-ABI-only external declarations from the owned call sites. These do
// not recover original provider names/types/constness/ownership or bodies.
const XG::Eva::EmMatrix* sub_14019c170(void* context, XG::Eva::EmMatrix* output);
XG::Eva::Skeleton* sub_14019c1f0(void* context);
int sub_140eb0e80(const char* a, const char* b);
void sub_140032a20(char* output, const char* format, int value);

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

void GBBItemVfxOwner::vf02(void* out, unsigned int node) {
    if (m_context08 != nullptr) {
        Eva::Skeleton* skeleton = sub_14019c1f0(m_context08);
        if (skeleton != nullptr) {
            Eva::EmMatrix temporary;
            const Eva::EmMatrix* backing;
            if (m_context08 != nullptr) {
                backing = sub_14019c170(m_context08, &temporary);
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

void GBBItemVfxOwner::vf03(void* out, unsigned int node) {
    Eva::Skeleton* skeleton = m_context08 != nullptr ? sub_14019c1f0(m_context08) : nullptr;
    void* context = m_context08;
    if (skeleton != nullptr) {
        Eva::EmMatrix temporary;
        const Eva::EmMatrix* backing;
        if (context != nullptr) {
            backing = sub_14019c170(context, &temporary);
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
    } else {
        // Only this caller's sixteen-byte context footprint is established.
        const void* position = &Eva::EmMathConst::vZero;
        if (context != nullptr) position = static_cast<const unsigned char*>(context) + 0x20;
        std::memcpy(out, position, sizeof(Eva::EmVector));
    }
}

void GBBItemVfxOwner::vf08(void* out, unsigned int node) {
    if (m_context08 != nullptr) {
        Eva::Skeleton* skeleton = sub_14019c1f0(m_context08);
        if (skeleton != nullptr) {
            Eva::EmMatrix temporary;
            const Eva::EmMatrix* backing;
            if (m_context08 != nullptr) {
                backing = sub_14019c170(m_context08, &temporary);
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

void GBBItemVfxOwner::vf09(void* out, unsigned int node) {
    if (m_context08 != nullptr) {
        Eva::Skeleton* skeleton = sub_14019c1f0(m_context08);
        if (skeleton != nullptr) {
            Eva::EmMatrix matrix = skeleton->GetNodeGlobalMatrix(node);
            SetRotationFromBasis(static_cast<Eva::EmVector*>(out), &matrix);
        }
    }
}

}}}
