#pragma once
#include "ao/Account.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/MenuOption.h"
#include "Game/Menu/OggyBaseSe.h"
#include "Game/System/UserLog.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

class SelectPoly {
public:
    virtual ~SelectPoly() {}
};

struct SelectColor {
    SelectColor() {}
    SelectColor(const SelectColor& other) : value(other.value) {}
    union {
        unsigned int value;
        struct {
            unsigned char r;
            unsigned char g;
            unsigned char b;
            unsigned char a;
        };
    };
};

struct SelectStr {
    ~SelectStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct SelectSub20 {
    ~SelectSub20();  // sub_1401b9fe0
    unsigned char m_data[0x20];
};

struct SelectSlot30 {
    ~SelectSlot30();  // sub_140263260
    unsigned char m_pad00[0x28];
    void* m_ptr28;
};

struct SelectSub370 {
    ~SelectSub370();  // sub_140209310
    unsigned char m_data[0x18];
};

struct SelectSub388 {
    ~SelectSub388();  // sub_1400f3920
    unsigned char m_data[0x18];
};

struct SelectSub3A0 {
    ~SelectSub3A0();  // 0x1400577f0
    unsigned char m_data[0x18];
};

struct SelectSys8300 {
    void Func4F6360(int arg);  // sub_1404f6360
};

struct SelectCamSys {
    void Func669700(float x, float y, float z);  // sub_140669700
    void Func668640();                           // sub_140668640
    void Func668700();                           // sub_140668700
    void Func668790();                           // nt_boot_and_camera_140668790

    unsigned char m_pad00[0x38];
    void* m_unk38;
};

struct SelectSys8240 {
    void Func27A070(void* ptr);  // nt_multi_accessory_14027A070
};

struct SelectSys8160 {
    void Func2EE750(int a, int b);  // sub_1402ee750
    void Func2EE780(int pad);       // sub_1402ee780
};

// GUESS: pad-assignment view of dat_141568158 (players 1 and 2).
struct SelectPadState {
    void Func2F4650(int player, int pad);  // sub_1402f4650
    unsigned char m_pad000[0x8c8];
    int m_pad8c8;                   // +0x8c8
    unsigned char m_pad8cc[0x04];
    int m_pad8d0;                   // +0x8d0 player 1 pad
    unsigned char m_pad8d4[0x10];
    int m_pad8e4;                   // +0x8e4 player 2 pad
};

struct SelectSys8150 {
    unsigned char m_pad00[0x10];
    int m_unk10;
};

struct SelectFadeSys {
    void Func7D760(int arg);                 // shared_vfunc_14007D760
    void Func2C52E0(SelectColor col);        // sub_1402c52e0
    void Func2C52F0(float sec);              // sub_1402c52f0
    void Func2C5330();                       // sub_1402c5330
};

struct SelectSoundSys {
    void Func364350(int id);  // sub_140364350
};

extern bool g_sel_chara_flag_c768;       // dat_14158c768
extern SelectSys8300* g_sel_sys_8300;    // dat_141568300
extern SelectCamSys* g_sel_cam_81d0;     // dat_1415681d0
extern SelectSys8240* g_sel_sys_8240;    // dat_141568240
extern SelectSys8160* g_sel_sys_8160;    // dat_141568160
extern SelectSys8150* g_sel_sys_8150;    // dat_141568150
extern SelectPadState* g_sel_pad_8158;   // dat_141568158
extern SelectFadeSys* g_sel_fade_8230;   // dat_141568230
extern SelectSoundSys* g_sel_sound_81f0; // dat_1415681f0

class SelectCharacter : public OggyBaseSe {
public:
    ~SelectCharacter() override;
    void vf02(Job::HandlePrefix* job) override;
    void vf09(float elapsed) override;
    void vf17(const OggyEventPrefix* event) override;

private:
    int Func66D580();         // sub_14066d580
    void Func2C7810();        // sub_1402c7810
    int Func2C7CD0(int arg);  // sub_1402c7cd0

    SelectSlot30 m_slots1f0[8];     // +0x1f0
    SelectSub370 m_sub370;          // +0x370
    SelectSub388 m_sub388;          // +0x388
    SelectSub3A0 m_sub3a0;          // +0x3a0
    unsigned char m_pad3b8[0x7c];   // +0x3b8
    int m_two_player434;            // +0x434
    unsigned char m_pad438[0x28];   // +0x438
    SelectSub20 m_sub460;           // +0x460
    SelectSub20 m_sub480;           // +0x480
    SelectSub20 m_sub4a0;           // +0x4a0
    SelectSub20 m_sub4c0;           // +0x4c0
    SelectStr m_arr4e0[8];          // +0x4e0
    SelectStr m_arr5e0[256];        // +0x5e0
    SelectStr m_arr25e0[2];         // +0x25e0
    SelectStr m_arr2620[14];        // +0x2620
    int m_unk27e0;                  // +0x27e0
    unsigned char m_pad27e4[0x08];  // +0x27e4
    int m_unk27ec;                  // +0x27ec
    int m_pad27f0;                  // +0x27f0 last player 1 pad
    int m_fallback27f4;             // +0x27f4
    int m_fallback27f8;             // +0x27f8
    unsigned char m_pad27fc[0x04];  // +0x27fc
    int m_unk2800;                  // +0x2800
    int m_pad2804;                  // +0x2804 last player 2 pad
    unsigned char m_pad2808[0x08];  // +0x2808
    SelectSub20 m_sub2810;          // +0x2810
    FesReceptionState m_fes2830;    // +0x2830
    SelectPoly* m_obj28d0;          // +0x28d0
    OggyBase* m_guide28d8;          // +0x28d8
    OggyBase* m_obj28e0;            // +0x28e0
    OggyBase* m_obj28e8;            // +0x28e8
    MenuOption* m_option28f0;       // +0x28f0
    int m_active28f8;               // +0x28f8
    int m_input28fc;                // +0x28fc
    int m_guide2900;                // +0x2900
    int m_cue2904;                  // +0x2904
    void* m_settings2908;           // +0x2908
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
