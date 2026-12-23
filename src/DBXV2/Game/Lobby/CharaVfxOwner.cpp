#include "Game/Lobby/CharaVfxOwner.h"
#include "Eva/Skeleton.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

void CharaVfxOwner::GetMatrix(Eva::EmMatrix& out) const {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        m_chara->m_unk5a8->vf62(out);
    }
}

void* CharaVfxOwner::vf17() {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        return m_chara->m_unk5a8->vf112();
    }
    return nullptr;
}

void CharaVfxOwner::vf10(Eva::EmVector& out) {
    if (m_chara != nullptr) {
        out = m_chara->GetForward();
    } else {
        out = Eva::EmMathConst::vY;
    }
}

int CharaVfxOwner::vf14() {
    if (m_chara != nullptr) {
        return m_chara->m_params3f0.m_unk0c;
    }
    return -1;
}

int CharaVfxOwner::vf06(void* arg) {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        return m_chara->m_unk5a8->vf65(static_cast<int>(reinterpret_cast<long long>(arg)));
    }
    return -1;
}

void CharaVfxOwner::GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        const Eva::Skeleton* skeleton = m_chara->m_unk5a8->vf167();
        if (skeleton != nullptr) {
            out = skeleton->GetNodeLocalTransform(node).translate;
        }
    }
}

void CharaVfxOwner::vf09(void* out, unsigned int node) {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        const Eva::Skeleton* skeleton = m_chara->m_unk5a8->vf167();
        if (skeleton != nullptr) {
            *static_cast<Eva::EmVector*>(out) = skeleton->GetNodeLocalTransform(node).rotate;
        }
    }
}

void CharaVfxOwner::vf02(void* out, unsigned int node) {
    if (m_chara != nullptr) {
        Common::IChara* model = m_chara->m_unk5a8;
        if (model != nullptr) {
            Eva::EmMatrix* matrix = static_cast<Eva::EmMatrix*>(out);
            model->vf73(*matrix, node);
            if (node == model->vf65(0x18)) {
                switch (m_chara->m_action630.m_id) {
                case 0x5a:
                case 0x5b:
                case 0x5c:
                case 0x5d:
                case 0x5e:
                case 0x5f:
                case 0x60:
                case 0x61:
                    // GUESS: actions without a height of their own; see ILobbyChara.
                    matrix->m[3][1] += m_chara->sub_140488310();
                    break;
                }
            }
        }
    }
}

void CharaVfxOwner::vf03(void* out, unsigned int node) {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        m_chara->m_unk5a8->vf67(*static_cast<Eva::EmVector*>(out), node);
    }
}

void CharaVfxOwner::vf08(void* out, unsigned int node) {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        m_chara->m_unk5a8->vf69(*static_cast<Eva::EmQuat*>(out), node);
    }
}

void CharaVfxOwner::vf16(Eva::EmVector& out, int node) {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        Eva::EmVector scale;
        m_chara->m_unk5a8->vf71(scale, node);
        _mm_storeu_ps(&out.x, _mm_mul_ps(_mm_loadu_ps(&out.x), scale.v));
    }
}

void CharaVfxOwner::vf15(Eva::EmVector& out) {
    out = Eva::EmMathConst::vOne;
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        _mm_storeu_ps(&out.x, _mm_mul_ps(_mm_loadu_ps(&out.x), _mm_set1_ps(m_chara->m_unk5a8->vf98())));
    }
}

namespace {

// A factor in 16.16 fixed point, like Battle::MobStatusTime.
struct Rate16 {
    explicit Rate16(float rate) : value(static_cast<int>(rate * 65536.0f)) {}
    int value;
};

}  // namespace

Vfx::EffectSfix32 CharaVfxOwner::GetMotionStep() {
    Vfx::EffectSfix32 step;
    step.value = static_cast<int>(Common::GetFrameDelta() * (60.0f * 65536.0f));
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        const Rate16 rate(m_chara->m_unk5a8->vf84());
        step.value = static_cast<int>((static_cast<long long>(rate.value) * step.value) >> 16);
    }
    return step;
}

void CharaVfxOwner::vf11(Eva::EmVector& out) {
    if (m_chara != nullptr) {
        out = m_chara->GetUp();
    } else {
        out = Eva::EmMathConst::vY;
    }
}

int CharaVfxOwner::IsVisible() {
    if (m_unk10 != 0) {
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
    }
    return m_chara->vf48() == 0;
}

int CharaVfxOwner::vf00(void* name) {
    if (m_chara != nullptr && m_chara->m_unk5a8 != nullptr) {
        return m_chara->m_unk5a8->vf64(static_cast<const char*>(name));
    }
    return -1;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
