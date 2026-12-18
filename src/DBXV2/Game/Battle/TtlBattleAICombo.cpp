#include "Game/Battle/TtlBattleAICombo.h"

#include <cmath>
#include <cstring>
#include "Eva/EmMath.h"
#include "Game/Common/FrameTiming.h"

namespace XG {
namespace Game {
namespace Battle {

// External battle mob/controller views accessed by TtlBattleAICombo.
struct AIComboMobCtrl {
    struct Vtbl {
        void* slots[41];
        void (*ApplyInput)(AIComboMobCtrl* self, unsigned int buttons, unsigned int mask, float stickX, float stickY);  // [41] +0x148
    };
    const Vtbl* vtbl;
    unsigned char m_pad08[0x0c];
    int m_unk14;
    int m_unk18;
};

struct AIComboSubObj {
    void Reset();  // 0x1401fbe80
};

struct AIComboLockView {
    void* GetTargetA();                 // 0x14010f260
    void* GetTargetB();                 // 0x14010f310
    Eva::EmVector GetTargetADir();      // 0x14010e760
    Eva::EmVector GetTargetBDir();      // 0x14010ec60
};

struct AIComboMoveView {
    int HasTarget(void* target);        // 0x14010b2a0
    unsigned char m_pad00[0x30];
    Eva::EmVector m_pos30;              // +0x430 in Mob
    Eva::EmVector m_targetPos40;        // +0x440 in Mob
};

struct AIComboMob {
    struct Vtbl {
        void* slots[54];
        void* (*GetCameraBasis)(AIComboMob* self);  // [54] +0x1b0
    };
    const Vtbl* vtbl;
    unsigned char m_pad08[0x3f8];
    AIComboMoveView m_move400;          // +0x400
    unsigned char m_pad450[0x98];
    AIComboMobCtrl* m_ctrl4e8;          // +0x4e8
    unsigned char m_pad4f0[0x1580];
    Eva::EmVector m_pos1a70;            // +0x1a70
    unsigned char m_pad1a80[0x230];
    float m_angle1cb0;                  // +0x1cb0
    unsigned char m_pad1cb4[0x31c];
    AIComboLockView m_lock1fd0;         // +0x1fd0
    unsigned char m_pad1fd1[0x4f];
    void* m_target2020;                 // +0x2020
    unsigned char m_pad2028[0x10c];
    int m_targetState2134;              // +0x2134

    AIComboSubObj* GetSubObj();                                           // 0x1400c8bc0
    void SetPosition(const Eva::EmVector* pos, int flag);                 // 0x1400d9290
    void SetAngle(float angle, int flag);                                 // 0x1400d8ef0
};
static_assert(offsetof(AIComboMob, m_move400) == 0x400, "m_move400");
static_assert(offsetof(AIComboMob, m_ctrl4e8) == 0x4e8, "m_ctrl4e8");
static_assert(offsetof(AIComboMob, m_pos1a70) == 0x1a70, "m_pos1a70");
static_assert(offsetof(AIComboMob, m_angle1cb0) == 0x1cb0, "m_angle1cb0");
static_assert(offsetof(AIComboMob, m_lock1fd0) == 0x1fd0, "m_lock1fd0");
static_assert(offsetof(AIComboMob, m_target2020) == 0x2020, "m_target2020");
static_assert(offsetof(AIComboMob, m_targetState2134) == 0x2134, "m_targetState2134");

struct AIComboBattleMgr {
    unsigned char m_pad00[0x3a58];
    AIComboMob* m_mobs3a58[14];         // +0x3a58
};
extern AIComboBattleMgr* g_1415681c0;

void TransformVectorByMatrix(Eva::EmVector* vec, const Eva::EmMatrix* mat);  // 0x14007aa10
Eva::EmVector ConvertWorldDirToStick(void* basis, float dz, float dx);       // 0x140278eb0

TtlBattleAICombo::TtlBattleAICombo(const BattleAIComboFile* file)
    : m_state08(0),
      m_file10(file),
      m_comboIndex18(-1),
      m_frame1c(0.0f) {
    for (unsigned int i = 0; i < 3; ++i) {
        m_slotIds20[i] = -1;
    }
    std::memset(m_skipFirst2c, 0, sizeof(m_skipFirst2c));
}

TtlBattleAICombo::~TtlBattleAICombo() {}

void TtlBattleAICombo::Start(int comboIndex) {
    if (m_file10 == nullptr) {
        return;
    }
    m_comboIndex18 = comboIndex;
    m_frame1c = 0.0f;
    std::memset(m_skipFirst2c, 0, sizeof(m_skipFirst2c));
    m_state08 = 1;
}

void TtlBattleAICombo::SetFile(const BattleAIComboFile* file) {
    if (m_state08 == 0) {
        m_file10 = file;
    }
}

void TtlBattleAICombo::SetSlotId(int index, int slotId) {
    if (index >= 0 && static_cast<unsigned int>(index) < 3u && m_state08 == 0) {
        m_slotIds20[index] = slotId;
    }
}

void TtlBattleAICombo::Stop() {
    m_state08 = 0;
    SetControlEnabled(0);
}

void TtlBattleAICombo::Update() {
    switch (m_state08) {
    case 1:
        SetControlEnabled(1);
        SetupPositions();
        m_state08 = 2;
        // fallthrough
    case 2:
        StepFrame();
        break;
    }
}

void TtlBattleAICombo::SetControlEnabled(int enabled) {
    for (unsigned int i = 0; i < 3u; ++i) {
        int idx = static_cast<int>(i);
        int slot = (idx >= 0 && static_cast<unsigned int>(idx) < 3u) ? m_slotIds20[i] : idx;
        if (static_cast<unsigned int>(slot) <= 13u && g_1415681c0 != nullptr) {
            if (static_cast<unsigned int>(slot) < 14u) {
                AIComboMob* mob = g_1415681c0->m_mobs3a58[slot];
                if (mob != nullptr) {
                    AIComboMobCtrl* ctrl = mob->m_ctrl4e8;
                    ctrl->m_unk18 = enabled;
                    ctrl->m_unk14 = enabled;
                    mob->GetSubObj()->Reset();
                }
            }
        }
    }
}

void TtlBattleAICombo::SetupPositions() {
    const BattleAIComboFile* file = m_file10;
    const BattleAIComboEntry* entry = nullptr;
    if (file != nullptr) {
        unsigned int off = file->m_entriesOffset0c;
        if (off >= 0x10u) {
            const BattleAIComboEntry* entries =
                reinterpret_cast<const BattleAIComboEntry*>(reinterpret_cast<const unsigned char*>(file) + off);
            if (m_comboIndex18 >= 0 && m_comboIndex18 < file->m_entryCount08) {
                entry = &entries[m_comboIndex18];
            }
        }
    }

    const BattleAIComboPos* positions = nullptr;
    if (entry != nullptr && entry->m_posOffset18 >= 0x20u) {
        positions = reinterpret_cast<const BattleAIComboPos*>(
            reinterpret_cast<const unsigned char*>(file) + entry->m_posOffset18);
    }

    Eva::EmVector origin = Eva::EmMathConst::vZero;
    float baseAngle = 0.0f;
    Eva::EmMatrix rotMat = Eva::EmMathConst::mIdentity;

    if (file == nullptr || entry == nullptr || positions == nullptr) {
        return;
    }

    for (unsigned int i = 0; i < 3u; ++i) {
        int idx = static_cast<int>(i);
        int slot = (idx >= 0 && static_cast<unsigned int>(idx) < 3u) ? m_slotIds20[i] : idx;
        if (static_cast<unsigned int>(slot) > 13u || g_1415681c0 == nullptr ||
            static_cast<unsigned int>(slot) >= 14u) {
            continue;
        }
        AIComboMob* mob = g_1415681c0->m_mobs3a58[slot];
        if (mob == nullptr) {
            continue;
        }

        const BattleAIComboPos& p = positions[i];
        Eva::EmVector pos;
        pos.x = p.x;
        pos.y = p.y;
        pos.z = p.z;
        pos.w = 1.0f;
        float angle = p.angle;
        float mobY = mob->m_pos1a70.y;

        if (entry->m_flags10 & 0x80u) {
            if (i == 0) {
                baseAngle = mob->m_angle1cb0;
                float diff = baseAngle - angle;
                float s = std::sin(diff);
                float c = std::cos(diff);
                origin = mob->m_pos1a70;
                rotMat = Eva::EmMathConst::mIdentity;
                rotMat.m[2][0] = s;
                rotMat.m[2][2] = c;
                rotMat.m[0][0] = c;
                rotMat.m[0][2] = -s;
                continue;
            }
            TransformVectorByMatrix(&pos, &rotMat);
            pos.y = 0.0f;
            Eva::EmVector finalPos = origin + pos;
            mob->SetPosition(&finalPos, 0);
            angle += baseAngle;
            mob->SetAngle(angle, 1);
        } else if (entry->m_flags10 & 0x40u) {
            pos.y = mobY;
            mob->SetPosition(&pos, 0);
            mob->SetAngle(angle, 1);
        }
    }
}

void TtlBattleAICombo::StepFrame() {
    if (m_state08 != 2) {
        return;
    }

    const BattleAIComboFile* file = m_file10;
    const BattleAIComboEntry* entry = nullptr;
    if (file != nullptr) {
        unsigned int off = file->m_entriesOffset0c;
        if (off >= 0x10u) {
            const BattleAIComboEntry* entries =
                reinterpret_cast<const BattleAIComboEntry*>(reinterpret_cast<const unsigned char*>(file) + off);
            if (m_comboIndex18 >= 0 && m_comboIndex18 < file->m_entryCount08) {
                entry = &entries[m_comboIndex18];
            }
        }
    }

    const BattleAIComboTrackHeader* tracks = nullptr;
    if (entry != nullptr && entry->m_tracksOffset1c >= 0x20u) {
        tracks = reinterpret_cast<const BattleAIComboTrackHeader*>(
            reinterpret_cast<const unsigned char*>(file) + entry->m_tracksOffset1c);
    }

    Common::GetRenderFrameRate();
    unsigned int curFrame = static_cast<unsigned int>(static_cast<int>(m_frame1c));
    if (m_file10 == nullptr || entry == nullptr || tracks == nullptr) {
        return;
    }

    for (unsigned int i = 0; i < 3u; ++i) {
        int idx = static_cast<int>(i);
        int slot = (idx >= 0 && static_cast<unsigned int>(idx) < 3u) ? m_slotIds20[i] : idx;
        if (static_cast<unsigned int>(slot) > 13u || g_1415681c0 == nullptr) {
            continue;
        }
        AIComboMob* mob = (static_cast<unsigned int>(slot) < 14u) ? g_1415681c0->m_mobs3a58[slot] : nullptr;
        if (mob == nullptr) {
            continue;
        }

        unsigned int buttons = 0;
        unsigned int mask = 0;
        float stickX = 0.0f;
        float stickY = 0.0f;

        const BattleAIComboTrackHeader* actorTracks = &tracks[i * 6];
        for (int t = 0; t < 6; ++t) {
            unsigned int dataOff = actorTracks[t].m_dataOffset04;
            if (dataOff < 8u) {
                continue;
            }
            const unsigned char* data = reinterpret_cast<const unsigned char*>(m_file10) + dataOff;
            if (data == nullptr) {
                continue;
            }
            if (t == 5) {
                const BattleAIComboStickFrame* frames = reinterpret_cast<const BattleAIComboStickFrame*>(data);
                stickX = frames[curFrame].m_stickX04;
                stickY = frames[curFrame].m_stickY08;
            } else {
                const BattleAIComboTrackSpan* spans = reinterpret_cast<const BattleAIComboTrackSpan*>(data);
                unsigned int count = actorTracks[t].m_count02;
                for (unsigned int s = 0; s < count; ++s) {
                    if (spans[s].m_start00 <= curFrame && curFrame < spans[s].m_end04) {
                        if (t == 4) {
                            mask = spans[s].m_value08;
                        } else {
                            buttons |= spans[s].m_value08;
                        }
                    }
                }
            }
        }

        if ((entry->m_flags10 & 0x20u) != 0 && m_skipFirst2c[i] == 0) {
            buttons = 0;
            m_skipFirst2c[i] = 1;
        } else {
            m_skipFirst2c[i] = 0;
        }

        if ((entry->m_flags10 & 0x100u) != 0 && mask != 0) {
            void* target = (mob->m_targetState2134 >= 0 && mob->m_targetState2134 < 2) ? mob->m_target2020 : nullptr;
            int hasTarget = mob->m_move400.HasTarget(target);
            int hasA = (mob->m_lock1fd0.GetTargetA() != nullptr) ? 1 : 0;
            int hasB = (mob->m_lock1fd0.GetTargetB() != nullptr) ? 1 : 0;
            if (hasTarget || hasA || hasB) {
                Eva::EmVector dir = mob->m_move400.m_targetPos40 - mob->m_move400.m_pos30;
                if (mob->m_lock1fd0.GetTargetA() != nullptr) {
                    dir = mob->m_lock1fd0.GetTargetADir();
                }
                if (mob->m_lock1fd0.GetTargetB() != nullptr) {
                    dir = mob->m_lock1fd0.GetTargetBDir();
                }
                dir.y = 0.0f;
                float len = std::sqrt(dir.z * dir.z + dir.x * dir.x);
                if (len != 0.0f) {
                    float inv = 1.0f / len;
                    dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(inv));
                }
                void* basis = mob->vtbl->GetCameraBasis(mob);
                Eva::EmVector stick = ConvertWorldDirToStick(basis, dir.z, dir.x);
                float slen = std::sqrt(stick.y * stick.y + stick.x * stick.x + stick.z * stick.z);
                if (slen != 0.0f) {
                    float inv = 1.0f / slen;
                    stick.v = _mm_mul_ps(stick.v, _mm_set1_ps(inv));
                    stickY = stick.x;
                    stickX = stick.z;
                } else {
                    stickY = stick.x;
                    stickX = stick.z;
                }
            }
        }

        mob->m_ctrl4e8->vtbl->ApplyInput(mob->m_ctrl4e8, buttons, mask, stickX, stickY);
    }

    m_frame1c += Common::GetFrameDelta() * 60.0f;
    if (m_frame1c > static_cast<float>(entry->m_duration14)) {
        Stop();
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
