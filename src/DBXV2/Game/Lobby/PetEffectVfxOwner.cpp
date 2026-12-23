#include "Game/Lobby/PetEffectVfxOwner.h"
#include <math.h>
#include "Eva/EmObject.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/CharaPet.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Vfx/Object.h"

namespace XG {
namespace Game {
namespace Lobby {

// Turns by roll, then pitch, then yaw; the same formula as 0x1400d9ba0.
static __forceinline void SetRotationFromAngles(Eva::EmMatrix* m, float pitch, float yaw, float roll) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m->Row(0) = identity.Row(0);
    m->Row(1) = identity.Row(1);
    m->Row(2) = identity.Row(2);
    m->Row(3) = identity.Row(3);
    const float sp = sinf(pitch);
    const float cp = cosf(pitch);
    const float sy = sinf(yaw);
    const float cy = cosf(yaw);
    const float sr = sinf(roll);
    const float cr = cosf(roll);
    m->m[0][0] = sy * sp * sr + cr * cy;
    m->m[0][1] = sr * cp;
    m->m[0][2] = sr * sp * cy - cr * sy;
    m->m[1][0] = cr * sp * sy - sr * cy;
    m->m[1][1] = cr * cp;
    m->m[1][2] = cy * sp * cr + sr * sy;
    m->m[2][0] = sy * cp;
    m->m[2][1] = -sp;
    m->m[2][2] = cy * cp;
}

void PetEffectVfxOwner::GetMatrix(Eva::EmMatrix& out) const {
    if (m_object != nullptr) {
        Eva::EmObject* model = m_object->GetEmObject();
        if (model != nullptr) {
            model->GetBaseMatrix(out);
        }
    }
}

void* PetEffectVfxOwner::vf17() {
    if (m_pet != nullptr && m_pet->m_owner10 != nullptr && m_pet->m_owner10->m_unk5a8 != nullptr) {
        return m_pet->m_owner10->m_unk5a8->vf112();
    }
    return nullptr;
}

void PetEffectVfxOwner::vf10(Eva::EmVector& out) {
    if (m_pet != nullptr && m_pet->m_owner10 != nullptr) {
        out = m_pet->m_owner10->GetForward();
        Eva::EmVector angles;
        m_pet->sub_14049ad50(angles);
        Eva::EmMatrix turn;
        SetRotationFromAngles(&turn, angles.x, angles.y, angles.z);
        Eva::EmVector way;
        way.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(out.y), turn.r[1]),
                                                 _mm_mul_ps(_mm_set1_ps(out.x), turn.r[0])),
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
        out = Eva::EmMathConst::vZ;
    }
}

int PetEffectVfxOwner::vf14() {
    if (m_pet != nullptr && m_pet->m_owner10 != nullptr) {
        return m_pet->m_owner10->m_params3f0.m_unk0c;
    }
    return -1;
}

void PetEffectVfxOwner::GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) {
    if (m_object != nullptr) {
        Eva::EmObject* model = m_object->GetEmObject();
        if (model != nullptr) {
            model->GetLocalPosition(out, node);
        }
    }
}

void PetEffectVfxOwner::vf09(void* out, unsigned int node) {
    Eva::EmMatrix matrix;
    m_pet->m_vfx330.GetNodeLocalMatrix(&matrix, node);
    Battle::SetRotationFromBasis(static_cast<Eva::EmVector*>(out), &matrix);
}

void PetEffectVfxOwner::vf02(void* out, unsigned int node) {
    m_pet->m_vfx330.GetNodeMatrix(static_cast<Eva::EmMatrix*>(out), node);
}

void PetEffectVfxOwner::vf03(void* out, unsigned int node) {
    if (m_object != nullptr) {
        Eva::EmObject* model = m_object->GetEmObject();
        if (model != nullptr) {
            model->GetGlobalPosition(*static_cast<Eva::EmVector*>(out), node);
        }
    }
}

void PetEffectVfxOwner::vf08(void* out, unsigned int node) {
    Eva::EmMatrix matrix;
    m_pet->m_vfx330.GetNodeMatrix(&matrix, node);
    Battle::SetRotationFromBasis(static_cast<Eva::EmVector*>(out), &matrix);
}

void PetEffectVfxOwner::vf16(Eva::EmVector& out, int node) {
    if (m_pet != nullptr && m_pet->m_owner10 != nullptr && m_pet->m_owner10->m_unk5a8 != nullptr) {
        Eva::EmVector scale;
        m_pet->m_owner10->m_unk5a8->vf71(scale, node);
        _mm_storeu_ps(&out.x, _mm_mul_ps(_mm_loadu_ps(&out.x), scale.v));
    } else {
        out = Eva::EmMathConst::vOne;
    }
}

void PetEffectVfxOwner::vf15(Eva::EmVector& out) {
    out = Eva::EmMathConst::vOne;
    if (m_pet != nullptr && m_pet->m_owner10 != nullptr && m_pet->m_owner10->m_unk5a8 != nullptr) {
        _mm_storeu_ps(&out.x, _mm_mul_ps(_mm_loadu_ps(&out.x), _mm_set1_ps(m_pet->m_owner10->m_unk5a8->vf98())));
    }
}

namespace {

// A factor in 16.16 fixed point, like Battle::MobStatusTime.
struct Rate16 {
    explicit Rate16(float rate) : value(static_cast<int>(rate * 65536.0f)) {}
    int value;
};

}  // namespace

Vfx::EffectSfix32 PetEffectVfxOwner::GetMotionStep() {
    Vfx::EffectSfix32 step;
    step.value = static_cast<int>(Common::GetFrameDelta() * (60.0f * 65536.0f));
    if (m_pet != nullptr && m_pet->m_owner10 != nullptr && m_pet->m_owner10->m_unk5a8 != nullptr) {
        const Rate16 rate(m_pet->m_owner10->m_unk5a8->vf84());
        step.value = static_cast<int>((static_cast<long long>(rate.value) * step.value) >> 16);
    }
    return step;
}

void PetEffectVfxOwner::vf11(Eva::EmVector& out) {
    if (m_pet != nullptr && m_pet->m_owner10 != nullptr) {
        out = m_pet->m_owner10->GetUp();
    } else {
        out = Eva::EmMathConst::vY;
    }
}

int PetEffectVfxOwner::IsVisible() {
    int hidden = 0;
    int inside = 1;
    if (m_pet == nullptr || m_pet->m_owner10 == nullptr) {
        return 1;
    }
    ILobbyChara* chara = m_pet->m_owner10;
    if (chara->sub_140489040() != 0) {
        inside = 0;
    }
    bool other = false;
    switch (chara->m_unk39c) {
    case 1:
    case 3:
        other = true;
        break;
    }
    if ((other || chara->sub_1404890f0() != 0) && chara->sub_140488d80() == 0) {
        hidden = 1;
    }
    if (chara->vf34(inside) == 0 || hidden != 0) {
        return 0;
    }
    return chara->vf48() == 0;
}

int PetEffectVfxOwner::vf04() const {
    return m_pet != nullptr && m_pet->m_owner10 != nullptr;
}

int PetEffectVfxOwner::vf00(void* name) {
    if (m_object != nullptr) {
        Eva::EmObject* model = m_object->GetEmObject();
        if (model != nullptr) {
            return model->SearchNodeIndex(static_cast<const char*>(name));
        }
    }
    return 0;
}

int PetEffectVfxOwner::FindModel() {
    if (m_pet != nullptr && m_pet->m_owner10 != nullptr) {
        m_object = m_pet->m_vfx330.FindModel();
        return m_object != nullptr;
    }
    m_object = nullptr;
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
