#pragma once
#include "Eva/EmMath.h"
#include "Game/Vfx/Manager.h"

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

using MobVfxSystem = XG::Game::Vfx::Manager;
extern MobVfxSystem* g_mob_vfx_system;  // dat_141568368
