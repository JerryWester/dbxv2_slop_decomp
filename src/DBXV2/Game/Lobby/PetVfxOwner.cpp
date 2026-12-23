#include "Game/Lobby/PetVfxOwner.h"
#include <math.h>
#include "Eva/EmMatrixMath.h"
#include "Eva/EmObject.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CharaPet.h"
#include "Game/Lobby/CharaRide.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Vfx/Object.h"

namespace XG {
namespace Game {
namespace Battle {
void SetRotationFromAngles(Eva::EmMatrix* out, float pitch, float yaw, float roll);  // 0x1400d9ba0
void InvertMatrix(Eva::EmMatrix* out, const Eva::EmMatrix* matrix);                  // 0x140096320
}  // namespace Battle

namespace Lobby {

static __forceinline Eva::EmMatrix Multiply(Eva::EmMatrix lhs, Eva::EmMatrix rhs) {
    const __m128 x = rhs.r[0];
    const __m128 y = rhs.r[1];
    const __m128 z = rhs.r[2];
    const __m128 w = rhs.r[3];
    lhs.r[0] = Eva::MultiplyMatrixRow(lhs.m[0], x, y, z, w);
    lhs.r[1] = Eva::MultiplyMatrixRow(lhs.m[1], x, y, z, w);
    lhs.r[2] = Eva::MultiplyMatrixRow(lhs.m[2], x, y, z, w);
    lhs.r[3] = Eva::MultiplyMatrixRow(lhs.m[3], x, y, z, w);
    return lhs;
}

static __forceinline Eva::EmMatrix Product(const Eva::EmMatrix& lhs, const Eva::EmMatrix& rhs) {
    Eva::EmMatrix r = lhs;
    return *Battle::PostMultiplyMatrix(&r, &rhs);
}

// The turn between two directions; the same as 0x140096fa0.
static __forceinline void QuatBetween(Eva::EmVector* out, const Eva::EmVector& from, const Eva::EmVector& to) {
    const Eva::EmVector a = from;
    Eva::EmVector half;
    half.v = _mm_add_ps(a.v, to.v);
    const float length = sqrtf(half.y * half.y + half.x * half.x + half.z * half.z);
    if (length != 0.0f) {
        half.v = _mm_mul_ps(half.v, _mm_set1_ps(1.0f / length));
    }
    _mm_storeu_ps(&out->x, _mm_setr_ps(a.y * half.z - a.z * half.y, a.z * half.x - a.x * half.z,
                                       a.x * half.y - a.y * half.x, a.y * half.y + a.x * half.x + a.z * half.z));
}

static __forceinline Eva::EmVector Negate(const Eva::EmVector& v) {
    return Eva::EmVector(-v.x, -v.y, -v.z, -v.w);
}

void PetVfxOwner::vf10(Eva::EmVector& out) {
    if (m_chara != nullptr) {
        out = m_chara->GetForward();
        Eva::EmVector angles;
        CharaRide* const ride = m_chara->m_ride610;
        ride->GetPet()->sub_14049ad50(angles);
        Eva::EmMatrix turn;
        Battle::SetRotationFromAngles(&turn, angles.x, angles.y, angles.z);
        Eva::EmVector way;
        way.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(out.x), turn.r[0]),
                                                 _mm_mul_ps(_mm_set1_ps(out.y), turn.r[1])),
                                      _mm_mul_ps(_mm_set1_ps(out.z), turn.r[2])),
                           turn.r[3]);
        out.v = way.v;
        const float x = out.x;
        const float y = out.y;
        const float z = out.z;
        const float length = sqrtf(y * y + x * x + z * z);
        if (length != 0.0f) {
            _mm_storeu_ps(&out.x, _mm_mul_ps(_mm_set1_ps(1.0f / length), out.v));
        }
    } else {
        out = Eva::EmMathConst::vY;
    }
}

Vfx::Object* PetVfxOwner::FindModel() {
    for (const PetVfxLink& link : m_links) {
        if (link.m_type == 0 && link.m_object->vf23() == this) {
            return link.m_object;
        }
    }
    return nullptr;
}

void PetVfxOwner::GetNodeMatrix(Eva::EmMatrix* out, int node) const {
    if (m_nodes != nullptr && node < m_node_count) {
        *out = Product(m_nodes[node], m_base);
    }
}

void PetVfxOwner::GetNodeLocalMatrix(Eva::EmMatrix* out, int node) const {
    if (m_nodes != nullptr && node < m_node_count) {
        *out = m_nodes[node];
    }
}

void PetVfxOwner::vf02(void* out, unsigned int node) {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        Eva::EmMatrix* matrix = static_cast<Eva::EmMatrix*>(out);
        Eva::EmVector position;
        m_chara->m_unk5a8->vf67(position, node);
        const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
        matrix->Row(0) = identity.Row(0);
        matrix->Row(1) = identity.Row(1);
        matrix->Row(2) = identity.Row(2);
        matrix->Row(3) = identity.Row(3);

        Eva::EmVector offset;
        CharaRide* ride = m_chara->m_ride610;
        ride->GetPet()->sub_14049ad60(offset);
        matrix->m[3][0] = offset.x;
        matrix->m[3][1] = offset.y;
        matrix->m[3][2] = offset.z;
        ride = m_chara->m_ride610;
        ride->GetPet()->sub_14049ad70(offset);
        matrix->m[3][0] += offset.x;
        matrix->m[3][1] += offset.y;
        matrix->m[3][2] += offset.z;
        ride = m_chara->m_ride610;
        ride->GetPet()->sub_14049ad40(offset);
        matrix->m[3][0] += position.x + offset.x;
        matrix->m[3][1] += position.y + offset.y;
        matrix->m[3][2] += position.z + offset.z;

        Vfx::Object* object = FindModel();
        if (object != nullptr && object->m_entry->m_pad04 == 1 && (object->m_flags & 0x400000) != 0) {
            Eva::EmObject* model = object->GetEmObject();
            if (model != nullptr) {
                int pelvis = model->SearchNodeIndex("b_C_Pelvis");
                if (pelvis >= 0) {
                    // How far the turn moves the pelvis.
                    Eva::EmMatrix local;
                    model->GetLocalMatrix(local, pelvis);
                    Eva::EmMatrix moved = local;
                    Battle::InvertMatrix(&moved, &moved);
                    Eva::EmVector angles;
                    CharaRide* const ride = m_chara->m_ride610;
                    ride->GetPet()->sub_14049ad50(angles);
                    Eva::EmMatrix turn;
                    Battle::SetRotationFromAngles(&turn, angles.x, angles.y, angles.z);
                    Eva::EmMatrix yaw;
                    Battle::SetRotationFromAngles(&yaw, 0.0f, m_chara->m_yaw910, 0.0f);
                    yaw = Multiply(Multiply(Multiply(moved, turn), local), yaw);
                    _mm_storeu_ps(matrix->m[3], _mm_add_ps(_mm_loadu_ps(matrix->m[3]), _mm_sub_ps(yaw.r[3], local.r[3])));
                }
            }
        }
    }
}

void PetVfxOwner::vf08(void* out, unsigned int node) {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        Eva::EmQuat* rotation = static_cast<Eva::EmQuat*>(out);
        if (m_unk6c == 0) {
            Eva::EmVector angles;
            CharaRide* const ride = m_chara->m_ride610;
            ride->GetPet()->sub_14049ad50(angles);
            // The same formula as Battle::BuildQuatFromEuler (0x140252400).
            rotation->v = Eva::EmMathConst::qIdentity.v;
            const float x = angles.x * 0.5f;
            const float sx = sinf(x);
            const float cx = cosf(x);
            const float y = (angles.y + m_chara->m_yaw910) * 0.5f;
            const float sy = sinf(y);
            const float cy = cosf(y);
            const float z = angles.z * 0.5f;
            const float sz = sinf(z);
            const float cz = cosf(z);
            _mm_storeu_ps(&rotation->x, _mm_setr_ps(cy * sx * cz - sy * cx * sz, sy * cx * cz + cy * sx * sz,
                                                    cy * cx * sz - sy * sx * cz, cy * cx * cz + sy * sx * sz));
        } else {
            m_chara->m_unk5a8->vf69(*rotation, node);
        }
    }
}

void PetVfxOwner::vf12(Eva::EmVector& out) {
    if (m_chara != nullptr) {
        Vfx::Object* object = FindModel();
        if (object != nullptr) {
            Eva::EmObject* model = object->GetEmObject();
            if (model != nullptr) {
                int pelvis = model->SearchNodeIndex("b_C_Pelvis");
                if (pelvis >= 0) {
                    Eva::EmMatrix local;
                    model->GetLocalMatrix(local, pelvis);
                    Eva::EmMatrix moved = local;
                    Battle::InvertMatrix(&moved, &moved);
                    Eva::EmVector angles;
                    CharaRide* const ride = m_chara->m_ride610;
                    ride->GetPet()->sub_14049ad50(angles);
                    Eva::EmMatrix turn;
                    Battle::SetRotationFromAngles(&turn, angles.x, angles.y, angles.z);
                    Eva::EmMatrix yaw;
                    Battle::SetRotationFromAngles(&yaw, 0.0f, m_chara->m_yaw910, 0.0f);
                    yaw = Multiply(Multiply(Multiply(moved, turn), local), yaw);
                    Battle::SetRotationFromBasis(&out, &yaw);
                    return;
                }
            }
        }
    }
    QuatBetween(&out, Eva::EmMathConst::vY, Negate(Eva::EmMathConst::vZ));
}

int PetVfxOwner::IsVisible() {
    int hidden = 0;
    int inside = 1;
    if (m_chara->sub_140489040() != 0) {
        inside = 0;
    }
    bool other = false;
    switch (m_chara->m_unk39c) {
    case 1:
    case 3:
        other = true;
        break;
    }
    if ((other || m_chara->sub_1404890f0() != 0) && m_chara->sub_140488d80() == 0) {
        hidden = 1;
    }
    if (m_chara->vf34(inside) == 0 || hidden != 0) {
        return 0;
    }
    return m_chara->vf48() == 0;
}

int PetVfxOwner::vf00(void* name) {
    if (m_chara == nullptr) {
        return -1;
    }
    if (m_chara->m_unk5a8 == nullptr) {
        return 0;
    }
    return m_chara->m_unk5a8->vf64(static_cast<const char*>(name));
}

void PetVfxOwner::UpdateNodes(const Vfx::Object* object) {
    if (object->m_entry->m_pad02 == 0) {
        Eva::EmObject* model = object->GetEmObject();
        int count = model->GetNodeCount();
        if (m_node_count != count) {
            m_node_count = count;
            if (m_nodes != nullptr) {
                delete[] m_nodes;
                m_nodes = nullptr;
            }
            if (m_node_count > 0) {
                // The game's array has no constructor to run; EmMatrix declares an empty one here.
                struct PlainMatrix {
                    __m128 r[4];
                };
                m_nodes = reinterpret_cast<Eva::EmMatrix*>(XG_NEW PlainMatrix[m_node_count]);
            }
        }
        for (int i = 0; i < m_node_count; ++i) {
            model->GetLocalMatrix(m_nodes[i], i);
        }
        model->GetBaseMatrix(m_base);
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
