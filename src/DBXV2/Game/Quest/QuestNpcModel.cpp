// XG::Game::Quest::QuestNpcModel
#include "Game/Quest/QuestNpcModel.h"

#include <math.h>
#include <stddef.h>
#include <string>
#include <vector>

#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/Scene.h"

// The load request's list is released through the shared out-of-line
// std::vector<int>::_Tidy (ICF sub_1400577f0).
extern template void std::vector<int>::_Tidy();

namespace XG {
namespace Game {
namespace Quest {

// Borrowed views of external services; only the accessed members are typed.
// GUESS: names.
struct QuestNpcWorldEntry {
    unsigned char m_unknown00[0x70];
    Common::CharaWorld778* m_world70;
};
extern std::vector<QuestNpcWorldEntry*> g_141587a58;

// A battle player (Mob, vtable 0x140f6c078) as the look-at search sees it.
class QuestNpcPlayer {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();
    virtual void vf26();
    virtual void vf27();
    virtual void vf28();
    virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35();
    virtual void vf36();
    virtual void vf37();
    virtual void vf38();
    virtual void vf39();
    virtual void vf40();
    virtual void vf41();
    virtual void vf42();
    virtual void vf43();
    virtual void vf44();
    virtual void vf45();
    virtual void vf46();
    virtual void vf47();
    virtual void vf48();
    virtual void vf49();
    virtual void vf50();
    virtual void vf51();
    virtual void vf52();
    virtual void vf53();
    virtual void vf54();
    virtual void vf55();
    virtual void vf56();
    virtual void vf57();
    virtual void vf58();
    virtual void vf59();
    virtual void vf60();
    virtual void vf61();
    virtual void vf62();
    virtual void vf63();
    virtual void vf64();
    virtual int IsUnavailable();  // [65] +0x208

    unsigned char m_unknown0010[0x4d8 - 0x10];  // the vfptr is padded to 16 bytes
    Common::IChara* m_body4d8;
    unsigned char m_unknown04e0[0x1a70 - 0x4e0];
    Eva::EmVector m_position1a70;
};
static_assert(offsetof(QuestNpcPlayer, m_position1a70) == 0x1a70, "player position");

struct QuestNpcBattle {
    QuestNpcPlayer* GetPlayer(int index) {
        return static_cast<unsigned int>(index) < 14 ? m_players3a58[index] : nullptr;
    }

    unsigned char m_unknown0000[0x3a58];
    QuestNpcPlayer* m_players3a58[14];
};
extern QuestNpcBattle* g_1415681c0;

struct QuestNpcMob {
    unsigned char m_unknown00[0x90];
    int m_unk90;
};
struct QuestNpcQuestSystem {
    QuestNpcMob* GetChara(int id);  // sub_14080e3d0
};
extern QuestNpcQuestSystem* g_1415681b8;

struct QuestNpcFileLoader {
    const void* GetData(int index);  // 0x140113d60
};
extern QuestNpcFileLoader* g_141568238;

int GetPlayerCount();                    // sub_140815fa0
int GetCharaId(const char* code);        // sub_140290000
int IsAvatarChara(int chara);            // sub_1402900c0
const char* sub_1402c55b0(const void* data, int chara, int kind, char* out);  // GUESS: motion file path
float sub_140278b90(float from, float to);  // nearest equivalent angle
void sub_14006cd50(int sound, int player);  // GUESS: plays a voice

static inline Common::CharaWorld778* GetWorld() {
    if (static_cast<int>(g_141587a58.size()) > 0 && g_141587a58[0]) {
        return g_141587a58[0]->m_world70;
    }
    return nullptr;
}

static inline int IsTalkMotion(int motion) { return motion == 0xb || motion == 0x18; }
static inline int IsReplyMotion(int motion) { return motion == 0x3f || motion == 0x4c; }

// The angle as the 16-bit binary angle it is stored as.
static inline float QuantizeAngle(float angle) {
    float scaled = angle * 10430.378f;
    float rounded = static_cast<float>(static_cast<int>(scaled >= 0.0f ? scaled + 0.5f : scaled - 0.49999994f));
    return static_cast<float>(static_cast<unsigned short>(static_cast<int>(rounded))) * 9.58738019e-05f;
}

static inline Eva::EmVector TransformCoord(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                                _mm_mul_ps(_mm_set1_ps(v.z), m.r[2])),
                     m.r[3]);
    return r;
}

static const Eva::EmVector kFront(0.0f, 0.0f, -1.0f, 1.0f);

static inline void ReleaseResource(Common::CharaUnk30*& resource) {
    if (resource) {
        resource->Unload();
    }
    if (resource) {
        delete resource;
        resource = nullptr;
    }
}

inline void QuestNpcModel::ChangeMotion(int kind, int id) {
    if (kind != -1 && id >= 0 && m_chara10 && (m_motion24 != id || m_motionKind20 != kind)) {
        m_motionKind20 = kind;
        m_motion24 = id;
    }
}

inline void QuestNpcModel::LoadFile(int slot, const char* path) {
    if (path && m_resource08) {
        m_resource08->SetFile(slot, path, 0x80);
    }
}

QuestNpcModel::QuestNpcModel()
    : m_resource08(nullptr), m_chara10(nullptr), m_chara18(-1), m_costume1c(-1), m_motionKind20(-1), m_motion24(-1),
      m_talkState28(0), m_idleMotion2c(-1), m_replyMotion30(-1), m_talkMotion34(-1), m_lookTarget38(-1),
      m_angle40(0.0f), m_targetAngle44(0.0f), m_turnRate48(0.1f), m_sound4c(0), m_position50(Eva::EmMathConst::vW),
      m_rotation60(Eva::EmMathConst::vW), m_owner70(nullptr), m_hasBody78(0), m_playMotion7c(1) {
    m_body3c.raw = 0xffffff;
}

inline QuestNpcModel::~QuestNpcModel() {
    if (m_chara10) {
        delete m_chara10;
        m_chara10 = nullptr;
    }
    ReleaseResource(m_resource08);
    DestroyBody();
}

void QuestNpcModel::EndTalk() {
    m_talkState28 = 3;
}

void QuestNpcModel::PlayIdleMotion() {
    if (IsTalkMotion(m_motion24) || IsReplyMotion(m_motion24)) {
        return;
    }
    ChangeMotion(0x17, m_talkMotion34);
    m_talkState28 = 0;
}

void QuestNpcModel::PlayTalkMotion() {
    if (IsTalkMotion(m_motion24) || IsReplyMotion(m_motion24)) {
        return;
    }
    ChangeMotion(0x17, m_replyMotion30);
    m_talkState28 = 0;
}

void QuestNpcModel::PlayReplyMotion() {
    if (IsTalkMotion(m_motion24) || IsReplyMotion(m_motion24)) {
        return;
    }
    ChangeMotion(0x17, m_chara18 == GetCharaId("ROK") ? 0x4e : m_replyMotion30 + 0x34);
    m_talkState28 = 2;
}

void QuestNpcModel::Draw(Eva::EmDrawContext* ctx) {
    if (m_chara10) {
        m_chara10->vf09(ctx);
    }
}

void QuestNpcModel::DrawShadow(Eva::EmDrawContext* ctx) {
    if (m_chara10) {
        Singleton<Common::Scene>::GetInstancePtr()->ApplyCharaEdgeParam(ctx, 0x1f, 0x1f, 0x1f);
        m_chara10->vf13(ctx);
    }
}

Eva::EmVector QuestNpcModel::GetPosition() {
    Eva::EmVector position;
    if (m_chara10) {
        m_chara10->vf66(position, 4);
    }
    return position;
}

void QuestNpcModel::CreateBody() {
    Eva::EmVector position = Eva::EmMathConst::vW;
    CreateBody(position);
}

int QuestNpcModel::IsLoaded() {
    if (m_resource08) {
        m_resource08->Poll();
        if (m_resource08->m_state16c != 8) {
            return 0;
        }
    }
    return 1;
}

int QuestNpcModel::IsReplying() {
    return IsReplyMotion(m_motion24);
}

int QuestNpcModel::IsTalking() {
    return IsTalkMotion(m_motion24);
}

int QuestNpcModel::Load(int chara, int costume, int mob) {
    if (m_chara18 == chara) {
        return 0;
    }
    ReleaseResource(m_resource08);
    m_resource08 = XG_NEW Common::CharaUnk30();

    Common::CharaResourceParam param(chara, costume);
    if (IsAvatarChara(chara)) {
        QuestNpcQuestSystem* quest = g_1415681b8;
        if (quest->GetChara(mob)) {
            int voice = quest->GetChara(mob)->m_unk90;
            m_resource08->m_unkc8 = voice;
        }
    }
    m_resource08->Setup(&param);

    const void* data = g_141568238->GetData(0);
    char path[0x80];
    LoadFile(0, std::string("data/chara/CMN/CMN.ean").c_str());
    if (sub_1402c55b0(data, param.m_chara00, 1, path)) {
        LoadFile(5, path);
    }
    LoadFile(0x17, std::string("data/chara/CMN/CMN.mis.ean").c_str());
    if (sub_1402c55b0(data, param.m_chara00, 3, path)) {
        LoadFile(0xa, path);
    }
    if (sub_1402c55b0(data, param.m_chara00, 4, path)) {
        LoadFile(0xb, path);
    }
    LoadFile(9, std::string("data/chara/CMN/CMN.tal.ean").c_str());
    m_chara18 = chara;
    m_costume1c = costume;
    return 1;
}

void QuestNpcModel::SetMotion(int kind, int id) {
    ChangeMotion(kind, id);
}

void QuestNpcModel::SetBodyCollision(int enable) {
    if (!m_body3c.IsValid()) {
        return;
    }
    int layer = enable ? 0xe : 0x19;
    if (Common::CharaWorld778* world = GetWorld()) {
        world->Func8870(m_body3c, layer);
    }
}

void QuestNpcModel::TurnTo(const Eva::EmVector& direction) {
    float target = QuantizeAngle(atan2f(-direction.x, -direction.z));
    m_angle40 = QuantizeAngle(m_angle40);
    m_targetAngle44 = sub_140278b90(m_angle40, target);
}

void QuestNpcModel::SetTalkMotion(int id, int reply) {
    int motion = 0xb;
    m_talkMotion34 = motion;
    if (m_chara18 == GetCharaId("ROK") && id >= 0xd && id <= 0xf) {
        m_talkMotion34 = id + 0x42;
        return;
    }
    if (id > 0) {
        motion = id;
    }
    m_talkMotion34 = motion;
    if (reply) {
        m_talkMotion34 = motion + 0xd;
    }
}

void QuestNpcModel::SetIdleMotion(int id, int reply) {
    int motion = 0;
    m_idleMotion2c = motion;
    if (m_chara18 == GetCharaId("ROK") && id >= 0xd && id <= 0xf) {
        m_idleMotion2c = 0x4e;
        return;
    }
    if (id > 0) {
        motion = id;
    }
    m_idleMotion2c = motion;
    if (reply) {
        m_idleMotion2c = motion + 0xd;
    }
}

void QuestNpcModel::SetReplyMotion(int id, int reply) {
    int motion = 4;
    m_replyMotion30 = motion;
    if (m_chara18 == GetCharaId("ROK") && id >= 0xd && id <= 0xf) {
        m_replyMotion30 = id + 0x42;
        return;
    }
    if (id > 0) {
        motion = id;
    }
    m_replyMotion30 = motion;
    if (reply) {
        m_replyMotion30 = motion + 0xd;
    }
}

void QuestNpcModel::Update(float elapsed) {
    if (!m_chara10) {
        return;
    }
    UpdateMotion(elapsed);
    UpdateLookAt();
    m_angle40 += (m_targetAngle44 - m_angle40) * m_turnRate48;

    Eva::EmMatrix rotation;
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    rotation.Row(0) = identity.Row(0);
    rotation.Row(1) = identity.Row(1);
    rotation.Row(2) = identity.Row(2);
    rotation.Row(3) = identity.Row(3);
    float s = sinf(m_angle40);
    float c = cosf(m_angle40);
    rotation.m[0][0] = c;
    rotation.m[0][1] = 0.0f;
    rotation.m[0][2] = -s;
    rotation.m[1][0] = 0.0f;
    rotation.m[1][1] = 1.0f;
    rotation.m[1][2] = 0.0f;
    rotation.m[2][0] = s;
    rotation.m[2][1] = 0.0f;
    rotation.m[2][2] = c;
    if (m_chara10) {
        m_chara10->vf60(rotation);
    }
    Eva::EmVector axis = TransformCoord(kFront, rotation);
    if (m_owner70) {
        m_owner70->SetAxis(axis);
    }
    m_chara10->vf04(elapsed, 0);
}

void QuestNpcModel::UpdateMotion(float elapsed) {
    Common::CharaAnimation* animation = m_chara10->vf104(-1);
    if (animation && (animation->m_flagsa4 & 4) && m_talkState28 != 3) {
        if (IsTalkMotion(m_motion24)) {
            ChangeMotion(0x17, m_chara18 == GetCharaId("ROK") ? 0x4e : m_motion24 + 0x34);
            m_talkState28 = 0;
            sub_14006cd50(m_sound4c, m_owner70->GetTalkPlayer());
        } else if (IsReplyMotion(m_motion24)) {
            ChangeMotion(0x17, m_idleMotion2c);
            m_talkState28 = 2;
        } else if (m_talkState28 == 0) {
            ChangeMotion(0x17, m_chara18 == GetCharaId("ROK") ? 0x4e : m_motion24 + 0x1a);
            m_talkState28 = 1;
        } else if (m_talkState28 == 2) {
            ChangeMotion(0x17, m_idleMotion2c);
            m_talkState28 = 0;
        }
    }
    if ((m_chara10->vf162() != m_motionKind20 ||
         (animation && (animation->m_motion28 != m_motion24 || (animation->m_flagsa4 & 4)))) &&
        m_playMotion7c) {
        m_chara10->vf21(m_motionKind20, m_motion24, 0.0f, 0);
    }
    if (m_chara10 && m_chara10->vf104(-1) && m_chara10->vf162() != -1) {
        m_chara10->vf02(elapsed);
        m_chara10->vf03(elapsed);
    }
}

static inline float AbsLength(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}

void QuestNpcModel::UpdateLookAt() {
    int target;
    if (m_owner70 && m_owner70->GetTalkPlayer() >= 0) {
        target = m_owner70->GetTalkPlayer();
    } else {
        QuestNpcBattle* battle = g_1415681c0;
        target = -1;
        float nearest = 10.0f;
        for (int i = 0; i < GetPlayerCount(); ++i) {
            QuestNpcPlayer* player = battle->GetPlayer(i);
            if (!player || player->IsUnavailable()) {
                continue;
            }
            Eva::EmVector position;
            if (m_chara10) {
                m_chara10->vf66(position, 0);
            }
            Eva::EmVector d = position - player->m_position1a70;
            float distance = AbsLength(sqrtf(d.x * d.x + d.y * d.y + d.z * d.z));
            if (distance < 5.0f && distance < nearest) {
                nearest = distance;
                target = i;
            }
        }
    }
    m_lookTarget38 = target;
    if (target < 0) {
        return;
    }
    QuestNpcPlayer* player = g_1415681c0->GetPlayer(target);
    if (!player || !m_chara10) {
        return;
    }
    Eva::EmVector head;
    m_chara10->vf66(head, 0x11);
    Eva::EmVector target_head;
    if (player->m_body4d8) {
        player->m_body4d8->vf66(target_head, 0x11);
    }
    Common::IChara* chara = m_chara10;
    Common::IChara* body = player->m_body4d8;
    chara->vf92(0.1f, 0.1f, 1, body, body->vf65(0x11), Eva::EmMathConst::vW);
}

void QuestNpcModel::DestroyBody() {
    Common::CharaWorld778* world = nullptr;
    if (static_cast<int>(g_141587a58.size()) > 0 && g_141587a58[0]) {
        world = g_141587a58[0]->m_world70;
        if (world) {
            world->m_monitor.Lock();
        }
    }
    if (m_hasBody78 && world && world->IsBodyValid(m_body3c)) {
        world->Func86F0(m_body3c, 1);
        world->Func8560(m_body3c, 1);
        m_body3c.raw = 0xffffff;
        m_hasBody78 = 0;
    }
    if (world) {
        world->m_monitor.Unlock();
    }
}

inline void QuestNpcModel::ApplyPosition() {
    if (m_chara10) {
        Eva::EmVector position = m_position50;
        int waist = m_chara10->vf65(0x13);
        int foot = m_chara10->vf65(0x18);
        Eva::EmVector waist_position = Eva::EmMathConst::vZero;
        Eva::EmVector foot_position = Eva::EmMathConst::vZero;
        if (foot < 0) {
            return;
        }
        m_chara10->vf67(foot_position, foot);
        if (waist >= 0) {
            m_chara10->vf67(waist_position, waist);
        }
        position.y += foot_position.y - waist_position.y + 0.06f;
        m_chara10->vf59(position);
    }
    Eva::EmVector body(m_position50.x, m_position50.y, m_position50.z, m_position50.w);
    if (m_body3c.IsValid()) {
        if (Common::CharaWorld778* world = GetWorld()) {
            world->Func8AD0(m_body3c, &body);
        }
    }
}

__forceinline void QuestNpcModel::ApplyRotation() {
    Eva::EmMatrix rotation = Eva::EmMathConst::mIdentity;
    float sx = sinf(m_rotation60.x);
    float cx = cosf(m_rotation60.x);
    float sy = sinf(m_rotation60.y);
    float cy = cosf(m_rotation60.y);
    float sz = sinf(m_rotation60.z);
    float cz = cosf(m_rotation60.z);
    rotation.m[0][0] = cz * cy;
    rotation.m[0][1] = sz * cy;
    rotation.m[0][2] = -sy;
    rotation.m[1][0] = sy * sx * cz - sz * cx;
    rotation.m[1][1] = cz * cx + sy * sx * sz;
    rotation.m[1][2] = cy * sx;
    rotation.m[2][0] = sy * cx * cz + sz * sx;
    rotation.m[2][1] = sz * sy * cx - cz * sx;
    rotation.m[2][2] = cy * cx;
    if (m_chara10) {
        m_chara10->vf60(rotation);
    }
    Eva::EmVector axis = TransformCoord(kFront, rotation);
    if (m_owner70) {
        m_owner70->SetAxis(axis);
    }
}

void QuestNpcModel::CreateChara() {
    if (m_chara10) {
        delete m_chara10;
        m_chara10 = nullptr;
    }
    m_chara10 = XG_NEW Common::Chara(m_resource08, Eva::EmMatrix(Eva::EmMathConst::mIdentity), 1, 0);
    if (m_chara10) {
        m_chara10->vf43();
        m_chara10->vf34(GetWorld());
        m_chara10->vf23();
    }
    if (m_motionKind20 == -1 && m_chara10) {
        m_motionKind20 = 5;
        m_motion24 = 0;
    }
    ChangeMotion(0x17, m_idleMotion2c);
    UpdateMotion(Common::GetFrameDelta());
    ApplyPosition();
    ApplyRotation();
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
