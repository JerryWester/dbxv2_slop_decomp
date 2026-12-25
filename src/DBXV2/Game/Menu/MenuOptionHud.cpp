#include "Game/Menu/MenuOptionHud.h"
#include <cstring>
#include "Afx/IFramework.h"
#include "Drv/Drv.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Common/InputMgr.h"
#include "Game/Common/Pad/CSystem.h"
#include "Game/Common/StringUtil.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Lobby/CControlAdaptor.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include "Game/SystemResourceManager.h"

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);  // 0x140158980
extern template basic_string<char>& basic_string<char>::assign(const char*, size_t);     // 0x140041b20
}

namespace XG {
namespace Game {
extern SystemResourceManager* g_141568308;
namespace Common {
namespace System {
// Width and height that the settings file keeps.
struct SettingSize {
    int width;
    int height;
};
void sub_1402f5150(const SettingSize* size);     // stores it
void sub_1402f5100(Afx::Profile* profile);       // writes it to the profile
}
}
namespace Sound {
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity, void* listener, void* forward,
                     float fade_time, int block, int flag0, int flag1);  // 0x1403638f0
void StopBankType(int bank_type, int release_ms);                        // 0x140364060
Handle* CreateHandle(int cue, int keep_playing);                         // 0x140362760
}
namespace Battle { namespace Core {
extern MainSystem* g_1415681c0;
}}
namespace Menu {
extern Common::InputMgr* g_141568158;
extern bool dat_14158cf10;                              // help text needs a reset
extern const wchar_t* const g_option_text_keys_1414bfae8[];  // patterns of the message names
extern const int g_menu_event_cues_1410e0b28[];
int sub_1402b9ad0();  // GUESS: 0 for the Japanese voices

// Table of the samples, see SystemResourceManager::GetFile26. GUESS: names.
struct OptionSample {
    int unknown00;
    int cue;
    int lobby_music;
};
int sub_14085f280(const void* table, int group);                             // number of samples
const OptionSample* sub_14085f210(const void* table, int group, int index);
int sub_14085f1e0(const OptionSample* sample);                               // the bank, -1 = none

const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);

namespace {
// Pages with the number in dat_14158cf08.
enum {
    kPageNone = 0,
    kPageController = 1,
    kPageSound = 3,
    kPageBgm = 8,        // the four lists with samples
    kPageBgm2 = 9,
    kPageBgm3 = 10,
    kPageBgm4 = 11,
};
enum { kStateNone = 0, kStateDecided = 1, kStateChanged = 2, kStateCanceled = 3 };
enum { kPlaceLobby = 0, kPlaceBattle = 1, kPlaceTitle = 2, kPlacePause = 3, kPlaceStory = 4 };

// The numbers that the movie gives to a callback.
struct OptionEvent {
    OggyEventPrefix first;
    struct Number {
        unsigned char unknown00[0x18];
        double value;
    } more[4];

    int GetFirst() const { return static_cast<int>(first.first_number); }
    int Get(int index) const { return static_cast<int>(more[index - 1].value); }
};
static_assert(offsetof(OptionEvent, more[0].value) == 0x48, "observed stride 0x20");

inline void SetNumber(Common::OggyUiNumberPrefix& argument, int value) {
    argument.type = 4;
    argument.number = value;
}
}  // namespace

void MenuOptionHud::vf13(const OggyEventPrefix*) {
    if (m_obj728 == nullptr) {
        g_menu_opt_state_cf0c = 3;
        if (m_unk474 == 0) Func66D830(1, 1);
    }
}

void MenuOptionHud::vf14(const OggyEventPrefix*) {
    g_menu_opt_state_cf0c = 1;
}

void MenuOptionHud::vf15(const OggyEventPrefix*) {
    int state = g_menu_opt_state_cf0c;
    if (m_obj728 == nullptr) state = 2;
    g_menu_opt_state_cf0c = state;
}

void MenuOptionHud::vf17(const OggyEventPrefix* event) {
    // Only the event's leading name pointer is needed here.
    const char* name;
    std::memcpy(&name, event, sizeof(name));
    const auto found = m_map1f0.find(std::string(name));
    if (found != m_map1f0.end()) {
        (this->*found->second)(event);
    }
}

void MenuOptionHud::vf04() {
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
}

void MenuOptionHud::vf11(Eva::EmDrawContext* context) {
    OggyBase::vf11(context);
    if (m_list6f0 != nullptr) m_list6f0->vf11(context);
    if (m_dialog6e8 != nullptr) m_dialog6e8->vf11(context);
    if (m_obj720 != nullptr) m_obj720->vf11(context);
    if (m_obj728 != nullptr) m_obj728->vf11(context);
    m_sub850->sub_1406998a0(context);
}

void MenuOptionHud::vf12() {
    Common::OggyUiPrefix* ui = m_ui40;
    ui->interface->set_member(ui, m_exit6c0, nullptr, 0, nullptr);
    ui->interface->set_member(ui, m_request_data6d8, nullptr, 0, nullptr);
}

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

    if (m_dialog6e8 != nullptr) {
        delete m_dialog6e8;
        m_dialog6e8 = nullptr;
    }
    if (m_list6f0 != nullptr) {
        delete m_list6f0;
        m_list6f0 = nullptr;
    }
    if (m_obj720 != nullptr) {
        delete m_obj720;
        m_obj720 = nullptr;
    }

    m_bgm610 = nullptr;
    if (m_sample618 != nullptr) {
        m_sample618->StopWithReleaseTime(500);
        sub_140363bf0(m_sample618);
        m_sample618 = nullptr;
    }

    OptionFunc2EE140(0);
    g_option_sys_8150->m_unk10 = 1;
    g_option_sys_8160->Func2EE750(1, 0);

    if (m_obj728 != nullptr) {
        delete m_obj728;
        m_obj728 = nullptr;
    }
}

void MenuOptionHud::SetPage(int page) { g_menu_opt_state_cf08 = page; }

void MenuOptionHud::RequestData() {
    Common::OggyUiPrefix* ui = m_ui40;
    m_controller5b0 = 0;
    ui->interface->set_member(ui, m_end6b8, nullptr, 0, nullptr);
    ui->interface->set_member(ui, m_request_data6d8, nullptr, 0, nullptr);
}

void MenuOptionHud::FadeEnd() {
    m_ui40->interface->set_member(m_ui40, m_fade_end6d0, nullptr, 0, nullptr);
}

int MenuOptionHud::GetGuide() const {
    const int page = g_menu_opt_state_cf08;
    switch (page) {
    case 1:
        return 196;
    case 5:
        return 90;
    case 7:
        return 5;
    default:
        return page == 6 || page == 7 ? 104 : 93;
    }
}

void MenuOptionHud::GetValues(OptionValues* values) const { *values = m_values; }

const wchar_t* MenuOptionHud::GetText(const wchar_t* key) { return sub_14066d170(this, key, 1, 0); }

int MenuOptionHud::IsDecided() const { return g_menu_opt_state_cf0c == kStateDecided; }

int MenuOptionHud::IsCanceled() const { return g_menu_opt_state_cf0c == kStateCanceled; }

int MenuOptionHud::IsControllerChanged() { return m_sub460.IsChanged(); }

int MenuOptionHud::IsWaiting() const {
    int is_waiting = g_menu_opt_state_cf0c == kStateChanged;
    if (m_list6f0 != nullptr) is_waiting = is_waiting || m_list6f0->GetMenuFlag2();
    return is_waiting;
}

int MenuOptionHud::IsVoiceEnglish() { return sub_1402b9ad0() != 0; }

void MenuOptionHud::UpdatePlay() {
    m_ui40->interface->set_member(m_ui40, m_update_play6b0, nullptr, 0, nullptr);
}

void MenuOptionHud::OnChangeInputDevice() {
    if (g_menu_opt_state_cf08 == kPageController) {
        g_menu_opt_state_cf0c = kStateChanged;
        dat_14158cf10 = true;
    }
}

void MenuOptionHud::ResetController() { m_sub460.sub_14069cb20(); }

void MenuOptionHud::ResetState() { g_menu_opt_state_cf0c = kStateNone; }

void MenuOptionHud::ApplySettings() {
    Common::System::SettingSize size;
    size.width = m_values.width18;
    size.height = m_values.height1a;
    Common::System::sub_1402f5150(&size);
    Common::System::sub_1402f5100(Afx::IFramework::GetInstance()->DoGetProfile());
    Afx::IFramework::GetInstance()->vf40();
    m_sub458.SetDefault(size.width != 0);
    Common::InputMgr* input = g_141568158;
    input->ApplyPlayerSettings();
    input->ApplyDefaultSettings();
}

void MenuOptionHud::SetValues(const OptionValues& values) {
    m_values = values;
    m_values46c[0] = values.values00[0];
    m_values46c[1] = values.values00[1];
    m_values46c[2] = values.values00[2];
    m_values46c[3] = values.values00[3];
    m_value468 = values.value22;
}

void MenuOptionHud::SetButtonGuide(ButtonGuide* guide) { m_guide6f8 = guide; }

void MenuOptionHud::SetBgmHandle(Sound::Handle* handle) { m_bgm610 = handle; }

void MenuOptionHud::UpdateStop() {
    m_ui40->interface->set_member(m_ui40, m_update_stop6a8, nullptr, 0, nullptr);
}

void MenuOptionHud::OnControllerSet(const OggyEventPrefix* event) {
    const OptionEvent* numbers = reinterpret_cast<const OptionEvent*>(event);
    m_sub458.AskInput(numbers->GetFirst(), numbers->Get(1), numbers->Get(2), numbers->Get(3), numbers->Get(4));
}

void MenuOptionHud::OnControllerCheck(const OggyEventPrefix* event) {
    const OptionEvent* numbers = reinterpret_cast<const OptionEvent*>(event);
    m_sub458.AskDefault(numbers->GetFirst(), numbers->Get(1), numbers->Get(2), numbers->Get(3));
}

void MenuOptionHud::OnControllerSelect(const OggyEventPrefix* event) {
    const OptionEvent* numbers = reinterpret_cast<const OptionEvent*>(event);
    m_sub458.Show(numbers->GetFirst(), numbers->Get(1));
    m_controller5b0 = numbers->Get(1);
}

void MenuOptionHud::OnVolumeSample(const OggyEventPrefix*) {
    if (g_menu_opt_state_cf08 == kPageSound && m_controller5b0 == 2) {
        Sound::StopBankType(0, 0);
        if (m_unk474 == kPlaceTitle && m_unknown5b4 != 0) {
            Sound::CreateAndPlayCue(0x19d, 1, -1, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
        } else {
            Sound::CreateAndPlayCue(0x19c, 1, -1, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
        }
    }
}

const wchar_t* MenuOptionHud::MakeTextKey(unsigned int kind, int first, int second) {
    m_text_key590 = g_option_text_keys_1414bfae8[kind];
    wchar_t digits[5];
    Common::FormatString(digits, 5, L"%02d", first);
    m_text_key590[8] = digits[0];
    m_text_key590[9] = digits[1];
    Common::FormatString(digits, 5, L"%03d", second);
    m_text_key590[11] = digits[0];
    m_text_key590[12] = digits[1];
    m_text_key590[13] = digits[2];
    return m_text_key590.c_str();
}

MenuOption* MenuOptionHud::GetOwner() const { return m_owner730; }

void MenuOptionHud::FindFunctions() {
    Common::OggyUiPrefix* ui = m_ui40;
    m_initialize620 = ui->interface->lookup(ui, "Initialize");
    m_regist_button628 = ui->interface->lookup(ui, "RegistButton");
    m_regist_item630 = ui->interface->lookup(ui, "RegistItem");
    m_regist_item_value638 = ui->interface->lookup(ui, "RegistItemValue");
    m_regist_default_item_value640 = ui->interface->lookup(ui, "RegistDefaultItemValue");
    m_regist_default_item_value_additional648 = ui->interface->lookup(ui, "RegistDefaultItemValueAdditional");
    m_regist_default_button660 = ui->interface->lookup(ui, "RegistDefaultButton");
    m_add_spin_text668 = ui->interface->lookup(ui, "AddSpinText");
    m_set_button_text670 = ui->interface->lookup(ui, "SetButtonText");
    m_data_sync680 = ui->interface->lookup(ui, "DataSync");
    m_regist_controller688 = ui->interface->lookup(ui, "RegistController");
    m_regist_icon690 = ui->interface->lookup(ui, "RegistIcon");
    m_regist_controller_text698 = ui->interface->lookup(ui, "RegistControllerText");
    m_init_controllers_count650 = ui->interface->lookup(ui, "InitControllersCount");
    m_init_controller658 = ui->interface->lookup(ui, "InitController");
    m_start6a0 = ui->interface->lookup(ui, "Start");
    m_update_stop6a8 = ui->interface->lookup(ui, "UpdateStop");
    m_update_play6b0 = ui->interface->lookup(ui, "UpdatePlay");
    m_end6b8 = ui->interface->lookup(ui, "End");
    m_exit6c0 = ui->interface->lookup(ui, "Exit");
    m_change_spin_text678 = ui->interface->lookup(ui, "ChangeSpinText");
    m_fade_start6c8 = ui->interface->lookup(ui, "FadeStart");
    m_fade_end6d0 = ui->interface->lookup(ui, "FadeEnd");
    m_request_data6d8 = ui->interface->lookup(ui, "RequestData");
    m_button_visible6e0 = ui->interface->lookup(ui, "ButtonVisible");
}

void MenuOptionHud::ShowStickPage() {
    const int value = m_values.value22;
    RegistButton(0, 3, value, value, value, 1, sub_14066d170(this, MakeTextKey(0, 4, 0), 0, 0), -1);
    const int default_value = m_defaults41c.value22;
    RegistDefaultButton(0, default_value, default_value, default_value);
    m_dialog6e8 = XG_NEW CmnDialog();
    if (m_dialog6e8 != nullptr) {
        m_dialog6e8->Open(1, sub_14066d170(this, L"OPT_DLG_00_002", 0, 0), 0, nullptr, nullptr, 0, -1, -1);
    }
}

void MenuOptionHud::ShowControllerPage() {
    m_sub458.Initialize(m_ui40);
    m_sub458.Register();
}

int MenuOptionHud::PlaySample(int index) {
    if (index <= 0) return 0;
    int group;
    switch (g_menu_opt_state_cf08) {
    case kPageBgm:
        group = 0;
        break;
    case kPageBgm2:
        group = 1;
        break;
    case kPageBgm3:
        group = 2;
        break;
    case kPageBgm4:
        group = 3;
        break;
    default:
        group = 1;
        break;
    }
    const void* table = g_141568308->GetFile26();
    if (table == nullptr) return 0;
    if (index >= sub_14085f280(table, group)) return 0;
    const OptionSample* sample = sub_14085f210(table, group, index);
    const int cue = sample->cue;
    const int bank = sub_14085f1e0(sample);
    const int lobby_music = sample->lobby_music;
    if (cue <= -1 || bank <= -1) return 0;
    switch (m_unk474) {
    case kPlaceLobby:
        Lobby::CControlAdaptor::GetInstance()->sub_1403b1b30(lobby_music);
        break;
    case kPlaceBattle:
        Battle::Core::g_1415681c0->StartBgm(index, 1, 0);
        break;
    case kPlaceTitle:
        Sound::StopBankType(1, 500);
        Sound::CreateAndPlayCue(bank, cue, 0, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
        break;
    case kPlacePause:
        if (m_sample618 != nullptr) {
            m_sample618->StopWithReleaseTime(500);
            sub_140363bf0(m_sample618);
        } else {
            m_bgm610->StopWithReleaseTime(500);
        }
        m_sample618 = Sound::CreateHandle(bank, 0);
        m_sample618->PlayCue(cue, 0, 0, 0, 0);
        break;
    case kPlaceStory:
        Common::FadeToSoundCue(bank, cue, 500);
        break;
    }
    m_is_sample_played5c8 = 1;
    return 1;
}

void MenuOptionHud::RegistDefaultButton(int button, int maximum, int value, int unknown) {
    Common::OggyUiNumberPrefix arguments[4];
    SetNumber(arguments[0], button);
    SetNumber(arguments[1], maximum);
    SetNumber(arguments[2], value);
    SetNumber(arguments[3], unknown);
    m_ui40->interface->set_member(m_ui40, m_regist_default_button660, nullptr, 4, arguments);
}

void MenuOptionHud::RegistButton(int button, int kind, int count, int maximum, int value, int is_enabled,
                                 const wchar_t* text, int name) {
    Common::OggyUiPrefix* ui = m_ui40;
    Common::OggyUiNumberPrefix arguments[8];
    SetNumber(arguments[0], button);
    SetNumber(arguments[1], kind);
    if (text == nullptr) {
        const wchar_t* key = MakeTextKey(0, g_menu_opt_state_cf08, name != -1 ? name : button);
        arguments[2].type = 6;
        arguments[2].wide_string = sub_14066d170(this, key, 1, 0);
        arguments[2].length = static_cast<int>(std::wcslen(sub_14066d170(this, key, 1, 0)));
    } else {
        arguments[2].type = 6;
        arguments[2].wide_string = text;
        arguments[2].length = static_cast<int>(std::wcslen(text));
    }
    SetNumber(arguments[3], count);
    SetNumber(arguments[4], maximum);
    SetNumber(arguments[5], value);
    arguments[6].type = 3;
    arguments[6].word = is_enabled;
    SetNumber(arguments[7], 0);
    ui->interface->set_member(ui, m_regist_button628, nullptr, 8, arguments);
}

void MenuOptionHud::UpdateList(float elapsed) {
    if (m_list6f0 == nullptr) return;
    const Drv::Pad::Input& input = Common::Pad::GetInput(m_pad5bc);
    int selected = m_list6f0->GetSelected();
    if (selected <= -1 && m_first_row5b8 != -1) selected = m_first_row5b8;
    const int row = selected > -1 ? selected : 0;
    const int sample = m_rows708.m_first[row].value;
    const int is_playable = m_rows708.m_first[row].is_playable;
    switch (g_menu_opt_state_cf08) {
    case kPageBgm:
    case kPageBgm2:
    case kPageBgm3:
    case kPageBgm4:
        if ((input.pressed & 0x80000) != 0 || Drv::Keybd::IsKeyDown(0xcf)) {
            if (is_playable && PlaySample(sample)) {
                static_cast<Sound::Handle*>(m_se_fields.service_handle)
                    ->PlayCue(g_menu_event_cues_1410e0b28[0], 0, 0, 0, 0);
            }
        }
        if (m_guide6f8 != nullptr) {
            if (is_playable) {
                m_guide6f8->SetGuide(157, 0, 0);
            } else {
                m_guide6f8->SetGuide(104, 0, 0);
            }
        }
        m_list6f0->vf09(elapsed);
        if (m_list6f0->GetMenuFlag2()) {
            const int page = g_menu_opt_state_cf08;
            if (page == kPageBgm) {
                m_values.samples26[0] = static_cast<short>(sample);
            } else if (page == kPageBgm2) {
                m_values.samples26[1] = static_cast<short>(sample);
            } else if (page == kPageBgm3) {
                m_values.samples26[2] = static_cast<short>(sample);
            } else if (page == kPageBgm4) {
                m_values.samples26[3] = static_cast<short>(sample);
            }
        }
        if (m_list6f0->IsSuspended()) {
            m_first_row5b8 = -1;
            m_is_list_closed5c4 = 1;
            if (m_list6f0 != nullptr) {
                delete m_list6f0;
                m_list6f0 = nullptr;
            }
            g_menu_opt_state_cf08 = kPageNone;
        }
        m_ui40->interface->set_slot29(m_ui40, m_list6f0 == nullptr);
        break;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
