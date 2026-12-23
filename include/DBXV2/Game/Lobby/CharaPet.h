#pragma once
#include <functional>
#include <vector>
#include "XG/Heap.h"
#include "Game/Lobby/PetEffectVfxOwner.h"
#include "Game/Lobby/PetVfxOwner.h"

namespace XG {
namespace Game {

namespace Lobby {

class ILobbyChara;

struct PetSlot {
    int unk0;
    int id;  // +0x04
};

struct PetSoundMgr {
    void Stop(int arg0, int id, bool arg2);  // sub_1409648b0
};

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

    unsigned char m_pad008[0x08];      // +0x008
    ILobbyChara* m_owner10;            // +0x010
    int m_count18;                     // +0x018
    unsigned char m_pad01c[0x08];      // +0x01c
    int m_idx24;                       // +0x024
    int m_idx28;                       // +0x028
    unsigned char m_pad02c[0xf4];      // +0x02c
    std::function<void()> m_fn120;     // +0x120 (0x40B)
    std::function<void()> m_fn160;     // +0x160 (0x40B)
    unsigned char m_pad1a0[0xe8];      // +0x1a0
    std::vector<PetSlot*> m_vec288;    // +0x288
    std::vector<PetSlot*> m_vec2a0;    // +0x2a0
    std::vector<PetSlot*> m_vec2b8;    // +0x2b8
    std::vector<PetSlot*> m_vec2d0;    // +0x2d0
    unsigned char m_pad2e8[0x48];      // +0x2e8
    PetVfxOwner m_vfx330;              // +0x330 (0x90B)
    PetEffectVfxOwner m_vfx3c0;        // +0x3c0 (0x20B)
    PetVfxOwner m_vfx3e0;              // +0x3e0 (0x90B)
    PetVfxOwner m_vfx470;              // +0x470 (0x90B)
    unsigned char m_pad500[0x30];      // +0x500
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
