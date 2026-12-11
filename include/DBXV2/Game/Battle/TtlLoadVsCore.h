#pragma once
#include "Game/Menu/Load.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmTexture.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/SamplerManager.h"
#include "XG/Heap.h"
#include <vector>

namespace XG {

extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;

namespace Game {
namespace Menu {
class LoadVsPlayerObj;  // Game/Menu/LoadVs.h
}
namespace Battle {

class TtlLoadPoly {
public:
    virtual ~TtlLoadPoly() {}
};

class TtlLoadRefObj {
public:
    virtual void Release() = 0;
};

class TtlLoadResItem {
public:
    virtual void vf00(int arg) = 0;
};

class TtlLoadResMgr {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf0a() = 0;
    virtual void vf0b() = 0;
    virtual void vf0c() = 0;
    virtual void vf0d() = 0;
    virtual void vf0e() = 0;
    virtual void vf0f() = 0;
    virtual void vf10() = 0;
    virtual TtlLoadResItem* vf11(int arg) = 0;  // +0x88
};

struct TtlLoadStr {
    ~TtlLoadStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct TtlLoadStrA {
    ~TtlLoadStrA();  // sub_140020520
    unsigned char m_data[0x20];
};

struct TtlLoadSub20 {
    ~TtlLoadSub20();  // sub_1401b9fe0
    unsigned char m_data[0x20];
};

struct TtlLoadSubD0 {
    ~TtlLoadSubD0();  // sub_140881650
    unsigned char m_data[0xd0];
};

struct TtlLoadSys81C0 {
    void Func1580C0(int arg);  // sub_1401580c0
};

struct TtlLoadSys81D0 {
    void Func668700();  // sub_140668700
};

extern TtlLoadSys81C0* g_ttl_load_sys_81c0;  // dat_1415681c0
extern TtlLoadSys81D0* g_ttl_load_sys_81d0;  // dat_1415681d0
extern std::vector<void*> g_ttl_load_vec_7a58;  // dat_141587a58 / dat_141587a60

void TtlLoadFunc348520(int arg1, int arg2);  // sub_140348520
TtlLoadResMgr* TtlLoadGetResMgr();           // sub_140790710

class TtlLoadVsCore : public Menu::Load {
public:
    ~TtlLoadVsCore() override;
    void vf17(const Menu::OggyEventPrefix* event) override;
    void vf20(Eva::EmDrawContext* context) override;

private:
    void Func883C00();  // sub_140883c00
    void DrawPlayers(Eva::EmDrawContext* context);  // GUESS: name. sub_140882270

    CharacterFileTable m_char_files;        // +0x1f0
    unsigned char* m_buf210;                // +0x210
    unsigned char* m_buf218;                // +0x218
    unsigned char m_pad220[0xd0];           // +0x220
    unsigned int m_canvas_ids[6];           // +0x2f0
    TtlLoadStr m_arr308[6];                 // +0x308
    TtlLoadStr m_arr3c8[6];                 // +0x3c8
    TtlLoadStr m_arr488[6];                 // +0x488
    TtlLoadStrA m_arr548[6];                // +0x548
    TtlLoadSub20 m_sub608;                  // +0x608
    TtlLoadSub20 m_sub628;                  // +0x628
    TtlLoadSubD0 m_arr648[6];               // +0x648
    TtlLoadStr m_arrb28[18];                // +0xb28
    Eva::EmTexture* m_textures[18];         // +0xd68
    Menu::LoadVsPlayerObj* m_players[6];    // +0xdf8
    unsigned char m_pade28[0xf8];           // +0xe28
    int m_statef20;                         // +0xf20
    unsigned char m_padf24[0x19c];          // +0xf24
    Menu::Load* m_obj10c0;                  // +0x10c0 (child loader)
    TtlLoadPoly* m_obj10c8;                 // +0x10c8
    int m_flag10d0;                         // +0x10d0
    TtlLoadRefObj* m_res10d8;               // +0x10d8
    Common::SamplerManager m_sampler;       // +0x10e0
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
