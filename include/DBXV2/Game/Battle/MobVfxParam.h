#pragma once
#include "Eva/EmMath.h"

namespace XG { namespace Game { namespace Vfx { class IVfxOwner; }}}

// Effect request handed to the VFX system (0x80 bytes).
struct MobVfxParam {
    MobVfxParam() {
        m_effectId00 = 0;
        m_owner08 = nullptr;
        m_pos10 = XG::Eva::EmMathConst::vW;
        m_dir20 = XG::Eva::EmMathConst::vY;
        m_rot30 = XG::Eva::EmMathConst::vW;
        m_scale40 = XG::Eva::EmMathConst::vOne;
        m_value50 = 0;
        m_value54 = 0.0f;
        m_value58 = 0;
        m_value5c = 0;
        m_value60 = 0;
        m_value64 = -1;
        m_value68 = 0;
        XG::Eva::EmVector zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        zero.w = 0.0f;
        m_value70 = zero;
    }
    int m_effectId00;
    int m_pad04;
    XG::Game::Vfx::IVfxOwner* m_owner08;
    XG::Eva::EmVector m_pos10;
    XG::Eva::EmVector m_dir20;
    XG::Eva::EmVector m_rot30;
    XG::Eva::EmVector m_scale40;
    int m_value50;
    float m_value54;
    unsigned short m_value58;
    unsigned short m_pad5a;
    unsigned int m_value5c;
    unsigned int m_value60;
    int m_value64;
    int m_value68;
    int m_pad6c;
    XG::Eva::EmVector m_value70;
};

struct MobVfxSystem {
    void Play(const MobVfxParam* param, int arg3, int arg4, int arg5, int arg6, int arg7);  // nt_effects_and_vfx_140965080
    void Stop(const MobVfxParam* param, int arg3, int arg4);  // sub_140964230
    void Func963CF0(XG::Game::Vfx::IVfxOwner* owner);  // sub_140963cf0
    void Func964270(XG::Game::Vfx::IVfxOwner* owner);  // sub_140964270
    void Func963A60(XG::Game::Vfx::IVfxOwner* owner);  // sub_140963a60
    int Func963B70(XG::Game::Vfx::IVfxOwner* owner, int effect, int arg3, int arg4, int arg5);  // sub_140963b70
    int Func963B00(XG::Game::Vfx::IVfxOwner* owner, int arg2, int arg3, int arg4);  // sub_140963b00
    void Func963930(XG::Game::Vfx::IVfxOwner* owner, unsigned int mask, int arg3);  // sub_140963930 (mask is a bit set)
};
extern MobVfxSystem* g_mob_vfx_system;  // dat_141568368
