#pragma once
#include <vector>
#include "Eva/EmMath.h"
#include "Game/MatchingLobby/CMap.h"
#include "XG/Heap.h"
#include "ao/CThreadBase.h"

namespace XG {
namespace Game {
namespace Lobby {

class VfxEntryBase {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual ~VfxEntryBase() {}  // [5] +0x28

    int m_unk08;                     // +0x08
    int m_unk0c;                     // +0x0c
    void* m_unk10;                   // +0x10
    unsigned char m_pad18[0x08];     // +0x18
};

class VfxEntry : public VfxEntryBase {
public:
    XG::Eva::EmMatrix m_mat20;       // +0x20..+0x60
    int m_unk60;                     // +0x60
};

// Size 0xa0; its constructor (0x1409637b0) publishes itself in g_vfx_sys1.
class VfxSystem1 {
public:
    VfxSystem1();  // sub_1409637b0
    virtual ~VfxSystem1() {}
    void Unregister(VfxEntry* entry);  // sub_140964270
    void Func39D0(int arg);            // sub_1409639d0
    void Func49A0();                   // sub_1409649a0

    unsigned char m_pad08[0x98];
};

// Size 0x38; its constructor (0x14079c1f0) publishes itself in g_vfx_sys2.
class VfxSystem2 {
public:
    VfxSystem2();  // sub_14079c1f0
    virtual ~VfxSystem2() {}
    void FuncC2F0();  // sub_14079c2f0
    void FuncC3F0();  // sub_14079c3f0

    unsigned char m_pad08[0x30];
};

extern VfxSystem1* g_vfx_sys1;  // dat_141568368
extern VfxSystem2* g_vfx_sys2;  // dat_14157f980

class VfxManager : public CSingleton<VfxManager> {
public:
    VfxManager();
    virtual ~VfxManager();

private:
    static void ClearVec8(std::vector<unsigned char*>& v);  // sub_1404bbeb0

    ao::CMutex m_mutex;                     // +0x008 (0x30B)
    std::vector<unsigned char*> m_vec38;    // +0x038
    std::vector<unsigned char*> m_vec50;    // +0x050
    std::vector<unsigned char*> m_vec68;    // +0x068
    std::vector<unsigned char*> m_vec80;    // +0x080
    std::vector<VfxEntry*> m_vec98;         // +0x098
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
