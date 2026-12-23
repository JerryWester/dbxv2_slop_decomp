#include "Game/Lobby/LobbyCharaAction.h"

#include <math.h>
#include <stddef.h>
#include "Eva/Animation.h"
#include "Game/Battle/MobAction.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaAnimation.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Lobby/LobbyMoveStep.h"

extern "C" {
const XG::Game::Battle::BacEntry* sub_140195cb0(const XG::Game::Battle::BacFile* bac);
const XG::Game::Battle::BacTypeList* sub_1400bdfe0(const XG::Game::Battle::BacFile* bac,
                                                   const XG::Game::Battle::BacEntry* entry, int type);
const void* sub_140195cf0(const XG::Game::Battle::BacTypeList* list, const XG::Game::Battle::BacFile* bac);
int sub_1400bdc10(int previous, int current, const XG::Game::Battle::BacItemHeader* item, int end);
int sub_14001fa10(const XG::Game::Battle::BacItemHeader* item);  // folded, returns 1
void sub_1402a02a0(void* object, int kind, int enable);
}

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
    // Turns by roll, then pitch, then yaw.
    float pitch = m_angle918;
    float yaw = m_yaw910;
    float roll = m_roll920;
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

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
