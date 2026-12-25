#pragma once
#include <functional>
#include <vector>
#include "XG/Heap.h"
#include "Game/Lobby/PetEffectVfxOwner.h"
#include "Game/Lobby/PetVfxOwner.h"

namespace XG {
namespace Game {
namespace Sound {
class Handle;
}

namespace Lobby {

class ILobbyChara;

// A row of one of the four tables of a pet; the meaning of the values depends
// on the table and the type. The rows of the poses have the fields from
// m_end_effect0c on instead of the values. GUESS: names.
struct PetSlot {
    int unk0;
    int id;           // +0x04
    int type;         // +0x08, of a pose: its effect
    union {
        float values[6];  // +0x0c
        struct {
            int m_end_effect0c;  // +0x0c, played before the next pose; negative: none
            int m_unk10;         // +0x10
            int m_unk14;         // +0x14
            int m_unk18;         // +0x18
            int m_unk1c;         // +0x1c
            int m_end_at_once20;  // +0x20, the end effect does not wait for the loop
        };
    };
    int m_keep_effect24;   // +0x24, goes on when the effect already plays
    int m_action28;        // +0x28, in the table of the actions
    int m_cue2c;           // +0x2c
    int m_model_effect30;  // +0x30, the effect that hangs on the model; negative: none
    float m_delay34;       // +0x34, before that effect
    int m_keep_model_effect38;  // +0x38
};

// GUESS: names. How a pet follows its owner.
struct PetFollowParams {
    float m_offset00[3];          // for a body of normal size
    float m_start_distance0c;     // it starts to follow
    float m_max_speed10;
    float m_acceleration14;
    float m_deceleration18;
    float m_max_distance1c;       // it never stays further behind
    float m_turn_rate20;
    unsigned char m_pad24[0x10];
    float m_dash_pose34;          // above 0: the pose 0x10a follows a dash
    float m_pose_change38;        // 1 and 2 change the pose in another way
    float m_scale_kind3c;         // 1: always 1, 2: by the chest, else by the pelvis and head
};

struct PetSoundMgr {
    void Stop(int arg0, int id, bool arg2);  // sub_1409648b0
};

struct PetSound {
    int m_cue;                // +0x00, -1: none
    Sound::Handle* m_handle;  // +0x08
    int m_muted;              // +0x10
};
static_assert(sizeof(PetSound) == 0x18, "PetSound size");

extern PetSoundMgr* g_pet_sound_mgr;  // dat_141568368

class CLobbyNetControl {
public:
    CLobbyNetControl();  // 0x14046df10
    void FuncE4E0(int* arg);  // sub_14046e4e0
    void FuncE4F0(const signed char* index);  // 0x14046e4f0
    // GUESS: names. Both are folded or leaf bodies.
    int IsStarted();  // 0x1402df4a0
    void Start();     // 0x14037e1a0

    static CLobbyNetControl* GetInstance() {
        if (s_instance == nullptr) {
            s_instance = XG_NEW CLobbyNetControl();
        }
        return s_instance;
    }

private:
    static CLobbyNetControl* s_instance;  // dat_1415851d0
    unsigned char m_data[0x790];
};

class ICharaPetBase {
public:
    virtual ~ICharaPetBase() {}  // vtable dat_14109ebe0
};

class CharaPet : public ICharaPetBase {
public:
    explicit CharaPet(ILobbyChara* chara);  // 0x140499ff0
    virtual ~CharaPet();

    // Called by CharaRide; the names are GUESSES.
    int IsRiding();         // 0x14049aea0
    int IsEnding();         // 0x14049aec0
    int IsReady();          // 0x14049aed0
    int sub_14049af40();    // 0x14049af40
    int sub_14049afb0();    // 0x14049afb0
    int Select(int index);  // 0x14049b130
    void End(int arg);      // 0x14049b2c0
    void sub_14049ab60(int arg);  // 0x14049ab60
    void Start();           // 0x14049b2e0
    void Update(float dt);  // 0x14049b680
    int GetCount() const { return m_count18; }
    void sub_14049ad40(Eva::EmVector& out) const;  // 0x14049ad40 an offset of the rider
    void sub_14049ad50(Eva::EmVector& out) const;  // 0x14049ad50 (+0x210) the angles, in radians
    void sub_14049ad60(Eva::EmVector& out) const;  // 0x14049ad60 an offset of the rider
    void sub_14049ad70(Eva::EmVector& out) const;  // 0x14049ad70 an offset of the rider
    void SetVisible(int visible, int refresh);     // 0x14049b1c0
    void HideNear(const Eva::EmVector& position, float radius);  // 0x14049b1d0 hides the pet when the position is in it

private:
    friend class PetEffectVfxOwner;

    void ReleasePart1(int arg);  // sub_14049bcf0
    void ReleasePart2(int arg);  // sub_14049bf60
    void ReleasePart3(int arg);  // sub_14049c0a0
    void ReleasePart4(int arg);  // sub_14049be30
    void Finalize();             // 0x14049ddb0

    // GUESS: names.
    void PlayPart1(int effect, int flags);  // 0x14049f5e0
    void PlayPart2(int effect, int flags);  // 0x14049f6f0
    int IsSettingSet(int kind) const;       // 0x14049c8b0
    int GetPoseKind(int pose) const;        // 0x14049ce40
    const PetSlot* GetPose(int pose) const; // 0x14049cfc0
    int StopOldModel();                     // 0x14049d0d0
    int HasPart4Owner() const;              // 0x14049d130
    int HasPart3Owner() const;              // 0x14049d1a0
    void PlaySecondSound(int cue);          // 0x14049d6e0
    void PlayFirstSound(int cue);           // 0x14049d770
    int PlaySound(int cue);                 // 0x14049d7f0, the place of the sound or -1
    void UpdateMute(PetSound* sound);       // 0x14049f580

    void PlayModelEffect(int pose);         // 0x14049b930
    void StartModelEffect(int pose);        // 0x14049b9d0
    void MoveOffset(float dt, const Eva::EmVector& target, float speed);  // 0x14049ba80
    void TurnTo(float dt, float angle, float speed);  // 0x14049bb50
    void SetAction(int index);              // 0x14049c1d0
    void PlayLeaveEffect();                 // 0x14049c8f0
    void UpdateBodyScale();                 // 0x14049cba0
    void UpdateScale();                     // 0x14049cec0
    void AddOffset(Eva::EmVector& position) const;  // 0x14049cff0
    void sub_14049d210(int index);          // 0x14049d210, not read
    void PlayPose(int pose);                // 0x14049d4d0
    void PlayEndEffect();                   // 0x14049d620
    void UpdateVisible();                   // 0x14049d900
    void UpdateModelEffectVisible();        // 0x14049d9a0
    void RequestEnd(int arg);               // 0x14049da30
    void PlayAppearEffect();                // 0x14049dac0
    void UpdatePose(float dt);              // 0x14049de20
    void sub_14049e690(float dt);           // 0x14049e690, not part of this source
    void MoveSpin(float dt);                // 0x14049e740
    void sub_14049ea20(float dt);           // 0x14049ea20, not read
    void MoveCircle(float dt);              // 0x14049ea30
    void MoveCircleInTime(float dt);        // 0x14049ee10
    void MoveFloat(float dt);               // 0x14049f1f0
    void MoveNone(float dt) {}
    void Follow(float dt);                  // 0x14049f280

    // The row of a pose, or the first one if the pose has none.
    const PetSlot* GetPoseOrFirst(int pose) const {
        if (m_index284 != -1) {
            if (pose < m_vec288.size() && m_vec288[pose] != nullptr && m_vec288[pose]->type >= 0) {
                return m_vec288[pose];
            }
            if (m_vec288.size() != 0) {
                return m_vec288[0];
            }
        }
        return nullptr;
    }
    const PetSlot* GetAction(int index) const {
        if (m_index284 != -1 && index < m_vec2a0.size()) {
            return m_vec2a0[index];
        }
        return nullptr;
    }
    int IsShown() const;
    int IsMoveFinished() const { return m_has_end25c != 0 ? m_finished258 : m_at_end250; }
    int IsActive() const { return m_state30 != 0 || m_unk26c > 0.0f; }

    const PetSlot* FindAction(int type) const {
        if (m_index284 != -1) {
            for (int i = 0; i < m_vec2a0.size(); ++i) {
                if (m_vec2a0[i]->type == type) {
                    return m_vec2a0[i];
                }
            }
        }
        return nullptr;
    }
    int GetAppearEffect() const {
        const PetSlot* action = FindAction(9);
        if (action != nullptr) {
            return static_cast<int>(action->values[0]);
        }
        return -1;
    }
    int GetLeaveEffect() const {
        const PetSlot* action = FindAction(9);
        if (action != nullptr) {
            return static_cast<int>(action->values[1]);
        }
        return -1;
    }
    int GetAppearNode() const {
        const PetSlot* action = FindAction(9);
        if (action != nullptr) {
            return static_cast<int>(action->values[2]);
        }
        return 0;
    }
    int GetLeaveNode() const {
        const PetSlot* action = FindAction(9);
        if (action != nullptr) {
            return static_cast<int>(action->values[3]);
        }
        return 0;
    }
    int FindFreeSound() const {
        for (unsigned int i = 0; i < SOUND_MAX; ++i) {
            if (m_sounds[i].m_handle == nullptr) {
                return i;
            }
        }
        return -1;
    }
    void StopSound(int place);

    enum { SOUND_MAX = 8 };

    int m_unk08;                       // +0x008
    int m_skipped_effect0c;            // +0x00c, not played when the pet appears or leaves
    ILobbyChara* m_owner10;            // +0x010
    int m_count18;                     // +0x018
    int m_index1c;                     // +0x01c
    int m_unk20;                       // +0x020
    int m_idx24;                       // +0x024
    int m_idx28;                       // +0x028
    int m_effectType2c;                // +0x02c
    int m_state30;                     // +0x030, 3: it ends
    int m_end_arg34;                   // +0x034
    int m_action_type38;               // +0x038
    int m_unk3c;                       // +0x03c, 0: hidden
    int m_unk40;                       // +0x040, 0: hidden as it is too near
    int m_unk44;                       // +0x044
    int m_unk48;                       // +0x048
    int m_refresh4c;                   // +0x04c, plays an effect when the pet is shown or hidden
    unsigned char m_pad050[0x08];      // +0x050
    PetSound m_sounds[SOUND_MAX];      // +0x058
    int m_sound118;                    // +0x118, in m_sounds
    int m_sound11c;                    // +0x11c, in m_sounds
    std::function<void(float)> m_fn120;  // +0x120, while it ends
    std::function<void(float)> m_fn160;  // +0x160, the movement of the action
    float m_speed1a0;                  // +0x1a0, while it follows
    float m_timer1a4;                  // +0x1a4, of the action
    float m_turn_speed1a8;             // +0x1a8, radians in a frame
    float m_max_turn_speed1ac;         // +0x1ac
    float m_radius1b0;                 // +0x1b0, of the circle
    int m_phase1b4;                    // +0x1b4, 0: starts, 1: stops, 2: waits
    unsigned char m_pad1b8[0x08];      // +0x1b8
    Eva::EmVector m_angles1c0;         // +0x1c0, of the action
    int m_dashed1d0;                   // +0x1d0
    float m_after_dash1d4;             // +0x1d4
    int m_idle_count1d8;               // +0x1d8, poses from 0x100 on
    int m_move_idle_count1dc;          // +0x1dc, poses from 0x105 on
    int m_idle_loops1e0;               // +0x1e0
    int m_move_idle_loops1e4;          // +0x1e4
    unsigned char m_pad1e8[0x08];      // +0x1e8
    Eva::EmVector m_offset1f0;         // +0x1f0
    Eva::EmVector m_offset200;         // +0x200
    Eva::EmVector m_angles210;         // +0x210
    Eva::EmVector m_target220;         // +0x220, its place at the owner
    Eva::EmVector m_position230;       // +0x230
    int m_following240;                // +0x240
    int m_effect244;                   // +0x244
    int m_unk248;                      // +0x248, frame of the effect
    int m_unk24c;                      // +0x24c, its length
    int m_at_end250;                   // +0x250, the effect starts again
    int m_loops254;                    // +0x254
    int m_finished258;                 // +0x258, the action is at its end
    int m_has_end25c;                  // +0x25c
    int m_effect260;                   // +0x260
    float m_timer264;                  // +0x264
    float m_delay268;                  // +0x268, before the effect on the model
    float m_unk26c;                    // +0x26c
    int m_unk270;                      // +0x270
    int m_effect274;                   // +0x274
    int m_effect278;                   // +0x278
    int m_effectType27c;               // +0x27c
    int m_effectType280;               // +0x280
    int m_index284;                    // +0x284, -1: no pet
    std::vector<PetSlot*> m_vec288;    // +0x288
    std::vector<PetSlot*> m_vec2a0;    // +0x2a0
    std::vector<PetSlot*> m_vec2b8;    // +0x2b8
    std::vector<PetSlot*> m_vec2d0;    // +0x2d0
    const PetSlot* m_setting2e8;       // +0x2e8, of the pose
    int m_played_pose2f0;              // +0x2f0
    const PetSlot* m_action2f8;        // +0x2f8
    int m_pose300;                     // +0x300
    int m_next_pose304;                // +0x304
    int m_unk308;                      // +0x308, kind of the pose
    int m_change30c;                   // +0x30c, to the next pose
    int m_end310;                      // +0x310, plays the end effect
    int m_ending314;                   // +0x314, the end effect plays
    int m_delayed318;                  // +0x318, the effect on the model waits
    const PetFollowParams* m_params320;  // +0x320
    unsigned char m_pad328[0x08];      // +0x328
    PetVfxOwner m_vfx330;              // +0x330 (0x90B)
    PetEffectVfxOwner m_vfx3c0;        // +0x3c0 (0x20B)
    PetVfxOwner m_vfx3e0;              // +0x3e0 (0x90B)
    PetVfxOwner m_vfx470;              // +0x470 (0x90B)
    Eva::EmVector m_body_scale500;     // +0x500, from the bones of the owner
    Eva::EmVector m_table_scale510;    // +0x510, from the table of the pet
    Eva::EmVector m_scale520;          // +0x520, the product
};
static_assert(sizeof(CharaPet) == 0x530, "CharaPet size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
