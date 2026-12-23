// The calls of HeapAlloc sit in a terminate region (#1626).
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "Game/Common/CharaAttachPhysics.h"

#include <stdlib.h>
#include <string.h>

#include "Eva/Skeleton.h"
#include "Game/Battle/FpfMath.h"
#include "XG/HeapManager.h"
#include "XG/SecondaryAction.h"
#include "XG/SecondaryBody.h"
#include "XG/SecondaryConstraint.h"

namespace XG {

using Eva::EmMathConst;
using Eva::EmMatrix;

namespace Game {
namespace Battle {
void InvertMatrix(EmMatrix* out, const EmMatrix* matrix);  // 0x140096320
}

namespace Common {

// A file of secondary motion: chunks that follow each other up to "END0".
// With `m_swap` all numbers are big-endian.
struct ScdHeader {
    char m_magic[4];
    unsigned char m_unknown4[2];
    unsigned char m_version;  // +0x6
    unsigned char m_unknown7;
    unsigned char m_swap;  // +0x8, bit 0
    unsigned char m_unknown9[7];
};
struct ScdChunk {
    unsigned int m_tag;
    unsigned int m_size;  // to the next chunk
    unsigned char m_data[8];
};

// Each makes the parts of one kind of chunk.
void sub_140350750(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_140350a70(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_140350ec0(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_1403512b0(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_1403516f0(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_140351b30(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_140351f90(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_1403523a0(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_140352c30(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_140353450(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_140353c90(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);
void sub_1403540c0(CharaAttachPhysics* self, const ScdChunk* chunk, int swap, int deferred);

namespace {

typedef std::list<SecondaryBody*> BodyList;

inline SecondaryBody* FindBody(BodyList& bodies, int node) {
    for (BodyList::iterator it = bodies.begin(); it != bodies.end(); ++it) {
        if ((*it)->m_kind == node) return *it;
        if ((*it)->m_kind > node) break;
    }
    return nullptr;
}

inline float ReadFloat(const void* data, int swap) {
    if (swap) {
        const unsigned int bits = _byteswap_ulong(*static_cast<const unsigned int*>(data));
        return *reinterpret_cast<const float*>(&bits);
    }
    return *static_cast<const float*>(data);
}
inline unsigned int ReadSize(unsigned int size, int swap) { return swap ? _byteswap_ulong(size) : size; }

inline void Scale(EmMatrix* matrix, float scale) {
    const __m128 factor = _mm_set1_ps(scale);
    matrix->r[0] = _mm_mul_ps(matrix->r[0], factor);
    matrix->r[1] = _mm_mul_ps(matrix->r[1], factor);
    matrix->r[2] = _mm_mul_ps(matrix->r[2], factor);
}
inline EmMatrix Multiply(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix copy = a;
    return *Battle::PostMultiplyMatrix(&copy, &b);
}
inline __m128 MultiplyRow(__m128 row, const EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.m128_f32[0]), m.r[0]),
                                 _mm_mul_ps(_mm_set1_ps(row.m128_f32[1]), m.r[1])),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.m128_f32[2]), m.r[2]),
                                 _mm_mul_ps(_mm_set1_ps(row.m128_f32[3]), m.r[3])));
}
// The same as Multiply with the product written out.
inline EmMatrix MultiplyRows(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix result;
    result.r[0] = MultiplyRow(a.r[0], b);
    result.r[1] = MultiplyRow(a.r[1], b);
    result.r[2] = MultiplyRow(a.r[2], b);
    result.r[3] = MultiplyRow(a.r[3], b);
    return result;
}

}  // namespace

CharaAttachPhysics::CharaAttachPhysics(CharaWorld778* world, Eva::Skeleton* skeleton, int body_num, int constraint_num,
                                       int action_num)
    : CharaPartModel{world, skeleton},
      m_matrix(EmMathConst::mIdentity),
      m_scale(1.0f),
      m_inverse_scale(1.0f),
      m_unknown080(EmMathConst::vZero),
      m_unknown090(EmMathConst::qIdentity),
      m_unknown0a0(EmMathConst::vZero),
      m_unknown0b0(EmMathConst::qIdentity),
      m_unknown0c0(EmMathConst::mIdentity),
      m_unknown100(10.0f),
      m_unknown104(0.0f),
      m_unknown108(0),
      m_rate_changed(1),
      m_rate110(0.0f),
      m_rate114(0.0f),
      m_bodies(body_num),
      m_constraints(constraint_num),
      m_actions(action_num) {}

CharaAttachPhysics::~CharaAttachPhysics() {
    ClearActions(0);
    ClearConstraints(0);
    ClearBodies(0);
}

SecondaryBody* CharaAttachPhysics::AddBody(int node, const void* shape, const void* param, int deferred) {
    if (node >= static_cast<int>(m_skeleton->GetNodeNum())) return nullptr;
    SecondaryBody* body = nullptr;
    BodyList::iterator it = m_bodies.begin();
    for (; it != m_bodies.end(); ++it) {
        if ((*it)->m_kind > node) break;
        if ((*it)->m_kind == node) {
            body = *it;
            break;
        }
    }
    const EmMatrix global = m_skeleton->GetNodeGlobalMatrices()[node];
    EmMatrix world = Multiply(global, m_matrix);
    Scale(&world, m_inverse_scale);
    if (!body) {
        body = new (nullptr, -1, nullptr)
            SecondaryBody(static_cast<MapPhysicsWorld*>(m_unk0), node, &world, shape, param, deferred);
        EmMatrix relative = global;
        const int parent = m_skeleton->GetNodes()[node].parent;
        if (parent != -1) {
            EmMatrix inverse;
            Battle::InvertMatrix(&inverse, &m_skeleton->GetNodeGlobalMatrices()[parent]);
            relative = MultiplyRows(global, inverse);
        }
        body->m_center_matrix = relative;
        body->SetCenter(&body->m_center);
        body->m_unknown090 = relative;
        m_bodies.insert(it, body);
    } else {
        body->Create(&world, shape, param, deferred);
    }
    return body;
}

SecondaryConstraint* CharaAttachPhysics::AddConstraint(int node_a, int node_b, const SecondaryConstraintParam* param,
                                                       int deferred) {
    SecondaryBody* body_a = FindBody(m_bodies, node_a);
    if (!body_a) return nullptr;
    SecondaryBody* body_b = FindBody(m_bodies, node_b);
    if (!body_b) return nullptr;
    SecondaryConstraint* constraint = new (nullptr, -1, nullptr)
        SecondaryConstraint(static_cast<MapPhysicsWorld*>(m_unk0), body_a, body_b, param, deferred);
    m_constraints.push_back(constraint);
    return constraint;
}

void CharaAttachPhysics::Start(int deferred) {
    for (SecondaryBody* body : m_bodies) body->Add(deferred);
    for (SecondaryConstraint* constraint : m_constraints) constraint->Enable(deferred);
    for (SecondaryAction* action : m_actions) action->Add(deferred);
}

CharaPartBody* CharaAttachPhysics::GetBody(int index) {
    if (index >= GetBodyNum()) return nullptr;
    BodyList::iterator it = m_bodies.begin();
    std::advance(it, index);
    return reinterpret_cast<CharaPartBody*>(*it);
}

void CharaAttachPhysics::GetWorldMatrix(EmMatrix* out, const EmMatrix* node) const {
    *out = Multiply(*node, m_matrix);
    out->r[0] = _mm_mul_ps(out->r[0], _mm_set1_ps(m_inverse_scale));
    out->r[1] = _mm_mul_ps(out->r[1], _mm_set1_ps(m_inverse_scale));
    out->r[2] = _mm_mul_ps(out->r[2], _mm_set1_ps(m_inverse_scale));
}

int CharaAttachPhysics::Setup(const void* data, float scale, int deferred) {
    const ScdHeader* header = static_cast<const ScdHeader*>(data);
    if (strncmp(header->m_magic, "#SCD", 4) != 0) return 0;
    const int swap = header->m_swap & 1;
    const int version = header->m_version;
    m_unknown100 = 10.0f;
    m_scale = scale;
    m_inverse_scale = 1.0f / scale;
    const ScdChunk* chunk = reinterpret_cast<const ScdChunk*>(header + 1);
    for (;;) {
        switch (chunk->m_tag) {
            case '0DNE':
                return 1;
            case '0GFC':
                m_unknown100 = ReadFloat(chunk->m_data, swap);
                m_unknown104 = 0.0f;
                break;
            case '1GFC':
                m_unknown100 = ReadFloat(chunk->m_data, swap);
                m_unknown104 = ReadFloat(chunk->m_data + 4, swap);
                break;
            case '0YDB':
                if (version != 1) {
                    sub_140353c90(this, chunk, swap, deferred);
                } else {
                    sub_140350a70(this, chunk, swap, deferred);
                }
                break;
            case '1YDB':
                if (version != 1) {
                    sub_1403540c0(this, chunk, swap, deferred);
                } else {
                    sub_140350ec0(this, chunk, swap, deferred);
                }
                break;
            case '2YDB':
                if (version == 1) sub_1403512b0(this, chunk, swap, deferred);
                break;
            case '3YDB':
                if (version == 1) sub_1403516f0(this, chunk, swap, deferred);
                break;
            case '4YDB':
                if (version == 1) sub_140351b30(this, chunk, swap, deferred);
                break;
            case '5YDB':
                if (version == 1) sub_140351f90(this, chunk, swap, deferred);
                break;
            case '0RSC':
                sub_1403523a0(this, chunk, swap, deferred);
                break;
            case '1RSC':
                sub_140352c30(this, chunk, swap, deferred);
                break;
            case '2RSC':
                sub_140353450(this, chunk, swap, deferred);
                break;
            case '0TCA':
                sub_140350750(this, chunk, swap, deferred);
                break;
        }
        chunk = reinterpret_cast<const ScdChunk*>(reinterpret_cast<const char*>(chunk) + ReadSize(chunk->m_size, swap));
    }
}

void CharaAttachPhysics::ClearActions(int deferred) {
    for (SecondaryAction* action : m_actions) action->Destroy(deferred);
    m_actions.clear();
}

void CharaAttachPhysics::ClearBodies(int deferred) {
    ClearActions(deferred);
    ClearConstraints(deferred);
    if (deferred) {
        for (SecondaryBody* body : m_bodies) body->Release(deferred, 1);
    } else {
        for (SecondaryBody* body : m_bodies) delete body;
    }
    m_bodies.clear();
}

void CharaAttachPhysics::ClearConstraints(int deferred) {
    for (SecondaryConstraint* constraint : m_constraints) constraint->Destroy(deferred);
    m_constraints.clear();
}

void CharaAttachPhysics::Stop(int deferred) {
    for (SecondaryAction* action : m_actions) action->Remove(deferred);
    for (SecondaryConstraint* constraint : m_constraints) constraint->Disable(deferred);
    for (SecondaryBody* body : m_bodies) body->Remove(deferred);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
