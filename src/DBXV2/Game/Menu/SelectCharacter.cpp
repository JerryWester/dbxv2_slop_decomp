#include "Game/Menu/SelectCharacter.h"
#include "Eva/EmDrawContext.h"
#include "Job/Helper.h"

namespace XG {
namespace Game {
namespace Menu {

extern void* g_1415681b8;  // dat_1415681b8: mode state, +0xa0 battle kind
extern void* g_1415681d0;  // dat_1415681d0
extern void* g_141568310;  // dat_141568310
extern const float g_option_fade_sec;  // dat_140f66540
int sub_14066d5a0(OggyBase* self);
int sub_14066d5d0(OggyBase* self);
bool sub_14066d130(OggyBase* self);
void sub_14066d820(OggyBase* self, int value);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066d850(OggyBase* self, int value);
void sub_140656490(OggyBase* child, int index, int first, int second);
void* sub_140668cc0(void* service);
void sub_1406971d0(void* menu, int category, int cue);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1404e94c0(OggyBase* child);
int sub_1402eefb0(int mask);
int sub_1402eda00(int key);
void sub_1403638f0(int first, int second, int third, int fourth, void* fifth, void* sixth, void* seventh,
                   float eighth, int ninth, int tenth, int eleventh);
void* sub_140828ce0(void* mgr);
int shared_vfunc_1402DA3A0(void* mode);
int sub_140818c10(int label);
void sub_1405854e0(MenuOption* option, void* settings);
void sub_140585500(MenuOption* option, int pad);
int sub_140583e00(MenuOption* option);
int sub_140584d30(MenuOption* option);
void sub_1405e7820(SelectCharacter* self);
void sub_1405e2390(SelectCharacter* self, int player);
void sub_1405e5200(SelectCharacter* self, int first, int second);
int sub_140290000(void* object);

// GUESS: event view whose second value is either a number or an object.
struct SelectEventView {
    OggyEventPrefix first;
    unsigned char unknown30[0x18];
    union {
        double second_number;
        void* second_object;
    };
};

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

    if (m_guide28d8 != nullptr) { delete m_guide28d8; m_guide28d8 = nullptr; }
    if (m_obj28d0 != nullptr) { delete m_obj28d0; m_obj28d0 = nullptr; }
    if (m_obj28e0 != nullptr) { delete m_obj28e0; m_obj28e0 = nullptr; }
    if (m_obj28e8 != nullptr) { delete m_obj28e8; m_obj28e8 = nullptr; }
    if (m_option28f0 != nullptr) { delete m_option28f0; m_option28f0 = nullptr; }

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

void SelectCharacter::vf17(const OggyEventPrefix* event_arg) {
    const SelectEventView* event = reinterpret_cast<const SelectEventView*>(event_arg);
    if (event->first.value_count >= 1) {
        int first = static_cast<int>(event->first.first_number);
        int second;
        if (first == 0) {
            second = sub_140290000(event->second_object);
        } else {
            second = static_cast<int>(event->second_number);
        }
        sub_1405e5200(this, first, second);
    }
}

void SelectCharacter::vf09(float elapsed) {
    sub_1405e7820(this);
    if (m_active28f8 != 0) {
        if (m_option28f0 != nullptr) m_option28f0->vf09(elapsed);
        ao::Account* account = ao::Account::GetInstance();
        int pad = account->GetUserId();
        if (m_unk27ec != 0) {
            if (m_two_player434 != 0) pad = account->GetActivePadIndex();
            if (m_obj28e8 != nullptr && sub_14066d5a0(m_obj28e8) == 0) pad = -1;
        }
        if (sub_14066d5a0(this) != 0) pad = -1;
        if (m_input28fc == 0) pad = -1;
        int pressed = sub_1402eefb0(0x800000);
        if (pad >= 0) pad = g_sel_pad_8158->m_pad8c8;
        int key = sub_1402eda00(0x39);
        if (pad >= 0 && (pad == pressed || key != -1) && m_obj28e8 == nullptr && m_option28f0 == nullptr) {
            sub_1403638f0(0, 0, -1, 0, nullptr, nullptr, nullptr, g_option_fade_sec, 0, 0, 0);
            int kind = 9;
            void* state = sub_140828ce0(g_141568310);
            void* mode = g_1415681b8;
            if (sub_140818c10(shared_vfunc_1402DA3A0(state)) != 0) {
                int battle = *reinterpret_cast<int*>(static_cast<char*>(mode) + 0xa0);
                bool special = false;
                if (battle < 19) special = battle == 1;
                if (special) kind = 10;
            }
            m_option28f0 = XG_NEW MenuOption(kind, 3);
            sub_1405854e0(m_option28f0, m_settings2908);
            if (key == 8) {
                sub_140585500(m_option28f0, 8);
            } else {
                sub_140585500(m_option28f0, pad);
            }
            if (sub_14066d5d0(this)) sub_14066d850(this, 0);
            sub_140656490(m_guide28d8, 0, 0, 0);
        }
        if (m_option28f0 != nullptr) {
            if (sub_140583e00(m_option28f0) != pad) sub_140585500(m_option28f0, pad);
            if (sub_140584d30(m_option28f0)) {
                sub_14066d850(this, 1);
                sub_140656490(m_guide28d8, m_guide2900, 0, 0);
                if (void* menu = sub_140668cc0(g_1415681d0)) sub_1406971d0(menu, m_cue2904, 0xa7);
                if (m_option28f0 != nullptr) {
                    delete m_option28f0;
                    m_option28f0 = nullptr;
                }
            }
        }
    }

    if (m_unk27ec == 0) return;
    SelectPadState* pads = g_sel_pad_8158;
    int pad1 = pads->m_pad8d0;
    int pad2 = pads->m_pad8e4;
    if (m_ui40 == nullptr) return;
    if (m_obj28e8 != nullptr) {
        m_obj28e8->vf09(elapsed);
        if (m_obj28e8 == nullptr || sub_14066d5a0(m_obj28e8)) {
            if (m_obj28e8 != nullptr) {
                delete m_obj28e8;
                m_obj28e8 = nullptr;
            }
            g_sel_sys_8160->Func2EE750(0, 0);
            g_sel_sys_8150->m_unk10 = 0;
            if (sub_14066d130(this)) {
                sub_14066d820(this, 0);
                sub_14066d830(this, 0x40, 1);
                g_sel_chara_flag_c768 = true;
            }
        }
    }
    if (g_sel_chara_flag_c768) return;
    ao::Account* account = ao::Account::GetInstance();
    if (pad1 < 0) {
        sub_1405e2390(this, 0);
        if (pad2 < 0) {
            int pad = sub_1402eefb0(0x800000);
            if (pad >= 0) {
                if (pad1 != pad) {
                    pads->Func2F4650(0, pad);
                    m_fallback27f4 = 0;
                    pad1 = pad;
                    if (m_obj28e8 != nullptr) sub_1404e94c0(m_obj28e8);
                }
            } else {
                pad = sub_1402eda00(0x39);
                if (pad >= 0 && pad1 != pad) {
                    pads->Func2F4650(0, pad);
                    m_fallback27f4 = 1;
                    pad1 = pad;
                    if (m_obj28e8 != nullptr) sub_1404e94c0(m_obj28e8);
                }
            }
        }
        if (pad1 < 0) return;
    }
    if (pad2 < 0) {
        if (m_two_player434 != 0) {
            sub_1405e2390(this, 1);
            if (m_fallback27f4 != 0) g_sel_sys_8150->m_unk10 = 0;
            g_sel_sys_8160->Func2EE750(0, 1);
            pad2 = sub_1402eefb0(0x800000);
            if (pad2 >= 0) {
                if (pads->m_pad8d0 != pad2) {
                    pads->Func2F4650(1, pad2);
                    m_fallback27f8 = 0;
                    account->SetPadIndex(pad2);
                }
            } else {
                pad2 = sub_1402eda00(0x39);
                if (pad2 >= 0 && pads->m_pad8d0 != pad2) {
                    pads->Func2F4650(1, pad2);
                    m_fallback27f8 = 1;
                    account->SetPadIndex(pad2);
                }
            }
        }
        if (m_two_player434 == 0) {
            if (m_fallback27f4 != 0) {
                g_sel_sys_8150->m_unk10 = 1;
                g_sel_sys_8160->Func2EE750(0, 0);
            } else {
                g_sel_sys_8150->m_unk10 = 0;
                g_sel_sys_8160->Func2EE780(pads->m_pad8d0);
            }
        }
        if (m_pad27f0 != pad1) {
            m_pad27f0 = pad1;
            sub_1402c82a0(this, 6, pad1 >= 0);
            if (m_obj28e8 != nullptr) sub_1404e94c0(m_obj28e8);
        }
    } else {
        if (m_two_player434 != 0) {
            if (m_fallback27f8 != 0) {
                g_sel_sys_8150->m_unk10 = 1;
                g_sel_sys_8160->Func2EE750(0, 0);
            } else {
                g_sel_sys_8150->m_unk10 = 0;
                g_sel_sys_8160->Func2EE780(pads->m_pad8e4);
            }
        }
        if (m_pad2804 != pad2) {
            m_pad2804 = pad2;
            sub_1402c82a0(this, 6, pad2 >= 0);
            if (m_obj28e8 != nullptr) sub_1404e94c0(m_obj28e8);
        }
    }
}

void SelectCharacter::vf02(void* job_arg) {
    Job::HandlePrefix* job = static_cast<Job::HandlePrefix*>(job_arg);
    SelectCharacter* target = static_cast<SelectCharacter*>(job->GetTarget());
    if (!target) return;
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(m_priority6c);
    device->ApplyPriority();
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    if (context != nullptr) {
        if (!sub_14066d5a0(target)) {
            if (target->m_obj28e0 != nullptr) target->m_obj28e0->vf11(context);
            target->OggyBase::vf11(context);
            if (target->m_guide28d8 != nullptr) target->m_guide28d8->vf11(context);
            if (target->m_option28f0 != nullptr && !sub_14066d5a0(target->m_option28f0)) {
                target->m_option28f0->vf11(context);
            }
        }
        if (target->m_obj28e8 != nullptr && !sub_14066d5a0(target->m_obj28e8)) {
            target->m_obj28e8->vf11(context);
        }
    }
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    device->PopPriority();
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
