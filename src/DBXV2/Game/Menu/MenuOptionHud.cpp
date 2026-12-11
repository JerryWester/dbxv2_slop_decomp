#include "Game/Menu/MenuOptionHud.h"

namespace XG {
namespace Game {
namespace Menu {

MenuOptionHud::~MenuOptionHud() {
    if (g_menu_opt_state_cf08 == 3) {
        OptionSaveData* save = g_option_sys_8310->GetSaveData();
        if (save != nullptr) {
            OptionSoundSys* snd = g_option_sound_81f0;
            snd->SetVolume(0, g_option_vol_table[save->GetByte(3)]);
            snd->SetVolume(2, g_option_vol_table[save->GetByte(4)]);
            snd->SetVolume(1, g_option_vol_table[save->GetByte(5)]);
            if (g_option_voice_81e8->Func2FA000() != 0) {
                OptionVoiceSys* voice = g_option_voice_81e8;
                voice->Func2FA250(g_option_vol_table[save->GetByte(14)]);
            }
        }
    }
    g_menu_opt_state_cf08 = 0;

    if (m_unk474 != 3) {
        g_option_sound_81f0->Func364350(0x19c);
        g_option_sound_81f0->Func364350(0x19d);
    }

    Func66D830(1, 1);

    if (m_obj6e8 != nullptr) {
        delete m_obj6e8;
        m_obj6e8 = nullptr;
    }
    if (m_obj6f0 != nullptr) {
        delete m_obj6f0;
        m_obj6f0 = nullptr;
    }
    if (m_obj720 != nullptr) {
        delete m_obj720;
        m_obj720 = nullptr;
    }

    m_unk610 = nullptr;
    if (m_snd618 != nullptr) {
        sub_140361d00(m_snd618, 500);
        sub_140363bf0(m_snd618);
        m_snd618 = nullptr;
    }

    OptionFunc2EE140(0);
    g_option_sys_8150->m_unk10 = 1;
    g_option_sys_8160->Func2EE750(1, 0);

    if (m_obj728 != nullptr) {
        delete m_obj728;
        m_obj728 = nullptr;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
