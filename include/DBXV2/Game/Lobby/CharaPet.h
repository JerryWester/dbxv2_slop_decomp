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
// on the table and the type. GUESS: names.
struct PetSlot {
    int unk0;
    int id;           // +0x04
    int type;         // +0x08
    float values[6];  // +0x0c
};

struct PetSoundMgr {
    void Stop(int arg0, int id, bool arg2);  // sub_1409648b0
};

struct PetSettingValues {
    unsigned char m_pad00[0x10];
    int m_unk10;  // +0x10
    int m_unk14;  // +0x14
    int m_unk18;  // +0x18
    int m_unk1c;  // +0x1c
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

private:
    friend class PetEffectVfxOwner;

    void ReleasePart1(int arg);  // sub_14049bcf0
    void ReleasePart2(int arg);  // sub_14049bf60
    void ReleasePart3(int arg);  // sub_14049c0a0
    void ReleasePart4(int arg);  // sub_14049be30
    void Finalize();             // sub_14049ddb0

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

    unsigned char m_pad008[0x08];      // +0x008
    ILobbyChara* m_owner10;            // +0x010
    int m_count18;                     // +0x018
    int m_index1c;                     // +0x01c
    int m_unk20;                       // +0x020
    int m_idx24;                       // +0x024
    int m_idx28;                       // +0x028
    int m_effectType2c;                // +0x02c
    int m_state30;                     // +0x030, 3: it ends
    unsigned char m_pad034[0x08];      // +0x034
    int m_unk3c;                       // +0x03c
    int m_unk40;                       // +0x040
    int m_unk44;                       // +0x044
    int m_unk48;                       // +0x048
    unsigned char m_pad04c[0x0c];      // +0x04c
    PetSound m_sounds[SOUND_MAX];      // +0x058
    int m_sound118;                    // +0x118, in m_sounds
    int m_sound11c;                    // +0x11c, in m_sounds
    std::function<void()> m_fn120;     // +0x120 (0x40B)
    std::function<void()> m_fn160;     // +0x160 (0x40B)
    unsigned char m_pad1a0[0x50];      // +0x1a0
    Eva::EmVector m_offset1f0;         // +0x1f0
    Eva::EmVector m_offset200;         // +0x200
    Eva::EmVector m_angles210;         // +0x210
    unsigned char m_pad220[0x24];      // +0x220
    int m_effect244;                   // +0x244
    int m_unk248;                      // +0x248
    int m_unk24c;                      // +0x24c
    int m_unk250;                      // +0x250
    void* m_unk258;                    // +0x258
    int m_effect260;                   // +0x260
    int m_unk264;                      // +0x264
    float m_unk268;                    // +0x268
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
    const PetSettingValues* m_setting2e8;  // +0x2e8
    unsigned char m_pad2f0[0x18];      // +0x2f0
    int m_unk308;                      // +0x308
    unsigned char m_pad30c[0x24];      // +0x30c
    PetVfxOwner m_vfx330;              // +0x330 (0x90B)
    PetEffectVfxOwner m_vfx3c0;        // +0x3c0 (0x20B)
    PetVfxOwner m_vfx3e0;              // +0x3e0 (0x90B)
    PetVfxOwner m_vfx470;              // +0x470 (0x90B)
    unsigned char m_pad500[0x30];      // +0x500
};
static_assert(sizeof(CharaPet) == 0x530, "CharaPet size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
