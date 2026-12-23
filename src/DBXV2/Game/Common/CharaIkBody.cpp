#include "Game/Common/CharaIkBody.h"
#include <cmath>
#include <cstddef>
#include <cstring>
#include <vector>
#include "Eva/Skeleton.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaParamFiles.h"
#include "XG/Heap.h"
#include "XG/IkBone.h"

struct CharaIkFiles {
    const void* sub_140170b00();  // the file of the feet, only declared
};
struct CharaIkBattle {
    unsigned char m_pad0000[0x37b8];
    CharaIkFiles m_files37b8;
};
extern CharaIkBattle* g_1415681c0;

// XG::Game::Lobby::CResourceAdaptor.
class LobbyResourceHolder {
public:
    LobbyResourceHolder();                           // 0x1403b3d80
    const void* sub_1403b46d0(unsigned int file);    // only declared

    void* m_unk00;
};
extern LobbyResourceHolder* g_141582a40;

struct CharaIkMap {
    unsigned char m_pad00[0x70];
    void* m_world70;  // the collision of the stage
};
extern std::vector<CharaIkMap*> g_141587a58;  // the loaded stages

namespace XG {
namespace Game {
namespace Common {

static_assert(offsetof(CharaIkBody, m_ik100) == 0x100, "place of the IkCharacter");
static_assert(offsetof(CharaIkBody, m_unk1b0) == 0x1b0, "end of the IkCharacter");
static_assert(offsetof(CharaIkBody, m_collision25c) == 0x25c, "last member");

namespace {

enum { FILE_FEET = 13, COLLISION_DEFAULT = 0x1c };

inline LobbyResourceHolder* GetLobbyResource() {
    if (g_141582a40 == nullptr) g_141582a40 = new (nullptr, -1, nullptr) LobbyResourceHolder();
    return g_141582a40;
}

inline void CopyMatrix(Eva::EmMatrix* out, const Eva::EmMatrix& matrix) {
    for (int i = 0; i < 4; ++i) out->Row(i) = matrix.Row(i);
}

inline void Normalize(Eva::EmVector* v) {
    const float length = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (length != 0.0f) v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
}

inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

}  // namespace

inline void CharaIkBody::SetName(int foot, int name, const char* text) {
    m_names60[foot][name][0] = '\0';
    strncat(m_names60[foot][name], text, sizeof(m_names60[foot][name]) - 1);
}

inline const char* CharaIkBody::GetName(int foot, int name) const {
    if (m_names60[foot][name][0] == '\0') return nullptr;
    return m_names60[foot][name];
}

// The toes, or the ankle when there are none.
inline const char* CharaIkBody::GetFootName(int foot) const {
    if (GetName(foot, NAME_TOE) != nullptr) return GetName(foot, NAME_TOE);
    return GetName(foot, NAME_END);
}

CharaIkBody::CharaIkBody(IChara* chara)
    : m_ready00(0),
      m_disabled04(0),
      m_chara08(chara),
      m_free_feet10(0),
      m_size14(1.0f),
      m_foot_num_e8(0),
      m_unk1b0(0.4f),
      m_max_offset1b4(0.3f),
      m_cast_up1b8(0.4f),
      m_cast_down1bc(0.65f),
      m_step_limit1c0(0.5f),
      m_end_offset1c4(0.1f),
      m_toe_offset1c8(0.02f),
      m_unk1cc(0.0f),
      m_given_feet1d8(0),
      m_use_given1dc(0),
      m_base1e0(Eva::EmMathConst::vZero),
      m_unk224(1),
      m_unk228(0),
      m_height234(0.0f),
      m_unk238(0.8f),
      m_unk23c(0.15f),
      m_unk240(2.0f),
      m_unk244(2.0f),
      m_offset248(0.0f),
      m_has_toes24c(0),
      m_unk250(0),
      m_restart254(0),
      m_move_body258(0) {
    for (int i = 0; i < FOOT_NUM; ++i) {
        for (int j = 0; j < NAME_NUM; ++j) m_names60[i][j][0] = '\0';
    }
    for (int i = 0; i < FOOT_NUM; ++i) {
        m_kinds_e0[i] = -1;
        m_end_offsets_ec[i] = 0.0f;
        m_toe_offsets_f4[i] = 0.0f;
        m_slots1d0[i] = -1;
        m_ground_frames22c[i] = 0;
        m_feet1f0[i] = Eva::EmMathConst::vZero;
    }

    const void* file = nullptr;
    if (g_1415681c0 != nullptr) {
        file = g_1415681c0->m_files37b8.sub_140170b00();
    } else if (LobbyResourceHolder* lobby = GetLobbyResource()) {
        file = lobby->sub_1403b46d0(FILE_FEET);
    }
    if (file != nullptr) {
        const CharaCostumeRow* row =
            FindCharaCostumeRow(static_cast<const CharaCostumeFile*>(file), chara->vf30(), chara->vf155());
        if (row != nullptr) {
            m_unk1b0 = row->m_unk04;
            m_max_offset1b4 = row->m_max_offset;
            m_cast_up1b8 = row->m_cast_up;
            m_cast_down1bc = row->m_cast_down;
            m_step_limit1c0 = row->m_step_limit;
            m_end_offset1c4 = row->m_end_offset;
            m_toe_offset1c8 = row->m_toe_offset;
            m_unk1cc = row->m_unk20;
            m_unk23c = row->m_unk28;
            m_unk240 = row->m_unk2c;
            m_unk244 = row->m_unk30;
            m_unk238 = row->m_unk24;
            m_offset248 = row->m_height;
            m_has_toes24c = row->m_flags & 1;
            m_disabled04 = (row->m_flags >> 1) & 1;
        }
    }
    m_size14 = m_chara08->vf97();
    m_collision25c = COLLISION_DEFAULT;
    CopyMatrix(&m_world20, Eva::EmMathConst::mIdentity);
    m_follow210 = Eva::EmMathConst::vZero;
    m_follow_distance220 = 0.05f;
}

CharaIkBody::~CharaIkBody() {
    m_ik100.ClearBones();
    m_ik100.ClearAuxiliary();
}

void CharaIkBody::ResetHeight() {
    Eva::EmVector offset = Eva::EmMathConst::vZero;
    offset.y = m_offset248;
    m_chara08->vf63(offset);
}

void CharaIkBody::MeasureFeet() {
    Eva::Skeleton* skeleton = m_chara08->vf166();
    if (skeleton == nullptr) return;
    const Eva::EmMatrix world = m_world20;
    Eva::EmVector up = world.Row(1);
    Normalize(&up);

    m_ik100.m_max_offset = m_max_offset1b4;
    IkBoneLeg* legs[FOOT_NUM] = {nullptr, nullptr};
    IkBone* others[FOOT_NUM] = {nullptr, nullptr};
    for (int i = 0; i < m_foot_num_e8; ++i) {
        const int slot = m_slots1d0[i];
        if (slot == -1) continue;
        const int kind = m_kinds_e0[i];
        IkBone* bone = m_ik100.GetBone(slot);
        bone->SetCast(m_cast_up1b8, m_cast_down1bc);
        if (kind == 0) {
            IkBoneLeg* leg = static_cast<IkBoneLeg*>(bone);
            leg->m_step_limit = m_step_limit1c0;
            legs[i] = leg;
            leg->m_offset = m_end_offset1c4;
            leg->m_auxiliary_offset = m_toe_offset1c8;
        } else {
            bone->m_step_limit = m_step_limit1c0;
            bone->m_offset = m_end_offset1c4;
            others[i] = bone;
        }
    }

    GetNodePosition(m_chara08, skeleton->FindNodeIndex("b_C_Base"), &m_base1e0);
    for (int i = 0; i < m_foot_num_e8; ++i) {
        const int node = skeleton->FindNodeIndex(GetFootName(i));
        if (node < 0) continue;
        GetNodePosition(m_chara08, node, &m_feet1f0[i]);
        const float w = m_feet1f0[i].w;
        m_feet1f0[i].v = _mm_sub_ps(m_feet1f0[i].v, m_base1e0.v);
        m_feet1f0[i].w = w;
        float offset;
        if (m_kinds_e0[i] == 0) {
            if (GetName(i, NAME_TOE) != nullptr) {
                m_toe_offsets_f4[i] = legs[i]->m_offset;
                offset = legs[i]->m_auxiliary_offset;
            } else {
                m_end_offsets_ec[i] = legs[i]->m_offset;
                offset = legs[i]->m_offset;
            }
        } else {
            m_end_offsets_ec[i] = others[i]->m_offset;
            offset = others[i]->m_offset;
        }
        m_feet1f0[i].v = _mm_sub_ps(m_feet1f0[i].v, _mm_mul_ps(up.v, _mm_set1_ps(offset)));
    }
}

void CharaIkBody::Apply(void*) {
    Eva::Skeleton* current = m_chara08->vf166();
    if (current != nullptr && m_ik100.m_skeleton != current) {
        m_ready00 = 0;
        CreateBones();
        return;
    }
    if (m_ready00 == 0) {
        CreateBones();
        return;
    }
    if (static_cast<int>(g_141587a58.size()) <= 0) return;
    CharaIkMap* map = g_141587a58[0];
    if (map == nullptr) return;
    void* collision = map->m_world70;
    if (collision == nullptr) return;
    m_ik100.SetTargetMode(0, 0);
    m_ik100.SetTargetMode(1, 0);

    int standing[FOOT_MAX] = {0, 0, 0, 0, 0, 0};
    Eva::EmVector feet[FOOT_MAX];
    for (int i = 0; i < FOOT_MAX; ++i) feet[i] = Eva::EmMathConst::vZero;
    Eva::Skeleton* skeleton = m_chara08->vf166();
    if (skeleton == nullptr) return;

    Eva::EmVector base;
    base.v = _mm_loadu_ps(skeleton->GetNodeGlobalMatrix(skeleton->FindNodeIndex("b_C_Base")).m[3]);
    Eva::EmMatrix world = m_world20;
    Eva::EmVector up = world.Row(1);
    const unsigned int given = m_given_feet1d8;
    m_given_feet1d8 = 0;
    Normalize(&up);

    for (int i = 0; i < m_foot_num_e8; ++i) {
        const int node = skeleton->FindNodeIndex(GetFootName(i));
        if (node < 0) continue;
        const Eva::EmVector& place = skeleton->GetNodeGlobalMatrix(node).Row(3);
        const float w = place.w;
        feet[i].v = _mm_add_ps(place.v, base.v);
        feet[i].w = w;
        const float offset =
            m_kinds_e0[i] == 0 && GetName(i, NAME_TOE) != nullptr ? m_toe_offsets_f4[i] : m_end_offsets_ec[i];
        feet[i].v = _mm_sub_ps(feet[i].v, _mm_mul_ps(up.v, _mm_set1_ps(offset)));
        if (skeleton->GetNodeGlobalTransform(node).translate.y >= m_unk23c) continue;
        Eva::EmVector way;
        way.v = _mm_sub_ps(feet[i].v, base.v);
        const float height = Dot(way, up);
        if (m_use_given1dc != 0) {
            if ((given >> i) & 1) standing[i] = 1;
        } else if (height < 0.1f) {
            m_ground_frames22c[i] = 1;
            standing[i] = 1;
        } else if (m_ground_frames22c[i] > 0 && height < 0.15f) {
            --m_ground_frames22c[i];
            standing[i] = 1;
        } else {
            m_ground_frames22c[i] = 0;
        }
    }

    unsigned int mask = 0;
    if (m_move_body258 != 0) {
        mask = 0xffff;
        for (int i = 0; i < m_foot_num_e8; ++i) {
            if (standing[i] != 0) mask |= (0x10000 << i) & ~m_free_feet10;
        }
    }

    Eva::EmMatrix matrix;
    m_chara08->vf74(matrix);
    if (m_restart254 != 0) {
        m_follow210 = base;
    } else {
        // Across the ground only.
        const float distance_max = m_follow_distance220;
        const Eva::EmVector follow = m_follow210;
        Eva::EmVector from, to, way;
        from.Set(follow.x, 0.0f, follow.z, follow.w);
        to.Set(base.x, 0.0f, base.z, base.w);
        way.v = _mm_sub_ps(from.v, to.v);
        const float distance = sqrtf(Dot(way, way));
        if (distance > distance_max) {
            way.v = _mm_sub_ps(to.v, from.v);
            Normalize(&way);
            m_follow210.v = _mm_add_ps(m_follow210.v, _mm_mul_ps(_mm_set1_ps(distance - distance_max), way.v));
        }
        m_follow210.y = base.y;
    }
    if (m_restart254 != 0) m_ik100.InitializeHeights(matrix, -1.0f);

    const int mode = m_collision25c;
    const unsigned int feet_mask = (mask >> 16) | mask;
    const float height = matrix.m[3][1] + m_ik100.vf04(collision, matrix, mode, feet_mask);
    if (m_restart254 == 0) {
        // The larger the step, the faster.
        const float step = fabsf(height - m_height234);
        if (step >= 0.0001f) {
            if (step > m_size14 * 0.1f) {
                m_height234 = (m_height234 + height) * 0.5f;
            } else if (step > m_size14 * 0.04f) {
                m_height234 = height * 0.4f + m_height234 * 0.6f;
            } else if (step > m_size14 * 0.001f) {
                m_height234 = height * 0.3f + m_height234 * 0.7f;
            } else if (m_height234 > height) {
                m_height234 = height * 0.1f + m_height234 * 0.9f;
            }
        }
    } else {
        m_height234 = height;
        m_restart254 = 0;
    }
    world = matrix;
    world.m[3][1] = m_height234;
    m_ik100.vf02(collision, world, mode, feet_mask, -1.0f);

    if (m_move_body258 != 0) {
        Eva::EmVector offset = Eva::EmMathConst::vZero;
        offset.y = m_height234 - matrix.m[3][1];
        m_chara08->vf63(offset);
        if (Eva::Skeleton* moved = m_chara08->vf166()) {
            m_chara08->vf141();
            moved->CalcNodeSkinMatrices(0);
            if (Eva::SkeletonSocketManager* sockets = &moved->GetSocketManager()) {
                sockets->CalcSocketGlobalTransforms();
                sockets->CalcSocketGlobalMatrices();
            }
        }
    }
    m_unk228 = (m_unk224 + m_unk228) % m_foot_num_e8;
}

void CharaIkBody::UseCollision1E() {
    m_unk250 = 1;
    m_collision25c = 0x1e;
}

void CharaIkBody::SetFootFree(int foot, int free) {
    for (int i = 0; i < m_foot_num_e8; ++i) {
        if (m_slots1d0[i] == -1) continue;
        const int bits = 0x10001 << foot;
        if (free != 0) {
            m_free_feet10 |= bits;
        } else {
            m_free_feet10 &= ~bits;
        }
        return;
    }
}

int CharaIkBody::CreateBones() {
    if (m_chara08 == nullptr) return 0;
    Eva::Skeleton* skeleton = m_chara08->vf166();
    if (skeleton == nullptr) return 0;
    m_ik100.m_skeleton = skeleton;
    m_ik100.m_max_offset = m_max_offset1b4;
    m_foot_num_e8 = FOOT_NUM;

    m_kinds_e0[0] = 0;
    SetName(0, NAME_ROOT, "b_L_Leg1");
    SetName(0, NAME_MIDDLE, "b_L_Leg2");
    SetName(0, NAME_END, "b_L_Foot");
    if (m_has_toes24c != 0) SetName(0, NAME_TOE, "b_L_Toe");
    m_kinds_e0[1] = 0;
    SetName(1, NAME_ROOT, "b_R_Leg1");
    SetName(1, NAME_MIDDLE, "b_R_Leg2");
    SetName(1, NAME_END, "b_R_Foot");
    if (m_has_toes24c != 0) SetName(1, NAME_TOE, "b_R_Toe");

    for (int i = 0; i < m_foot_num_e8; ++i) {
        m_slots1d0[i] =
            m_ik100.AddBone(i, m_kinds_e0[i], GetName(i, NAME_ROOT), GetName(i, NAME_MIDDLE), GetName(i, NAME_END), GetName(i, NAME_TOE));
        if (m_slots1d0[i] < 0) continue;
        const int kind = m_kinds_e0[i];
        IkBone* bone = m_ik100.GetBone(m_slots1d0[i]);
        bone->SetCast(m_cast_up1b8, m_cast_down1bc);
        if (kind == 0) {
            IkBoneLeg* leg = static_cast<IkBoneLeg*>(bone);
            leg->m_step_limit = m_step_limit1c0;
            leg->m_offset = m_end_offset1c4;
            leg->m_auxiliary_offset = m_toe_offset1c8;
        } else {
            bone->m_step_limit = m_step_limit1c0;
            bone->m_offset = m_end_offset1c4;
        }
        m_feet1f0[i].v = _mm_setzero_ps();
    }
    m_height234 = m_world20.m[3][1];
    m_ready00 = 1;
    m_restart254 = 1;
    return 1;
}

void CharaIkBody::GetNodePosition(IChara* chara, int node, Eva::EmVector* out) {
    const Eva::Skeleton* skeleton = chara->vf167();
    *out = skeleton->GetNodeGlobalMatrix(node).Row(3);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
