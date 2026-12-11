#include "Game/Menu/SelectCharacter.h"

namespace XG {
namespace Game {
namespace Menu {

SelectCharacter::~SelectCharacter() {
    g_sel_chara_flag_c768 = false;

    if (Func66D580() == 0) {
        ao::Account::GetInstance()->ClearPad();
        System::UserLog::Send(14, 3, 0, 0);
        if (g_sel_sys_8300 != nullptr) {
            g_sel_sys_8300->Func4F6360(0);
        }
    } else if (m_unk27ec != 0) {
        if (g_sel_sys_8300 != nullptr) {
            g_sel_sys_8300->Func4F6360(1);
        }
    }

    Func2C7810();

    if (m_obj28d8 != nullptr) { delete m_obj28d8; m_obj28d8 = nullptr; }
    if (m_obj28d0 != nullptr) { delete m_obj28d0; m_obj28d0 = nullptr; }
    if (m_obj28e0 != nullptr) { delete m_obj28e0; m_obj28e0 = nullptr; }
    if (m_obj28e8 != nullptr) { delete m_obj28e8; m_obj28e8 = nullptr; }
    if (m_obj28f0 != nullptr) { delete m_obj28f0; m_obj28f0 = nullptr; }

    SelectCamSys* cam = g_sel_cam_81d0;
    if (cam != nullptr) {
        cam->Func669700(0.0f, 0.0f, 0.0f);
        for (SelectSlot30& slot : m_slots1f0) {
            if (slot.m_ptr28 != nullptr) {
                g_sel_sys_8240->Func27A070(slot.m_ptr28);
                cam->Func668640();
            }
        }
        if (m_unk2800 != 0 && Func2C7CD0(2) == 0) {
            cam->Func668700();
            cam->Func668790();
        }
        cam->m_unk38 = nullptr;
    }

    g_sel_sys_8160->Func2EE750(1, 0);
    g_sel_sys_8150->m_unk10 = 1;

    if (m_unk27e0 == 11) {
        SelectFadeSys* fade = g_sel_fade_8230;
        fade->Func7D760(1);
        SelectColor col;
        col.g = 0;
        col.b = 0;
        col.r = 0;
        col.a = 0;
        fade->Func2C52E0(col);
        fade->Func2C52F0(1.0f);
        fade->Func2C5330();
    }

    g_sel_sound_81f0->Func364350(0x19c);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
