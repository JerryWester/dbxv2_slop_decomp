#include "Game/Lobby/LobbyCharaAction.h"

#include <math.h>
#include <stddef.h>
#include "Eva/Animation.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/AvatarDataManager.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaAnimation.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/Command.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "Game/Lobby/LobbyMoveStep.h"
#include "Game/Pe/Manager.h"

extern "C" {
const XG::Game::Battle::BacEntry* sub_140195cb0(const XG::Game::Battle::BacFile* bac);
const XG::Game::Battle::BacTypeList* sub_1400bdfe0(const XG::Game::Battle::BacFile* bac,
                                                   const XG::Game::Battle::BacEntry* entry, int type);
const void* sub_140195cf0(const XG::Game::Battle::BacTypeList* list, const XG::Game::Battle::BacFile* bac);
int sub_1400bdc10(int previous, int current, const XG::Game::Battle::BacItemHeader* item, int end);
int sub_14001fa10(const XG::Game::Battle::BacItemHeader* item);  // folded, returns 1
void sub_1402a02a0(void* object, int kind, int enable);
}

int sub_140290000(const char* code);  // character code to id

// How the animation of an item starts at this frame.
XG::Game::Common::CharaAnimation::PlayParameter sub_140480490(const XG::Game::Battle::BacType00Animation* item,
                                                              XG::Game::Lobby::ILobbyChara* chara, int frame);

// GUESS: name and members. What a ray meets on the map; a collector of the physics library.
struct MapRayHit {
    struct Side {
        Side() : m_body(0xffffff), m_key(0xffff), m_unk08(-1), m_surface0c(0), m_unk10(-1), m_unk18(nullptr) {}

        unsigned int m_body;
        unsigned short m_key;
        int m_unk08;
        int m_surface0c;
        int m_unk10;
        void* m_unk18;
    };

    MapRayHit() : m_fraction(3.40282e+38f), m_unk68(nullptr) {
        m_position.v = _mm_setzero_ps();
        m_normal.v = _mm_setzero_ps();
    }

    XG::Eva::EmVector m_position;  // +0x00
    XG::Eva::EmVector m_normal;    // +0x10
    float m_fraction;              // +0x20
    Side m_sides[2];               // +0x28
    void* m_unk68;                 // +0x68
};
static_assert(sizeof(MapRayHit) == 0x70, "MapRayHit size");

// Shoots a ray at the map and returns whether it met something.
int sub_140144870(XG::Game::Common::CharaWorld778* world, const XG::Eva::EmVector* from, const XG::Eva::EmVector* to,
                  int filter, XG::Eva::EmVector* position, XG::Eva::EmVector* normal, MapRayHit* hit);

// GUESS: name. The bones that take the place of others.
struct LobbyBoneSwap {
    int m_from;
    int m_to;
};
extern const LobbyBoneSwap g_lobbyBoneSwaps_14109d980[6];

extern int g_lobbyBacBaseIds_14158b588[XG::Game::Lobby::LobbyCharaAction::BAC_NUM];
extern const XG::Game::Battle::BacEntry g_emptyBacEntry_14109d970;

namespace XG {
namespace Game {
namespace Lobby {

using namespace Battle;

namespace {

// Whether the file has an entry with this index that is in use.
inline int HasEntry(const BacFile* bac, int index) {
    if (index < 0 || index >= bac->m_entryCount08) {
        return 0;
    }
    const BacEntry* entries = sub_140195cb0(bac);
    if (entries == nullptr) {
        return 0;
    }
    return ~(entries[index].m_flags00 >> 31) & 1;
}

// BAC type 0x10, an effect of the whole screen.
struct BacType10PostEffect {
    BacItemHeader m_hdr;
    int m_effectId08;
    unsigned short m_bone0c;
    unsigned short m_flags0e;  // 1 = for every character, 2 = stop, 8 = in every repetition
    unsigned int m_unk10;
    float m_posX14;
    float m_posY18;
    float m_posZ1c;
};
static_assert(sizeof(BacType10PostEffect) == 0x20, "BacType10PostEffect size");

// What IChara::vf48 takes.
struct PartPhysicsParam {
    PartPhysicsParam() {}

    int m_unk00;
    float m_unk04;
    float m_unk08;
    float m_unk0c;
    int m_flag10;
};

inline void SwapBone(int& bone) {
    for (int i = 0; i < sizeof(g_lobbyBoneSwaps_14109d980) / sizeof(g_lobbyBoneSwaps_14109d980[0]); ++i) {
        if (bone == g_lobbyBoneSwaps_14109d980[i].m_from) {
            bone = g_lobbyBoneSwaps_14109d980[i].m_to;
            break;
        }
    }
}

inline float ToFrames(int frame) {
    return static_cast<float>(frame >> 16) +
           static_cast<float>(static_cast<unsigned short>(frame)) * (1.0f / 65536.0f);
}

inline __m128 TurnVector(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(m.r[0], _mm_shuffle_ps(v.v, v.v, 0x00)),
                                 _mm_mul_ps(m.r[1], _mm_set1_ps(v.y))),
                      _mm_mul_ps(m.r[2], _mm_set1_ps(v.z)));
}

inline Eva::EmVector Turn(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, TurnVector(v, m));
    return r;
}

inline Eva::EmVector AddTo(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r = a;
    r.v = _mm_add_ps(r.v, b.v);
    return r;
}

inline float Normalize(Eva::EmVector& v) {
    const float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
    return length;
}

inline __m128 MultiplyRow(const float* row, const Eva::EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(m.r[0], _mm_set1_ps(row[0])), _mm_mul_ps(m.r[1], _mm_set1_ps(row[1]))),
                      _mm_add_ps(_mm_mul_ps(m.r[2], _mm_set1_ps(row[2])), _mm_mul_ps(m.r[3], _mm_set1_ps(row[3]))));
}

// Turns by roll, then pitch, then yaw.
__forceinline void SetYawPitchRoll(Eva::EmMatrix* out, float pitch, float yaw, float roll) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    out->Row(0) = identity.Row(0);
    out->Row(1) = identity.Row(1);
    out->Row(2) = identity.Row(2);
    out->Row(3) = identity.Row(3);
    float sp = sinf(pitch);
    float cp = cosf(pitch);
    float sy = sinf(yaw);
    float cy = cosf(yaw);
    float sr = sinf(roll);
    float cr = cosf(roll);
    out->m[0][0] = sy * sp * sr + cr * cy;
    out->m[0][1] = sr * cp;
    out->m[0][2] = sr * sp * cy - cr * sy;
    out->m[1][0] = cr * sp * sy - sr * cy;
    out->m[1][1] = cr * cp;
    out->m[1][2] = cy * sp * cr + sr * sy;
    out->m[2][0] = sy * cp;
    out->m[2][1] = -sp;
    out->m[2][2] = cy * cp;
}

// Turns about x, then y, then z.
inline Eva::EmMatrix MakeRotation(float x, float y, float z) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    const float sx = sinf(x);
    const float cx = cosf(x);
    const float sy = sinf(y);
    const float cy = cosf(y);
    const float sz = sinf(z);
    const float cz = cosf(z);
    Eva::EmVector row0 = identity.Row(0);
    row0.x = cz * cy;
    row0.y = sz * cy;
    row0.z = -sy;
    Eva::EmVector row1 = identity.Row(1);
    row1.x = sy * sx * cz - sz * cx;
    row1.y = cz * cx + sy * sx * sz;
    row1.z = cy * sx;
    Eva::EmVector row2 = identity.Row(2);
    row2.x = sy * cx * cz + sz * sx;
    row2.y = sz * sy * cx - cz * sx;
    row2.z = cy * cx;
    Eva::EmMatrix out;
    out.r[0] = row0.v;
    out.r[1] = row1.v;
    out.r[2] = row2.v;
    out.r[3] = identity.r[3];
    return out;
}

}  // namespace

inline int LobbyCharaAction::CheckCondition(int previous, int current, const BacItemHeader* item, int end) {
    if ((item->m_condFlags06 & BAC_COND_SELF_FLAGB0_SET) != 0) {
        if (m_chara->sub_14001fa10() != 0) {
            return sub_1400bdc10(previous, current, item, end);
        }
    } else if ((item->m_condFlags06 & BAC_COND_SELF_FLAGB0_CLEAR) == 0 || m_chara->sub_14001fa10() == 0) {
        return sub_1400bdc10(previous, current, item, end);
    }
    return BAC_TRIGGER_INACTIVE;
}

void ILobbyChara::GetRotation(Eva::EmMatrix* out) const {
    SetYawPitchRoll(out, m_angle918, m_yaw910, m_roll920);
}

inline int LobbyCharaAction::GetAnimationFrame() const {
    int frame = m_frame64;
    if (frame == -1) {
        return m_startFrame88;
    }
    const BacType00Animation* animation = m_animation70;
    if (animation != nullptr) {
        frame -= animation->m_hdr.m_startTime00 << 16;
        if (animation != m_firstAnimation78) {
            frame += animation->m_frameStart10 << 16;
        }
    }
    return frame;
}

void LobbyCharaAction::sub_1404914e0() {
    m_frame64 = m_endFrame8c;
    m_previousFrame60 = -1;
    sub_140492ff0();
    m_previousFrame60 = m_endFrame8c;
    Common::IChara* body = m_chara->m_unk5a8;
    if (body == nullptr) {
        return;
    }
    Common::CharaAnimation* animation = body->vf104(-1);
    if (animation == nullptr) {
        return;
    }
    int frame = GetAnimationFrame();
    animation->SetFrame(static_cast<float>(frame >> 16) +
                        static_cast<float>(static_cast<unsigned short>(frame)) * (1.0f / 65536.0f));
}

int LobbyCharaAction::sub_140491590() {
    Common::IChara* body = m_chara->m_unk5a8;
    if (body != nullptr) {
        Common::CharaAnimation* animation = body->vf104(-1);
        if (animation != nullptr) {
            if (m_animation70 != nullptr && m_lastAnimation80 != m_animation70) {
                return 0;
            }
            return (animation->m_flagsa4 >> 2) & 1;
        }
    }
    return 1;
}

int LobbyCharaAction::IsFinished() {
    return m_lastAnimation80 == m_animation70;
}

int LobbyCharaAction::IsRepeating() {
    return m_loopCount98 > 0;
}

int LobbyCharaAction::sub_140491630(int id) {
    for (int i = BAC_NUM - 1; i >= 0; --i) {
        const BacFile* bac = m_bacs10[i];
        if (bac != nullptr) {
            if (HasEntry(bac, id - g_lobbyBacBaseIds_14158b588[i]) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

void LobbyCharaAction::sub_1404916b0(int arg) {
    int saved = m_frame64;
    int frame = saved;
    if (saved == -1) {
        frame = m_startFrame88;
    }
    m_frame64 = frame + arg;
    Move();
    m_frame64 = saved;
}

inline const BacEntry* LobbyCharaAction::FindEntry(int id, const BacFile** out) const {
    if (m_ownBac38 != nullptr) {
        if (HasEntry(m_ownBac38, id - m_ownBacBase40) != 0) {
            if (out != nullptr) {
                *out = m_ownBac38;
            }
            const BacEntry* entries = sub_140195cb0(m_ownBac38);
            if (entries != nullptr) {
                return &entries[id - m_ownBacBase40];
            }
        }
    }
    for (int i = BAC_NUM - 1; i >= 0; --i) {
        const BacFile* bac = m_bacs10[i];
        if (bac != nullptr) {
            int index = id - g_lobbyBacBaseIds_14158b588[i];
            if (HasEntry(bac, index) != 0) {
                if (out != nullptr) {
                    *out = bac;
                }
                const BacEntry* entries = sub_140195cb0(bac);
                if (entries != nullptr) {
                    return &entries[index];
                }
            }
        }
    }
    if (out != nullptr) {
        *out = m_bacs10[0];
    }
    return sub_140195cb0(m_bacs10[0]);
}

inline const BacType00Animation* LobbyCharaAction::FindFirstAnimation() const {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_ANIMATION);
    if (list == nullptr) {
        return nullptr;
    }
    const BacType00Animation* item = static_cast<const BacType00Animation*>(sub_140195cf0(list, m_bac48));
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        if (m_chara->m_unk5a8->vf105(item->m_eanType08) != 0) {
            return item;
        }
    }
    return nullptr;
}

inline const BacType00Animation* LobbyCharaAction::FindLastAnimation() const {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_ANIMATION);
    if (list == nullptr) {
        return nullptr;
    }
    const BacType00Animation* items = static_cast<const BacType00Animation*>(sub_140195cf0(list, m_bac48));
    for (int i = list->m_count02 - 1; i >= 0; --i) {
        const BacType00Animation* item = &items[i];
        if (m_chara->m_unk5a8->vf105(item->m_eanType08) != 0) {
            return item;
        }
    }
    return nullptr;
}

inline int LobbyCharaAction::GetStartFrame() const {
    if (m_firstAnimation78 != nullptr) {
        return m_firstAnimation78->m_frameStart10 << 16;
    }
    return 0;
}

inline int LobbyCharaAction::GetEndFrame() const {
    if (m_lastAnimation80 != nullptr) {
        int end = m_lastAnimation80->m_frameEnd12;
        if (end < 0) {
            Common::CharaAnimation* animation = m_chara->m_unk5a8->vf104(m_lastAnimation80->m_eanType08);
            if (animation != nullptr && animation->m_current != nullptr) {
                end = animation->m_current->GetAnimationFrameNum(m_lastAnimation80->m_eanIndex0a) - 1;
            }
        }
        int frame = static_cast<unsigned short>(m_lastAnimation80->m_hdr.m_startTime00) + end;
        if (m_lastAnimation80 != m_firstAnimation78) {
            frame -= static_cast<unsigned short>(m_lastAnimation80->m_frameStart10);
        }
        return static_cast<short>(frame) << 16;
    }
    return 0;
}

void LobbyCharaAction::Start(int id) {
    const BacFile* ownBac = m_ownBac38;
    int ownBacBase = m_ownBacBase40;
    m_previousId54 = m_id;
    Reset();
    m_ownBac38 = ownBac;
    m_ownBacBase40 = ownBacBase;
    m_id = id;
    m_entry58 = FindEntry(id, &m_bac48);
    m_firstAnimation78 = FindFirstAnimation();
    m_lastAnimation80 = FindLastAnimation();
    int start = GetStartFrame();
    m_frame64 = start;
    m_startFrame88 = start;
    m_endFrame8c = GetEndFrame();
}

void LobbyCharaAction::UpdateRepeat() {
    Common::IChara* body = m_chara->m_unk5a8;
    if (body == nullptr) {
        return;
    }
    Common::CharaAnimation* animation = body->vf104(-1);
    if (animation == nullptr) {
        return;
    }
    m_flags08 &= ~FLAG_REPEAT;
    int count = animation->m_loopCount80;
    if (m_loopCount98 == count) {
        return;
    }
    m_loopCount98 = count;
    if (count < 1) {
        return;
    }
    m_flags08 |= FLAG_REPEAT;
    if (m_fixedRepeatStartb0 != -1) {
        m_repeatStarta0 = m_fixedRepeatStartb0;
        m_repeatEnda4 = m_fixedRepeatEndb4;
    } else {
        m_repeatStarta0 = static_cast<int>(animation->m_play.loop_start * 65536.0f);
        m_repeatEnda4 = static_cast<int>(animation->m_play.loop_end * 65536.0f);
    }
    const BacType00Animation* current = m_animation70;
    if (current != nullptr) {
        int start = current->m_hdr.m_startTime00 << 16;
        if (current != m_firstAnimation78) {
            if (current == m_lastAnimation80) {
                start -= current->m_frameStart10 << 16;
            } else {
                start -= static_cast<short>(m_animationStart68) << 16;
            }
        }
        m_repeatStarta0 += start;
        m_repeatEnda4 += start;
    }
}

const BacType00Animation* LobbyCharaAction::FindAnimation(int previous, int current) {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_ANIMATION);
    if (list == nullptr) {
        return nullptr;
    }
    const BacType00Animation* item = static_cast<const BacType00Animation*>(sub_140195cf0(list, m_bac48));
    const BacType00Animation* found = nullptr;
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        int trigger = CheckCondition(previous, current, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_ENTER || trigger == BAC_TRIGGER_ENTER_AND_EXIT) {
            if (m_chara->m_unk5a8->vf105(item->m_eanType08) != 0) {
                found = item;
            }
        }
    }
    return found;
}

float LobbyCharaAction::GetTimeScale(int previous, int current) {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_TIMESCALE);
    if (list == nullptr) {
        return 1.0f;
    }
    const BacType04TimeScale* item = static_cast<const BacType04TimeScale*>(sub_140195cf0(list, m_bac48));
    float scale = 1.0f;
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        int trigger = CheckCondition(previous, current, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        if (static_cast<unsigned int>(trigger) <= BAC_TRIGGER_STAY) {
            scale = item->m_timeScale08;
        } else {
            scale = 1.0f;
        }
    }
    return scale;
}

void LobbyCharaAction::Clear() {
    for (int i = 0; i < BAC_NUM; ++i) {
        m_bacs10[i] = nullptr;
    }
    g_lobbyBacBaseIds_14158b588[0] = 0;
    g_lobbyBacBaseIds_14158b588[1] = 0;
    g_lobbyBacBaseIds_14158b588[3] = 0;
    g_lobbyBacBaseIds_14158b588[4] = 0;
    g_lobbyBacBaseIds_14158b588[2] = 1100;
    Reset();
}

void LobbyCharaAction::Reset() {
    if (m_chara != nullptr && m_bac48 != nullptr && m_entry58 != nullptr) {
        Common::IChara* body = m_chara->m_unk5a8;
        if (body != nullptr) {
            const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_PART_INVISIBILITY);
            if (list != nullptr) {
                const BacType0DPartInvisibility* items =
                    static_cast<const BacType0DPartInvisibility*>(sub_140195cf0(list, m_bac48));
                if (items != nullptr) {
                    int count = list->m_count02;
                    for (int i = 0; i < count; ++i) {
                        if (items[i].m_visMode0a == 0) {
                            body->vf111(items[i].m_partId08, 0);
                        }
                    }
                }
            }
        }
    }
    m_flags08 = 0;
    m_entry58 = &g_emptyBacEntry_14109d970;
    m_ownBac38 = nullptr;
    m_ownBacBase40 = 0;
    m_bac48 = nullptr;
    m_id = -1;
    m_previousFrame60 = -1;
    m_frame64 = -1;
    m_animationStart68 = -1;
    m_animation70 = nullptr;
    m_firstAnimation78 = nullptr;
    m_lastAnimation80 = nullptr;
    m_startFrame88 = 0;
    m_endFrame8c = 0;
    m_speed90 = 1.0f;
    m_riseHoldTime94 = 0.3f;
    m_loopCount98 = -1;
    m_unk9c = -1;
    m_repeatStarta0 = -1;
    m_repeatEnda4 = -1;
    m_repeatStepsa8 = 0;
    m_unkac = 0;
    m_fixedRepeatStartb0 = -1;
    m_fixedRepeatEndb4 = -1;
    m_cancelRangesb8.clear();
    m_cancelRangesd0.clear();
    m_unke8 = 0;
    m_unkec = -1;
}

int LobbyCharaAction::Update(float elapsed) {
    Common::IChara* body = m_chara->m_unk5a8;
    if (body == nullptr) {
        return 0;
    }
    int isFirst = 0;
    m_previousFrame60 = m_frame64;
    if (m_frame64 == -1) {
        m_frame64 = m_startFrame88;
        isFirst = 1;
    }
    Common::CharaAnimation* animation = body->vf104(-1);
    if (animation != nullptr) {
        if ((animation->m_flagsa4 & Common::CharaAnimation::FLAG_FINISHED) != 0) {
            m_frame64 += static_cast<int>(static_cast<long long>(elapsed * 3932160.0f));
        } else if (m_animation70 != nullptr) {
            const BacType00Animation* current = m_animation70;
            m_frame64 = current->m_hdr.m_startTime00 << 16;
            m_frame64 -= Common::Fixed16(-animation->m_frame78);
            if (current != m_firstAnimation78) {
                m_frame64 -= current->m_frameStart10 << 16;
            }
        } else {
            m_frame64 = Common::Fixed16(animation->m_frame78);
        }
    }
    return isFirst;
}

void LobbyCharaAction::RunStep(void (LobbyCharaAction::*step)()) {
    if (step == nullptr) {
        return;
    }
    (this->*step)();
    bool isRepeat = (m_flags08 & FLAG_REPEAT) != 0;
    if (isRepeat && m_repeatStepsa8 != 0) {
        m_flags08 &= ~FLAG_REPEAT;
        Common::Fixed16 saved = m_previousFrame60;
        m_previousFrame60 = m_repeatStarta0.m_raw - 1;
        (this->*step)();
        m_flags08 |= FLAG_REPEAT;
        m_previousFrame60 = saved;
    }
}

void LobbyCharaAction::CheckAura() {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_AURA_EFFECT);
    if (list == nullptr) {
        return;
    }
    const BacType13AuraEffect* item = static_cast<const BacType13AuraEffect*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
    }
}

void LobbyCharaAction::CheckCamera() {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_CAMERA);
    if (list == nullptr) {
        return;
    }
    int frame = GetFrame();
    const BacType0ACamera* item = static_cast<const BacType0ACamera*>(sub_140195cf0(list, m_bac48));
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
    }
}

void LobbyCharaAction::CollectCancelRanges() {
    m_cancelRangesb8.clear();
    m_cancelRangesd0.clear();
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_BCM_CALLBACK);
    if (list == nullptr) {
        return;
    }
    const BacType07BcmCallback* item = static_cast<const BacType07BcmCallback*>(sub_140195cf0(list, m_bac48));
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        if (item->m_hdr.m_duration02 == 0 || ::sub_14001fa10(&item->m_hdr) == 0) {
            continue;
        }
        int start = static_cast<unsigned short>(item->m_hdr.m_startTime00);
        int end = start + static_cast<unsigned short>(item->m_hdr.m_duration02);
        unsigned int flags = item->m_cancelFlags08;
        if ((flags & BAC_CANCEL_BIT_01) != 0) {
            CancelRange range = {start, end};
            m_cancelRangesb8.push_back(range);
        }
        if ((flags & BAC_CANCEL_BIT_13) != 0) {
            CancelRange range = {start, end};
            m_cancelRangesd0.push_back(range);
        }
    }
}

void LobbyCharaAction::sub_140492340() {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_EFFECT);
    if (list == nullptr) {
        return;
    }
    const BacType08Effect* item = static_cast<const BacType08Effect*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        int trigger = CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        ILobbyChara* chara = m_chara;
        Common::IChara* body = chara->m_unk5a8;
        if (trigger != BAC_TRIGGER_ENTER && trigger != BAC_TRIGGER_ENTER_AND_EXIT) {
            continue;
        }
        if (m_loopCount98 > 0 && (item->m_flags2c & 8) == 0) {
            continue;
        }
        Vfx::Manager* vfx = Vfx::Manager::GetInstancePtr();
        MobVfxParam param;
        int bone = item->m_bone0a;
        if (body->vf33() != 0) {
            SwapBone(bone);
            if (body->vf33() != 1 && (bone == 13 || bone == 14)) {
                continue;
            }
        }
        {
            Eva::EmMatrix place;
            body->vf72(place, bone);
            Eva::EmVector offset;
            offset.v = _mm_setr_ps(item->m_posX14, item->m_posY18, item->m_posZ1c, 1.0f);
            param.m_pos10 = AddTo(place.Row(3), Turn(offset, place));
        }
        param.m_effectId00 = item->m_effectId10;
        param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(chara->m_vfxOwner5c8);

        Eva::EmVector direction;
        direction.v = _mm_setr_ps(0.0f, 0.0f, -1.0f, 1.0f);
        param.m_dir20.v = direction.v;
        Eva::EmMatrix world;
        SetYawPitchRoll(&world, chara->m_angle918, chara->m_yaw910, chara->m_roll920);
        const Eva::EmMatrix rotation = MakeRotation(item->m_rotX20, item->m_rotY24, item->m_rotZ28);
        Eva::EmMatrix turned;
        turned.r[0] = MultiplyRow(world.m[0], rotation);
        turned.r[1] = MultiplyRow(world.m[1], rotation);
        turned.r[2] = MultiplyRow(world.m[2], rotation);
        param.m_dir20.v = TurnVector(direction, turned);
        if ((item->m_flags2c & 2) != 0) {
            param.m_dir20.y += chara->m_unk9bc;
            Normalize(param.m_dir20);
        }

        // One of the common effects looks different for this character.
        if (item->m_bank08 == 0xa && item->m_effectId10 == 0xa) {
            const LobbyCharaEntry* entry = Common::AvatarDataManager::GetInstancePtr()->FindEntry(0);
            int id = entry != nullptr ? entry->m_block00.m_unknown00[0] : -1;
            static int s_mam = sub_140290000("MAM");
            if (id == s_mam) {
                param.m_effectId00 = 0xb;
            }
        }

        // Effect 0 depends on the ground below.
        if (param.m_effectId00 == 0) {
            int kind = chara->sub_140488220();
            if (kind >= 0) {
                MapRayHit hit;
                CMapAdaptor* maps = CMapAdaptor::s_instance;
                if (maps != nullptr) {
                    LobbyMapView* map = maps->sub_1403b2c30();
                    if (map != nullptr && map->m_world70 != nullptr) {
                        Common::CharaWorld778* physics = map->m_world70;
                        Eva::EmVector to;
                        to.v = _mm_sub_ps(param.m_pos10.v, _mm_mul_ps(_mm_set1_ps(2.0f), Eva::EmMathConst::vY.v));
                        Eva::EmVector from;
                        from.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(2.0f), Eva::EmMathConst::vY.v), param.m_pos10.v);
                        Eva::EmVector position;
                        Eva::EmVector normal;
                        if (sub_140144870(physics, &from, &to, 0x1b, &position, &normal, &hit) != 0) {
                            param.m_value50 = 1;
                            param.m_value5c = hit.m_sides[1].m_surface0c;
                            param.m_value60 = kind;
                        }
                    }
                }
            }
        }

        if (param.m_effectId00 == 300) {
            if (m_chara->m_unk39c == 0 || m_chara->m_unk39c == 2) {
                m_chara->sub_14048b1d0(reinterpret_cast<const LobbyCharaUnkb30&>(param), item->m_bank08,
                                       item->m_skillId0c, item->m_flags2c);
            }
        } else {
            vfx->Play(&param, item->m_bank08, item->m_skillId0c, item->m_flags2c, -1, -1);
        }
    }
}

void LobbyCharaAction::MoveEyes() {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_EYE_MOVEMENT);
    if (list == nullptr) {
        return;
    }
    const BacType15EyeMovement* item = static_cast<const BacType15EyeMovement*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        int trigger = CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_INACTIVE || m_loopCount98 > 0) {
            continue;
        }
        if (trigger == BAC_TRIGGER_ENTER || trigger == BAC_TRIGGER_ENTER_AND_EXIT) {
            m_chara->sub_140489a70(item->m_faceType08, item->m_arg0c, item->m_arg0e, item->m_arg10, item->m_arg14);
        }
    }
}

void LobbyCharaAction::SetCollisionFlags() {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_TARGET_COL_FLAGS);
    if (list == nullptr) {
        return;
    }
    const BacType0CTargetColFlags* item = static_cast<const BacType0CTargetColFlags*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    LobbyCharaUnk600::Item* target = nullptr;
    LobbyCharaUnk600* owner = m_chara->m_unk600;
    if (owner != nullptr && owner->m_unk08 != nullptr) {
        target = *owner->m_unk08;
    }
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        int trigger = CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        if (static_cast<unsigned int>(trigger) <= BAC_TRIGGER_STAY) {
            if ((item->m_flags08 & 1) != 0) m_chara->m_flags3b4 |= 8;
            if ((item->m_flags08 & 2) != 0) m_chara->m_flags3b4 |= 4;
            if (target != nullptr) {
                if ((item->m_flags08 & 4) != 0) sub_1402a02a0(target, 0, 1);
                if ((item->m_flags08 & 8) != 0) sub_1402a02a0(target, 1, 1);
            }
        } else {
            if ((item->m_flags08 & 1) != 0) m_chara->m_flags3b4 &= ~8u;
            if ((item->m_flags08 & 2) != 0) m_chara->m_flags3b4 &= ~4u;
            if (target != nullptr) {
                if ((item->m_flags08 & 4) != 0) sub_1402a02a0(target, 0, 0);
                if ((item->m_flags08 & 8) != 0) sub_1402a02a0(target, 1, 0);
            }
        }
    }
}

void LobbyCharaAction::sub_140492ff0() {
    m_flags08 &= ~FLAG_CHANGED;
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_ANIMATION);
    if (list == nullptr) {
        return;
    }
    Common::IChara* body = m_chara->m_unk5a8;
    if (body == nullptr) {
        return;
    }
    const BacType00Animation* item = static_cast<const BacType00Animation*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        int trigger = CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        int isWhole = body->vf105(item->m_eanType08);
        if (isWhole == 0 && item->m_eanType08 != 9) {
            // A layer above the animation of the body.
            if (trigger != BAC_TRIGGER_ENTER) {
                if (trigger == BAC_TRIGGER_EXIT || trigger == BAC_TRIGGER_ENTER_AND_EXIT) {
                    Common::CharaAnimation::PlayParameter play;
                    play.blend_rate = 0.2f;
                    sub_140480420(&play.blend, &play.blend_rate);
                    body->vf20(item->m_eanType08, play, 0);
                    m_flags08 |= FLAG_CHANGED;
                }
            } else if ((item->m_flags0c & 0x10000) != 0) {
                body->vf22(item->m_eanType08);
            } else {
                body->vf20(item->m_eanType08, sub_140480490(item, m_chara, frame), 0);
                m_flags08 |= FLAG_CHANGED;
            }
        } else if ((trigger == BAC_TRIGGER_ENTER || trigger == BAC_TRIGGER_ENTER_AND_EXIT) && m_loopCount98 <= 0) {
            Common::CharaAnimation::PlayParameter play = sub_140480490(item, m_chara, frame);
            play.flags |= m_unke8;
            if (isWhole != 0) {
                if ((m_chara->m_flags3b4 & LOBBY_CHARA_AIRBORNE) != 0 && (play.flags & 7) != 0) {
                    play.flags |= 2;
                }
                play.flags |= 0x20;
            }
            body->vf20(item->m_eanType08, play, 0);
            m_flags08 |= FLAG_CHANGED;
            if (isWhole != 0) {
                m_animationStart68 = static_cast<unsigned short>(item->m_hdr.m_startTime00);
                m_animation70 = item;
            }
        }
    }
}

void LobbyCharaAction::ApplyTimeScale() {
    Common::IChara* body = m_chara->m_unk5a8;
    if (body != nullptr) {
        body->vf83(GetTimeScale(m_previousFrame60, GetFrame()));
    }
}

void LobbyCharaAction::Move() {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_MOVEMENT);
    if (list == nullptr) {
        return;
    }
    if ((m_chara->m_flags3b4 & (LOBBY_CHARA_ON_RIDE | LOBBY_CHARA_SCRIPT)) != 0) {
        return;
    }
    const LobbyMoveStep* item = static_cast<const LobbyMoveStep*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        int trigger = CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        if ((item->m_flags08 & 0xf) == 8 && trigger != BAC_TRIGGER_ENTER) {
            continue;
        }
        unsigned int start = item->m_hdr.m_startTime00 << 16;
        unsigned int end = start + (item->m_hdr.m_duration02 << 16);
        if (start < static_cast<unsigned int>(m_startFrame88)) {
            start = m_startFrame88;
        }
        LobbyMoveStep movement(*item);
        float time = Common::Fixed16(static_cast<int>(frame - start)).ToSeconds();
        if (m_loopCount98 > 0) {
            unsigned int repeatEnd = m_repeatEnda4;
            unsigned int repeatStart = m_repeatStarta0;
            if (repeatEnd <= end && repeatStart >= start) {
                int count = (m_flags08 & FLAG_REPEAT) != 0 ? m_loopCount98 - 1 : m_loopCount98;
                if (count > 0) {
                    unsigned int last = end < repeatEnd ? end : repeatEnd;
                    unsigned int first = start > repeatStart ? start : repeatStart;
                    time += Common::Fixed16(static_cast<int>(last - first)).ToSeconds() * static_cast<float>(count);
                }
            }
        }
        float frames = time * 60.0f;
        movement.m_velX0c += frames * movement.m_accelX18;
        movement.m_velY10 += frames * movement.m_accelY1c;
        movement.m_velZ14 += frames * movement.m_accelZ20;
        movement.m_accelX18 = 0.0f;
        movement.m_accelY1c = 0.0f;
        movement.m_accelZ20 = 0.0f;
        m_chara->sub_14048a490(&movement, Common::GetFrameDelta());
    }
}

void LobbyCharaAction::SetStatusFlags() {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_MOB_STATUS_FLAGS);
    if (list == nullptr) {
        return;
    }
    const BacType0EMobStatusFlags* item = static_cast<const BacType0EMobStatusFlags*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        int trigger = CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        if (static_cast<unsigned int>(trigger) <= BAC_TRIGGER_STAY) {
            if ((item->m_flags08 & 1) != 0) m_chara->m_flags3b4 |= 0x100;
            if ((item->m_flags08 & 2) != 0) m_chara->m_flags3b4 |= 0x200;
            if ((item->m_flags08 & 4) != 0) m_chara->m_flags3b4 |= 0x400;
            if ((item->m_flags08 & 8) != 0) m_chara->m_flags3b4 |= 0x800;
            if ((item->m_flags08 & 0x10) != 0) m_chara->m_flags3b4 |= 0x1000;
        } else {
            if ((item->m_flags08 & 1) != 0) m_chara->m_flags3b4 &= ~0x100u;
            if ((item->m_flags08 & 2) != 0) m_chara->m_flags3b4 &= ~0x200u;
            if ((item->m_flags08 & 4) != 0) m_chara->m_flags3b4 &= ~0x400u;
            if ((item->m_flags08 & 8) != 0) m_chara->m_flags3b4 &= ~0x800u;
            if ((item->m_flags08 & 0x10) != 0) m_chara->m_flags3b4 &= ~0x1000u;
        }
    }
}

void LobbyCharaAction::ShowParts() {
    if (m_bac48 == nullptr || m_entry58 == nullptr) {
        return;
    }
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_PART_INVISIBILITY);
    if (list == nullptr) {
        return;
    }
    const BacType0DPartInvisibility* items =
        static_cast<const BacType0DPartInvisibility*>(sub_140195cf0(list, m_bac48));
    if (items == nullptr) {
        return;
    }
    int frame = GetFrame();
    int count = list->m_count02;
    for (int i = 0; i < count; ++i) {
        const BacType0DPartInvisibility* item = &items[i];
        if (CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c) != BAC_TRIGGER_ENTER) {
            continue;
        }
        Common::IChara* body = m_chara->m_unk5a8;
        if (body != nullptr) {
            int bit = 1 << static_cast<unsigned char>(item->m_visMode0a);
            if ((bit & 2) != 0) {
                body->vf111(item->m_partId08, 0);
            } else if ((bit & 1) != 0) {
                body->vf111(item->m_partId08, 1);
            }
        }
    }
}

void LobbyCharaAction::sub_1404938a0() {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_POST_EFFECT);
    if (list == nullptr) {
        return;
    }
    const BacType10PostEffect* items = static_cast<const BacType10PostEffect*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    for (int i = 0; i < list->m_count02; ++i) {
        const BacType10PostEffect* item = &items[i];
        int trigger = CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
        if (trigger != BAC_TRIGGER_ENTER && trigger != BAC_TRIGGER_ENTER_AND_EXIT) {
            continue;
        }
        if (m_loopCount98 > 0 && (item->m_flags0e & 8) == 0) {
            continue;
        }
        ILobbyChara* chara = m_chara;
        if ((item->m_flags0e & 1) == 0 && chara->m_unk39c != 0) {
            continue;
        }
        Pe::Manager* manager = Pe::Manager::GetInstancePtr();
        int bone = item->m_bone0c;
        Eva::EmVector position;
        position.x = item->m_posX14;
        position.y = item->m_posY18;
        position.z = item->m_posZ1c;
        position.w = 1.0f;
        if (chara->m_unk9c4 != 0) {
            SwapBone(bone);
        }
        Vfx::IVfxOwner* owner = reinterpret_cast<Vfx::IVfxOwner*>(chara->m_vfxOwner5c8);
        if ((item->m_flags0e & 2) != 0) {
            manager->Stop(owner);
        } else {
            Pe::EffectParam param;
            param.id = item->m_effectId08;
            param.owner = owner;
            param.bone = bone;
            param.position = position;
            param.file = nullptr;
            param.screen = 0;
            param.value3c = -1;
            manager->Play(param);
        }
    }
}

void LobbyCharaAction::sub_140493ac0() {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_PHYSICS);
    if (list == nullptr) {
        return;
    }
    Common::IChara* body = m_chara->m_unk5a8;
    const BacType12Physics* item = static_cast<const BacType12Physics*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        int trigger = CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        switch (item->m_kind08) {
        case 0:
            if (trigger == BAC_TRIGGER_ENTER || trigger == BAC_TRIGGER_ENTER_AND_EXIT) {
                body->vf51(item->m_partId0a, static_cast<unsigned short>(item->m_hdr.m_duration02));
            }
            break;
        case 1:
            if (trigger == BAC_TRIGGER_ENTER || trigger == BAC_TRIGGER_STAY || trigger == BAC_TRIGGER_ENTER_AND_EXIT) {
                Eva::EmVector force;
                force.v = _mm_setr_ps(item->m_forceX0c, item->m_forceY10, item->m_forceZ14, 1.0f);
                Eva::EmMatrix world;
                m_chara->GetRotation(&world);
                force.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(force.y), world.r[1]),
                                                _mm_mul_ps(_mm_set1_ps(force.x), world.r[0])),
                                     _mm_mul_ps(_mm_set1_ps(force.z), world.r[2]));
                body->vf50(&force, item->m_strength18, item->m_partId0a);
            }
            break;
        case 2:
            if (trigger == BAC_TRIGGER_ENTER || trigger == BAC_TRIGGER_ENTER_AND_EXIT) {
                if ((item->m_flags09 & 2) != 0) {
                    body->vf49(item->m_partId0a);
                } else {
                    PartPhysicsParam param;
                    param.m_unk00 = item->m_params0c[0];
                    param.m_unk04 = item->m_params0c[1];
                    param.m_unk08 = item->m_params0c[2];
                    param.m_unk0c = item->m_params0c[3];
                    param.m_flag10 = item->m_flags09 & 1;
                    body->vf48(&param, item->m_partId0a);
                }
            }
            break;
        }
    }
}

void LobbyCharaAction::sub_140493da0() {
    if (m_chara->vf34(1) == 0) {
        return;
    }
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_SOUND);
    if (list == nullptr) {
        return;
    }
    LobbyCharaSound* sound = m_chara->m_unk5c0;
    if (sound == nullptr) {
        return;
    }
    // Of the items with flag 4 that start together one is picked at random.
    int count = 0;
    const BacType0BSound* choices[32] = {};
    const BacType0BSound* items = static_cast<const BacType0BSound*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    for (int i = 0; i < list->m_count02; ++i) {
        const BacType0BSound* item = &items[i];
        int trigger = CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        const int kind = item->m_kind08;
        if ((item->m_flags0a & 2) != 0) {
            if (trigger == BAC_TRIGGER_ENTER) {
                sound->sub_1404a1870(kind, item->m_cue0c, item->m_flags0a);
            } else if (trigger == BAC_TRIGGER_EXIT) {
                sound->sub_1404a1d70(kind, item->m_cue0c, 500);
            }
        } else if ((item->m_flags0a & 4) != 0) {
            if (count < 32) {
                choices[count++] = item;
            }
        } else if (trigger == BAC_TRIGGER_ENTER || trigger == BAC_TRIGGER_ENTER_AND_EXIT) {
            sound->sub_1404a1870(kind, item->m_cue0c, item->m_flags0a);
        }
    }

    for (int i = 0; i < count; ++i) {
        const BacType0BSound* first = choices[i];
        if (first == nullptr) {
            continue;
        }
        int found = 0;
        const BacType0BSound* together[32] = {};
        for (int j = 0; j < count; ++j) {
            const BacType0BSound* other = choices[j];
            if (other != nullptr && first->m_hdr.m_startTime00 == other->m_hdr.m_startTime00) {
                together[found++] = other;
                choices[j] = nullptr;
            }
        }
        if (found > 0) {
            const int pick = m_chara->m_random3e0.GetInt() % found;
            const BacType0BSound* picked = together[pick];
            sound->sub_1404a1870(picked->m_kind08, picked->m_cue0c, picked->m_flags0a);
        }
    }
}

void LobbyCharaAction::sub_140494040() {
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_FUNCTION);
    if (list == nullptr) {
        return;
    }
    const BacType0FFunction* items = static_cast<const BacType0FFunction*>(sub_140195cf0(list, m_bac48));
    int frame = GetFrame();
    for (int i = 0; i < list->m_count02; ++i) {
        const BacType0FFunction* item = &items[i];
        int trigger = CheckCondition(m_previousFrame60, frame, &item->m_hdr, m_endFrame8c);
        if (trigger == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        if (item->m_funcType08 == 6) {
            switch (trigger) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                m_chara->m_flags3c4 |= 1;
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                m_chara->m_flags3c4 &= ~1u;
                break;
            }
        } else if (item->m_funcType08 == 7) {
            if (trigger == BAC_TRIGGER_ENTER || trigger == BAC_TRIGGER_ENTER_AND_EXIT) {
                m_chara->sub_14048bf70(-m_chara->m_forward930, 0);
            }
        } else if (item->m_funcType08 == 8 || item->m_funcType08 == 9 || item->m_funcType08 == 0xa) {
            // Without effect in the lobby.
        } else if (item->m_funcType08 == 0x15) {
            switch (trigger) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                m_chara->vf46();
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                m_chara->vf47(0);
                break;
            }
        } else if (item->m_funcType08 == 0x21) {
            switch (trigger) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                m_chara->sub_14048c2a0();
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                m_chara->sub_14048b270();
                break;
            }
        } else if (item->m_funcType08 == 0x23) {
            // Without effect in the lobby.
        } else if (item->m_funcType08 == 0x34) {
            m_chara->m_flags3c8 &= ~0x80000u;
            m_chara->m_flags3c8 &= ~0x1000000u;
            if ((m_chara->m_flags3c8 & 0x800000) != 0) {
                m_chara->m_flags3c8 |= 0x40000;
                m_chara->m_flags3c8 &= ~0x800000u;
            }
        } else if (item->m_funcType08 == 0x32) {
            if (m_chara->m_unk39c == 0 && m_chara->m_command628 != nullptr &&
                m_chara->m_command628->IsJumpPressed() != 0) {
                m_chara->m_flags3c8 |= 0x80000;
            }
        } else if (item->m_funcType08 == 0x33) {
            if ((m_chara->m_flags3c8 & 0x80000) != 0) {
                m_chara->m_flags3c8 |= 0x100000;
            }
            if (m_chara->m_unk39c == 0 && m_chara->m_command628 != nullptr &&
                m_chara->m_command628->IsJumpPressed() != 0) {
                m_chara->m_flags3c8 |= 0x800000;
            }
            m_chara->m_flags3c8 |= 0x1000000;
        }
    }
}

void LobbyCharaAction::sub_140494380() {
    Common::CharaAnimation* animation = m_chara->m_unk5a8->vf104(-1);
    if (animation == nullptr) {
        return;
    }
    m_repeatStepsa8 = 0;
    m_unkac = 0;
    m_fixedRepeatStartb0 = -1;
    m_fixedRepeatEndb4 = -1;
    animation->SetLoop(0, -1.0f, -1.0f);
    const BacTypeList* list = sub_1400bdfe0(m_bac48, m_entry58, BAC_TYPE_FUNCTION);
    if (list == nullptr) {
        return;
    }
    const BacType0FFunction* item = static_cast<const BacType0FFunction*>(sub_140195cf0(list, m_bac48));
    for (int i = 0; i < list->m_count02; ++i, ++item) {
        if ((item->m_funcType08 != 0 && item->m_funcType08 != 0x22) || item->m_hdr.m_duration02 == 0 ||
            ::sub_14001fa10(&item->m_hdr) == 0) {
            continue;
        }
        int start = item->m_hdr.m_startTime00 << 16;
        const BacType00Animation* current = m_animation70;
        if (FindAnimation(-1, start) != current) {
            continue;
        }
        int end = static_cast<short>(item->m_hdr.m_startTime00 + item->m_hdr.m_duration02) << 16;
        m_repeatStepsa8 = 1;
        m_unkac = item->m_funcType08 == 0x22;
        m_fixedRepeatStartb0 = start;
        m_fixedRepeatEndb4 = end;
        if (current != nullptr) {
            end -= current->m_hdr.m_startTime00 << 16;
            if (current != m_firstAnimation78) {
                end += current->m_frameStart10 << 16;
            }
            start -= current->m_hdr.m_startTime00 << 16;
            if (current != m_firstAnimation78) {
                start += current->m_frameStart10 << 16;
            }
        }
        animation->SetLoop(1, ToFrames(start), ToFrames(end));
        break;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
