#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <map>

namespace XG {
namespace Game {
namespace Menu {

class OptionHudPoly {
public:
    virtual ~OptionHudPoly() {}
};

struct OptionHudStr {
    ~OptionHudStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct OptionHudSub20 {
    ~OptionHudSub20();  // sub_1401b9fe0
    unsigned char m_data[0x20];
};

struct OptionHudSub458 {
    ~OptionHudSub458();  // sub_1406a0400
    std::wstring GetText() const;  // observed callback0x1406a0ea0
    void Reset();                 // observed callback0x1406a1230
    unsigned char m_data[0x08];
};

struct OptionHudSub460 {
    ~OptionHudSub460();  // sub_14069c160
    unsigned char m_data[0x14];
};

struct OptionHudSub708 {
    ~OptionHudSub708();  // sub_14066fec0, external container cleanup ABI only
    unsigned char m_data[0x18];
};

struct OptionHudSub740 {
    ~OptionHudSub740();  // sub_14066fde0
    unsigned char m_data[0x10];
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

extern int g_menu_opt_state_cf0c;          // dat_14158cf0c
extern int g_menu_opt_state_cf08;          // dat_14158cf08
extern OptionSaveSys* g_option_sys_8310;   // dat_141568310
extern OptionSoundSys* g_option_sound_81f0;// dat_1415681f0
extern OptionVoiceSys* g_option_voice_81e8;// dat_1415681e8
extern OptionSys8150* g_option_sys_8150;   // dat_141568150
extern OptionSys8160* g_option_sys_8160;   // dat_141568160
extern const float g_option_vol_table[];   // dat_1410e1c38

void sub_140361d00(void* handle, int fade_ms);
void sub_140363bf0(void* handle);
void OptionFunc2EE140(int arg);  // sub_1402ee140

class MenuOption;

class MenuOptionHud : public OggyBaseSe {
public:
    // Inferred constructor ABI from MenuOption allocation; source spelling unknown.
    explicit MenuOptionHud(MenuOption* owner);  // 0x14066e630
    virtual ~MenuOptionHud();
    void vf04() override;
    void vf12() override;
    void vf13(const OggyEventPrefix* event) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;

private:
    void Func66D830(int arg1, int arg2);  // sub_14066d830

    // Observed string key at node+0x20 and 16-byte adjusted callback at +0x40.
    typedef void (MenuOptionHud::*EventCallback)(const OggyEventPrefix*);
    static_assert(sizeof(EventCallback) == 16, "observed callback ABI");
    std::map<std::string, EventCallback> m_map1f0; // +0x1f0
    OptionHudStr m_arr200[15];      // +0x200
    unsigned char m_pad3e0[0x78];   // +0x3e0
    OptionHudSub458 m_sub458;       // +0x458
    OptionHudSub460 m_sub460;       // +0x460
    int m_unk474;                   // +0x474
    unsigned char m_pad478[0x118];  // +0x478
    OptionHudSub20 m_sub590;        // +0x590
    unsigned char m_pad5b0[0x20];   // +0x5b0
    OptionHudStr m_arr5d0[2];       // +0x5d0
    void* m_unk610;                 // +0x610
    void* m_snd618;                 // +0x618
    unsigned char m_pad620[0xa0];   // +0x620
    std::uintptr_t m_ui_member6c0;  // +0x6c0, borrowed UI lookup handle
    unsigned char m_pad6c8[0x10];   // +0x6c8
    std::uintptr_t m_ui_member6d8;  // +0x6d8, borrowed UI lookup handle
    unsigned char m_pad6e0[0x08];   // +0x6e0
    OptionHudPoly* m_obj6e8;        // +0x6e8
    OptionHudPoly* m_obj6f0;        // +0x6f0
    unsigned char m_pad6f8[0x10];   // +0x6f8
    OptionHudSub708 m_sub708;       // +0x708
    OptionHudPoly* m_obj720;        // +0x720
    OptionHudPoly* m_obj728;        // +0x728
    MenuOption* m_owner730;         // +0x730, constructor stores its second argument
    int m_unknown738;              // +0x738, initialized to -1
    int m_unknown73c;              // +0x73c, initialized to 0
    OptionHudSub740 m_sub740;       // +0x740
    // Complete allocation view only. This may continue the preceding subobject;
    // original member boundaries, ownership and alignment remain unrecovered.
    unsigned char m_unrecovered750[0x110];
};
static_assert(sizeof(MenuOptionHud) == 0x860, "observed HUD allocation");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
