#pragma once
#include <functional>
#include <vector>
#include "XG/Heap.h"

namespace XG {
namespace Game {

namespace Vfx {

class IVfxOwner {
public:
    virtual ~IVfxOwner();  // ??1IVfxOwner@Vfx@Game@XG@@UEAA@XZ (0x1400bfd60)
};

}  // namespace Vfx

namespace Lobby {

struct PetSlot {
    int unk0;
    int id;  // +0x04
};

struct PetSoundMgr {
    void Stop(int arg0, int id, bool arg2);  // sub_1409648b0
};

extern PetSoundMgr* g_pet_sound_mgr;  // dat_141568368

struct PetOwner10 {
    unsigned char m_pad000[0x39c];
    int m_unk39c;  // +0x39c
};

class CLobbyNetControl {
public:
    CLobbyNetControl();  // 0x14046df10
    void FuncE4E0(int* arg);  // sub_14046e4e0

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

struct PetVfxVec20 {
    ~PetVfxVec20();  // sub_14006f480
    unsigned char m_data[0x20];
};

class PetVfxOwner90 : public Vfx::IVfxOwner {
public:
    virtual ~PetVfxOwner90() {
        if (m_buf60 != nullptr) {
            delete[] m_buf60;
            m_buf60 = nullptr;
        }
    }

private:
    unsigned char m_pad08[0x58];  // +0x08..+0x60
    unsigned char* m_buf60;       // +0x60
    unsigned char m_pad68[0x08];  // +0x68
    PetVfxVec20 m_vec70;          // +0x70..+0x90 (size 0x20)
};

class PetVfxOwner20 : public Vfx::IVfxOwner {
public:
    virtual ~PetVfxOwner20() {}

private:
    unsigned char m_pad08[0x18];  // total 0x20
};

class ICharaPetBase {
public:
    virtual ~ICharaPetBase() {}  // vtable dat_14109ebe0
};

class CharaPet : public ICharaPetBase {
public:
    virtual ~CharaPet();

private:
    void ReleasePart1(int arg);  // sub_14049bcf0
    void ReleasePart2(int arg);  // sub_14049bf60
    void ReleasePart3(int arg);  // sub_14049c0a0
    void ReleasePart4(int arg);  // sub_14049be30
    void Finalize();             // sub_14049ddb0

    unsigned char m_pad008[0x08];      // +0x008
    PetOwner10* m_owner10;             // +0x010
    unsigned char m_pad018[0x0c];      // +0x018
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
    PetVfxOwner90 m_vfx330;            // +0x330 (0x90B)
    PetVfxOwner20 m_vfx3c0;            // +0x3c0 (0x20B)
    PetVfxOwner90 m_vfx3e0;            // +0x3e0 (0x90B)
    PetVfxOwner90 m_vfx470;            // +0x470 (0x90B)
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
