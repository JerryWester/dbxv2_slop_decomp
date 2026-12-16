// XG::Game::Vfx::TtlVfxOwner
#include "XG/Heap.h"
#include <cmath>
#include "Game/Vfx/TtlVfxOwner.h"
#include "Eva/Skeleton.h"
#include "Game/Common/FrameTiming.h"

namespace XG {
namespace Game {
namespace Vfx {

struct TtlCharaModel {
    virtual void v000();
    virtual void v001();
    virtual void v002();
    virtual void v003();
    virtual void v004();
    virtual void v005();
    virtual void v006();
    virtual void v007();
    virtual void v008();
    virtual void v009();
    virtual void v010();
    virtual void v011();
    virtual void v012();
    virtual void v013();
    virtual void v014();
    virtual void v015();
    virtual void v016();
    virtual void v017();
    virtual void v018();
    virtual void v019();
    virtual void v020();
    virtual void v021();
    virtual void v022();
    virtual void v023();
    virtual void v024();
    virtual void v025();
    virtual void v026();
    virtual void v027();
    virtual void v028();
    virtual void v029();
    virtual void v030();
    virtual void v031();
    virtual void v032();
    virtual void v033();
    virtual void v034();
    virtual void v035();
    virtual void v036();
    virtual void v037();
    virtual void v038();
    virtual void v039();
    virtual void v040();
    virtual void v041();
    virtual void v042();
    virtual void v043();
    virtual void v044();
    virtual void v045();
    virtual void v046();
    virtual void v047();
    virtual void v048();
    virtual void v049();
    virtual void v050();
    virtual void v051();
    virtual void v052();
    virtual void v053();
    virtual void v054();
    virtual void v055();
    virtual void v056();
    virtual void v057();
    virtual void v058();
    virtual void v059();
    virtual void v060();
    virtual void v061();
    virtual void v062();
    virtual void v063();
    virtual int vf64(void* arg);              // [64]  +0x200
    virtual int vf65(void* arg);              // [65]  +0x208
    virtual void v066();
    virtual void vf67(void* out, unsigned int node);      // [67]  +0x218
    virtual void v068();
    virtual void v069();
    virtual void v070();
    virtual void v071();
    virtual void v072();
    virtual void vf73(void* out, unsigned int node);      // [73]  +0x248
    virtual void v074();
    virtual void v075();
    virtual void v076();
    virtual void v077();
    virtual void v078();
    virtual void v079();
    virtual void v080();
    virtual void v081();
    virtual void v082();
    virtual void v083();
    virtual void v084();
    virtual void v085();
    virtual void v086();
    virtual void v087();
    virtual void v088();
    virtual void v089();
    virtual void v090();
    virtual void v091();
    virtual void v092();
    virtual void v093();
    virtual void v094();
    virtual void v095();
    virtual void v096();
    virtual void v097();
    virtual void v098();
    virtual void v099();
    virtual void v100();
    virtual void v101();
    virtual void v102();
    virtual void v103();
    virtual void v104();
    virtual void v105();
    virtual void v106();
    virtual void v107();
    virtual void v108();
    virtual void v109();
    virtual void v110();
    virtual void v111();
    virtual void* vf112();                    // [112] +0x380
    virtual void v113();
    virtual void v114();
    virtual void v115();
    virtual void v116();
    virtual void v117();
    virtual void v118();
    virtual void v119();
    virtual void v120();
    virtual void v121();
    virtual void v122();
    virtual void v123();
    virtual void v124();
    virtual void v125();
    virtual void v126();
    virtual void v127();
    virtual void v128();
    virtual void v129();
    virtual void v130();
    virtual void v131();
    virtual void v132();
    virtual void v133();
    virtual void v134();
    virtual void v135();
    virtual void v136();
    virtual void v137();
    virtual void v138();
    virtual void v139();
    virtual void v140();
    virtual void v141();
    virtual void v142();
    virtual void v143();
    virtual void v144();
    virtual void v145();
    virtual void v146();
    virtual void v147();
    virtual void v148();
    virtual void v149();
    virtual void v150();
    virtual void v151();
    virtual void v152();
    virtual void v153();
    virtual void v154();
    virtual void v155();
    virtual void v156();
    virtual void v157();
    virtual void v158();
    virtual void v159();
    virtual void v160();
    virtual void v161();
    virtual void v162();
    virtual void v163();
    virtual void v164();
    virtual void v165();
    virtual void v166();
    virtual const Eva::Skeleton* GetSkeleton();  // [167] +0x538
};

struct TtlBattleChara {
    unsigned char m_pad000[0x4d8];
    TtlCharaModel* m_model;  // +0x4d8
};

struct TtlBattleManager1415681C0 {
    TtlCharaModel* GetCharaModel(int index) const {
        if (static_cast<unsigned int>(index) < 14 && m_charas[index] != nullptr) {
            return m_charas[index]->m_model;
        }
        return nullptr;
    }

    unsigned char m_pad0000[0x3a58];
    TtlBattleChara* m_charas[14];  // +0x3a58
};

extern TtlBattleManager1415681C0* dat_1415681c0;

float CalcAngleXZ(const Eva::EmVector& a, const Eva::EmVector& b) {
    const float ax = a.x;
    const float az = a.z;
    const float bx = b.x;
    const float bz = b.z;
    if (a.y * a.y + ax * ax + az * az == 0.0f) {
        return 0.0f;
    }
    if (b.y * b.y + bx * bx + bz * bz == 0.0f) {
        return 0.0f;
    }
    return atan2f(bz * ax - bx * az, bz * az + bx * ax);
}

TtlVfxOwner::TtlVfxOwner()
    : m_chara_index(-1),
      m_unk0c(0),
      m_position(Eva::EmMathConst::vW),
      m_rotation(Eva::EmMathConst::vW),
      m_scale(Eva::EmMathConst::vOne),
      m_matrix(Eva::EmMathConst::mIdentity),
      m_visible(1),
      m_reverse(0),
      m_motion_sync(0),
      m_start_frame(0),
      m_max_frame(0) {}

inline TtlVfxOwner::~TtlVfxOwner() {}

static inline void setMatrixRotationYXZ(Eva::EmMatrix& m, float rx, float ry, float rz) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.Row(3) = identity.Row(3);
    float sx = sinf(rx);
    float cx = cosf(rx);
    float sy = sinf(ry);
    float cy = cosf(ry);
    float sz = sinf(rz);
    float cz = cosf(rz);

    m.m[0][0] = cy * cz + sx * sy * sz;
    m.m[0][1] = cx * sz;
    m.m[0][2] = sx * cy * sz - sy * cz;
    m.m[1][0] = sx * sy * cz - cy * sz;
    m.m[1][1] = cx * cz;
    m.m[1][2] = sy * sz + sx * cy * cz;
    m.m[2][0] = cx * sy;
    m.m[2][1] = -sx;
    m.m[2][2] = cx * cy;
}

static inline void postTranslateMatrix(Eva::EmMatrix& m, const Eva::EmVector& pos) {
    float px = pos.x;
    float py = pos.y;
    float pz = pos.z;
    for (int i = 0; i < 4; ++i) {
        float w = m.m[i][3];
        m.m[i][0] += w * px;
        m.m[i][1] += w * py;
        m.m[i][2] += w * pz;
    }
}

void TtlVfxOwner::Update() {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m_matrix.Row(0) = identity.Row(0);
    m_matrix.Row(1) = identity.Row(1);
    m_matrix.Row(2) = identity.Row(2);
    m_matrix.Row(3) = identity.Row(3);
    setMatrixRotationYXZ(m_matrix, m_rotation.x, m_rotation.y, m_rotation.z);
    postTranslateMatrix(m_matrix, m_position);
    if (m_unk0c == 1) {
        m_unk0c = 0;
    }
}

void TtlVfxOwner::GetMatrix(Eva::EmMatrix& out) const {
    out = m_matrix;
}

void* TtlVfxOwner::vf17() {
    TtlBattleManager1415681C0* mgr = dat_1415681c0;
    if (m_chara_index >= 0 && mgr->GetCharaModel(m_chara_index) != nullptr) {
        return mgr->GetCharaModel(m_chara_index)->vf112();
    }
    if (mgr->m_charas[0] != nullptr) {
        return mgr->m_charas[0]->m_model->vf112();
    }
    return nullptr;
}

int TtlVfxOwner::vf06(void* arg) {
    if (m_chara_index >= 0 && dat_1415681c0->GetCharaModel(m_chara_index) != nullptr) {
        return dat_1415681c0->GetCharaModel(m_chara_index)->vf65(arg);
    }
    return -1;
}

void TtlVfxOwner::GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) {
    if (m_chara_index >= 0 && dat_1415681c0->GetCharaModel(m_chara_index) != nullptr) {
        const Eva::Skeleton* skeleton = dat_1415681c0->GetCharaModel(m_chara_index)->GetSkeleton();
        if (skeleton != nullptr) {
            out = skeleton->GetNodeLocalTransform(node).translate;
        }
    }
}

void TtlVfxOwner::vf02(void* out, unsigned int node) {
    if (m_chara_index >= 0 && dat_1415681c0->GetCharaModel(m_chara_index) != nullptr) {
        dat_1415681c0->GetCharaModel(m_chara_index)->vf73(out, node);
    }
}

void TtlVfxOwner::vf03(void* out, unsigned int node) {
    if (m_chara_index >= 0 && dat_1415681c0->GetCharaModel(m_chara_index) != nullptr) {
        dat_1415681c0->GetCharaModel(m_chara_index)->vf67(out, node);
    }
}

short TtlVfxOwner::GetMotionMaxFrame() {
    return m_max_frame;
}

short TtlVfxOwner::GetMotionStartFrame() {
    return m_start_frame;
}

EffectSfix32 TtlVfxOwner::GetMotionStep() {
    EffectSfix32 step;
    step.value = static_cast<int>(Common::GetFrameDelta() * 60.0f * 65536.0f);
    if (m_reverse != 0) {
        step.value = static_cast<int>(static_cast<short>(-(step.value >> 16))) << 16;
    }
    return step;
}

int TtlVfxOwner::IsVisible() {
    if (m_unk0c == 0 && m_visible != 0) {
        return 1;
    }
    return 0;
}

int TtlVfxOwner::vf00(void* arg) {
    if (m_chara_index >= 0 && dat_1415681c0->GetCharaModel(m_chara_index) != nullptr) {
        return dat_1415681c0->GetCharaModel(m_chara_index)->vf64(arg);
    }
    return -1;
}

void TtlVfxOwner::SetMotionFrames(short start_frame, short max_frame) {
    m_start_frame = start_frame;
    m_max_frame = max_frame;
}

void TtlVfxOwner::SetPosition(float x, float y, float z) {
    m_position.Set(x, y, z, m_position.w);
}

void TtlVfxOwner::SetRotation(float x, float y, float z) {
    m_rotation.x = x;
    m_rotation.y = y;
    m_rotation.z = z;
}

void TtlVfxOwner::SetScale(float x, float y, float z) {
    m_scale.x = x;
    m_scale.y = y;
    m_scale.z = z;
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
