#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Menu/OptionList.h"
#include "XG/Heap.h"
#include <map>

namespace XG {
namespace Game {
namespace Sound {
class Handle;
}
namespace Menu {
class ButtonGuide;
class CmnDialog;

struct OptionHudStr {
    ~OptionHudStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct OptionKeyConfig;
class MenuOptionHud;

// The page of the controller, see OptionKeyConfig.h.
struct OptionHudSub458 {
    ~OptionHudSub458();  // sub_1406a0400
    int GetDeviceNum() const;     // 0x1406a0e70
    std::wstring GetText() const;  // observed callback0x1406a0ea0
    void Reset();                 // observed callback0x1406a1230
    void Quit();                  // 0x1406a1240, asks first when something was changed
    void Update();                // 0x1406a3250
    // GUESS: names.
    bool Initialize(Common::OggyUiPrefix* ui);  // 0x1406a0ed0, finds the functions of the movie
    void SetDefault(bool is_default);           // 0x1406a18f0, saves with this mark
    void Show(int device, int place);           // 0x1406a1920, makes the text of an action
    void Register();                            // 0x1406a1dd0, gives the movie all devices and their keys
    void AskInput(int device, int player, int kind, int number, int entry);  // 0x1406a2eb0
    void AskDefault(int device, int player, int third, int fourth);          // 0x1406a3090
    OptionKeyConfig* m_config;
};

// The option values as the pages use them; MenuOptionValues of MenuOption is
// the same block. GUESS: names, from the pages that show them.
struct OptionValues {
    short values00[4];   // +0x00, copied for the page of the controller
    short values08[4];
    short unknown10[2];
    short unknown14[2];
    short width18;       // +0x18, both for the settings file
    short height1a;
    short unknown1c[3];
    short value22;       // +0x22
    short unknown24;
    short samples26[4];  // +0x26, chosen row of the pages 8 to 11
    short unknown2e[7];
};
static_assert(sizeof(OptionValues) == 0x3c, "copied as one block");

struct OptionDisplayConfig;

// The page of the display settings, see OptionDisplayConfig.h.
struct OptionHudSub460 {
    explicit OptionHudSub460(MenuOptionHud* owner);  // 0x14069c070
    ~OptionHudSub460();                              // 0x14069c160
    // GUESS: names.
    bool IsChanged() const;                          // 0x14069c610
    void Update();                                   // 0x14069f500
    void sub_14069cb20();
    OptionDisplayConfig* m_config;
};

// The rows of an OptionListContents, a std::vector<OptionListItem>.
struct OptionHudSub708 {
    ~OptionHudSub708();  // sub_14066fec0, external container cleanup ABI only
    OptionListItem* m_first;
    OptionListItem* m_last;
    OptionListItem* m_end;
};

// What the page of the controller needs to convert the settings of a pad, see
// GetPadValue in OptionKeyConfig.cpp. The members between are not recovered.
struct OptionHudSub740 {
    ~OptionHudSub740();  // sub_14066fde0
    int m_input_num00;            // of a pad, 0x18: 16 buttons and 8 directions of axes
    unsigned char m_unrecovered04[0x104];
    int m_direction108;           // next direction of an axis to convert
    int m_pad10c;
};

struct OptionSaveData {
    unsigned char GetByte(int idx);  // sub_140832790
};

struct OptionSaveSys {
    OptionSaveData* GetSaveData();  // shared_vfunc_14004B9B0
};

struct OptionSoundSys {
    void SetVolume(int channel, float vol);  // nt_sound_140363F90
    void Func364350(int id);                 // sub_140364350
};

struct OptionVoiceSys {
    int Func2FA000();            // sub_1402fa000
    void Func2FA250(float vol);  // sub_1402fa250
};

struct OptionSys8150 {
    unsigned char m_pad00[0x10];
    int m_unk10;
};

struct OptionSys8160 {
    void Func2EE750(int arg1, int arg2);  // sub_1402ee750
};

struct OptionHudSub850 {
    void sub_1406998a0(Eva::EmDrawContext* context);  // draws it
};

extern int g_menu_opt_state_cf0c;          // dat_14158cf0c
extern int g_menu_opt_state_cf08;          // dat_14158cf08
extern OptionSaveSys* g_option_sys_8310;   // dat_141568310
extern OptionSoundSys* g_option_sound_81f0;// dat_1415681f0
extern OptionVoiceSys* g_option_voice_81e8;// dat_1415681e8
extern OptionSys8150* g_option_sys_8150;   // dat_141568150
extern OptionSys8160* g_option_sys_8160;   // dat_141568160
extern const float g_option_vol_table[];   // dat_1410e1c38

void sub_140363bf0(void* handle);
void OptionFunc2EE140(int arg);  // sub_1402ee140

class MenuOption;

class MenuOptionHud : public OggyBaseSe {
    friend struct OptionKeyConfig;
    friend struct OptionHudSub458;
    friend struct OptionDisplayConfig;

public:
    // Inferred constructor ABI from MenuOption allocation; source spelling unknown.
    explicit MenuOptionHud(MenuOption* owner);  // 0x14066e630
    virtual ~MenuOptionHud();
    void vf04() override;
    void vf11(Eva::EmDrawContext* context) override;
    void vf12() override;
    void vf13(const OggyEventPrefix* event) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf16(const OggyEventPrefix* event) override { OggyBaseSe::vf16(event); }
    void vf17(const OggyEventPrefix* event) override;

    // GUESS: names. MenuOption calls the first group.
    static int IsVoiceEnglish();                  // 0x140670f00
    static void OnChangeInputDevice();            // 0x140670f50
    void SetPage(int page);                       // 0x140670510, 0 = none
    void RequestData();                           // 0x140670870, ends the page and asks for its values
    void FadeEnd();                               // 0x1406708e0
    int GetGuide() const;                         // 0x140670ab0, number for the ButtonGuide
    void GetValues(OptionValues* values) const;   // 0x140670af0
    const wchar_t* GetText(const wchar_t* key);   // 0x140670b30
    int IsDecided() const;                        // 0x140670e30
    int IsCanceled() const;                       // 0x140670e40
    int IsControllerChanged();                    // 0x140670e50
    int IsWaiting() const;                        // 0x140670ec0
    void UpdatePlay();                            // 0x140670f20
    void ResetController();                       // 0x140670f70
    void ResetState();                            // 0x140670f80
    void ApplySettings();                         // 0x140670f90
    void SetValues(const OptionValues& values);   // 0x140671020
    void SetButtonGuide(ButtonGuide* guide);      // 0x140671090
    void SetBgmHandle(Sound::Handle* handle);     // 0x1406710a0
    void UpdateStop();                            // 0x140671120
    MenuOption* GetOwner() const;                 // 0x140672020

private:
    void Func66D830(int arg1, int arg2);  // sub_14066d830

    // Observed string key at node+0x20 and 16-byte adjusted callback at +0x40.
    typedef void (MenuOptionHud::*EventCallback)(const OggyEventPrefix*);
    static_assert(sizeof(EventCallback) == 16, "observed callback ABI");

    // Callbacks of the movie, entered in m_map1f0 by the constructor.
    void OnControllerSet(const OggyEventPrefix* event);     // 0x140671900
    void OnControllerCheck(const OggyEventPrefix* event);   // 0x1406719b0
    void OnControllerSelect(const OggyEventPrefix* event);  // 0x140671a00
    void OnVolumeSample(const OggyEventPrefix* event);      // 0x140671a40

    // Fills in the name of a message: a page and two numbers.
    const wchar_t* MakeTextKey(unsigned int kind, int first, int second);  // 0x140671f20
    void FindFunctions();                                                  // 0x140672030
    void ShowStickPage();                                                  // 0x1406725d0
    void ShowControllerPage();                                             // 0x140672870
    int PlaySample(int index);                                             // 0x1406734e0
    void RegistDefaultButton(int button, int maximum, int value, int unknown);  // 0x140673760
    // Without a text of its own the button gets the one of `name`, or of `button`.
    void RegistButton(int button, int kind, int count, int maximum, int value, int is_enabled,
                      const wchar_t* text, int name);  // 0x140673820
    void UpdateList(float elapsed);                    // 0x140674770
    std::map<std::string, EventCallback> m_map1f0; // +0x1f0
    OptionHudStr m_arr200[15];      // +0x200
    OptionValues m_values;          // +0x3e0
    OptionValues m_defaults41c;     // +0x41c
    OptionHudSub458 m_sub458;       // +0x458
    OptionHudSub460 m_sub460;       // +0x460
    int m_value468;                 // +0x468, both from SetValues
    short m_values46c[4];           // +0x46c
    int m_unk474;                   // +0x474, where the menu runs: 0 in the lobby, 1 in a battle
    unsigned char m_pad478[0x118];  // +0x478
    std::wstring m_text_key590;     // +0x590, see MakeTextKey
    int m_controller5b0;            // +0x5b0, second number of the last selection
    int m_unknown5b4;               // +0x5b4
    int m_first_row5b8;             // +0x5b8, -1 = none
    int m_pad5bc;                   // +0x5bc
    int m_unknown5c0;
    int m_is_list_closed5c4;        // +0x5c4
    int m_is_sample_played5c8;      // +0x5c8
    int m_unknown5cc;
    OptionHudStr m_arr5d0[2];       // +0x5d0
    Sound::Handle* m_bgm610;        // +0x610, belongs to the caller
    Sound::Handle* m_sample618;     // +0x618
    // Functions of the movie, see FindFunctions.
    std::uintptr_t m_initialize620;
    std::uintptr_t m_regist_button628;
    std::uintptr_t m_regist_item630;
    std::uintptr_t m_regist_item_value638;
    std::uintptr_t m_regist_default_item_value640;
    std::uintptr_t m_regist_default_item_value_additional648;
    std::uintptr_t m_init_controllers_count650;
    std::uintptr_t m_init_controller658;
    std::uintptr_t m_regist_default_button660;
    std::uintptr_t m_add_spin_text668;
    std::uintptr_t m_set_button_text670;
    std::uintptr_t m_change_spin_text678;
    std::uintptr_t m_data_sync680;
    std::uintptr_t m_regist_controller688;
    std::uintptr_t m_regist_icon690;
    std::uintptr_t m_regist_controller_text698;
    std::uintptr_t m_start6a0;
    std::uintptr_t m_update_stop6a8;
    std::uintptr_t m_update_play6b0;
    std::uintptr_t m_end6b8;
    std::uintptr_t m_exit6c0;
    std::uintptr_t m_fade_start6c8;
    std::uintptr_t m_fade_end6d0;
    std::uintptr_t m_request_data6d8;
    std::uintptr_t m_button_visible6e0;
    CmnDialog* m_dialog6e8;         // +0x6e8
    OptionList* m_list6f0;          // +0x6f0
    ButtonGuide* m_guide6f8;        // +0x6f8, belongs to MenuOption
    int m_current700;               // +0x700, with the rows an OptionListContents
    OptionHudSub708 m_rows708;      // +0x708
    OggyBase* m_obj720;             // +0x720, drawn with the page
    CmnDialog* m_obj728;            // +0x728, of the page of the controller and others
    MenuOption* m_owner730;         // +0x730, constructor stores its second argument
    int m_unknown738;              // +0x738, initialized to -1
    int m_unknown73c;              // +0x73c, initialized to 0
    OptionHudSub740 m_sub740;       // +0x740
    OptionHudSub850* m_sub850;      // +0x850
    unsigned char m_unrecovered858[8];
};
static_assert(sizeof(MenuOptionHud) == 0x860, "observed HUD allocation");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
