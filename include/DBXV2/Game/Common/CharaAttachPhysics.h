#pragma once
#include "Game/Common/Chara.h"

namespace XG {
namespace Game {
namespace Common {

// Rigid body of a physics model. GUESS: layout by offset.
struct CharaPartBody {
    void GetVelocity(float* out);  // 0x140359a90 (three floats; GUESS: name)
    unsigned char m_pad000[0x168];
    CharaBodyId m_id;  // +0x168
};

// The physics model of a CharaAttach. Chara.h knows only its first fields
// (CharaPartModel); FpfOperator.cpp names the same object FpfAttachment.
struct CharaAttachPhysics : CharaPartModel {
    CharaAttachPhysics(CharaWorld778* world, Eva::Skeleton* skeleton, void* arg3, int arg4, int arg5);  // 0x14034fba0
    ~CharaAttachPhysics();                               // 0x14034fd30
    void Start(int arg);                                 // 0x140350590
    CharaPartBody* GetBody(int index);                   // 0x140350670
    void Setup(const void* data, float scale, int arg);  // 0x1403544f0
    void Func47D0(int arg);                              // 0x1403547d0
    void Func4860(int arg);                              // 0x140354860
    void Func4950(int arg);                              // 0x140354950
    void Stop(int arg);                                  // 0x1403549e0
    void Func53C0(float rate, int arg);                  // 0x1403553c0
    void Func5C80(int arg);                              // 0x140355c80
    void Func7600(int arg);                              // 0x140357600

    // GUESS: name.
    void SetRate(float rate) {
        m_rate114 = rate;
        m_rate110 = rate;
        m_rate_changed = 1;
    }

    unsigned char m_pad010[0xf8];
    int m_unk108;        // +0x108 (Chara sets it for its parts)
    int m_rate_changed;  // +0x10c
    float m_rate110;     // +0x110
    float m_rate114;     // +0x114
    unsigned char m_pad118[0x08];
    int m_body_num;      // +0x120
    unsigned char m_pad124[0x3c];
};
static_assert(sizeof(CharaAttachPhysics) == 0x160, "allocation size");

// What CharaAttach uses of the physics world beyond Chara.h.
struct CharaAttachWorld : CharaWorld778 {
    void Func89A0(CharaBodyId id, const Eva::EmVector* velocity);  // 0x1403089a0

    // The value Func8870 sets: +0x6c of the body record.
    int GetBodyValue(CharaBodyId id) const {
        return *reinterpret_cast<const int*>(&m_bodies20[id.raw & 0xffffff].m_pad45[0x27]);
    }
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
