#pragma once
#include "Afx/IFramework.h"
#include "Eva/EmMath.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Battle/HudCutinKo.h"
#include "Game/Battle/HudCutinSspEnemy.h"
#include "Game/Battle/HudMessage.h"
#include "Game/Battle/HudOverLimit.h"
#include "Game/Battle/HudSub_05.h"
#include "Game/Battle/HudSub_07.h"
#include "Game/Battle/HudSub_09.h"
#include "Game/Battle/HudSub_11.h"
#include "Game/Battle/HudSub_12.h"
#include "Game/Battle/HudSub_13.h"
#include "Game/Battle/HudSub_14.h"
#include "Game/Battle/HudSub_20.h"
#include "Game/Battle/HudSub_21.h"
#include "Game/Battle/HudSub_22.h"
#include "Game/Battle/HudSub_34.h"
#include "Game/Battle/HudSub_39.h"
#include "Game/Battle/HudText.h"
#include "XG/Heap.h"
#include <string>

namespace XG {
namespace Game {
namespace Battle {

class IHudCockpitBase {
public:
    virtual ~IHudCockpitBase() {}
};

// One line of the battle display for a fighter. GUESS: only the members that
// the setters of HudCockpit show are named, by their offset.
struct HudSub_00 {  // dtor sub_1401b3fb0
    HudSub_00();
    ~HudSub_00();
    int m_value00;
    unsigned char m_unk04[0xbc];
    int m_valuec0;
    unsigned char m_unkc4[0x2c];
    int m_valuef0;
    int m_valuef4;
    int m_valuesf8[3];
    unsigned char m_unk104[0x0c];
    int m_value110;
    int m_value114;
    unsigned char m_unk118[0x98];
};
static_assert(sizeof(HudSub_00) == 0x1b0, "element size");
struct HudSub_01 {  // dtor sub_1401b3f90
    HudSub_01();
    ~HudSub_01();
    int m_index;
    std::wstring m_text;  // +0x08
    float m_value28;
    float m_value2c;
};
static_assert(sizeof(HudSub_01) == 0x30, "element size");
struct HudSub_02 { HudSub_02(); ~HudSub_02(); unsigned char m_data[0x3f0]; };  // sub_1401c51d0
struct HudSub_03 { HudSub_03(); ~HudSub_03(); unsigned char m_data[0x920]; };  // sub_1401e3e40
struct HudSub_04 { HudSub_04(); ~HudSub_04(); unsigned char m_data[0x110]; };  // sub_1401e3f50
struct HudSub_06 { HudSub_06(); ~HudSub_06(); unsigned char m_data[0x90]; };  // sub_1401ae080
struct HudSub_08 { HudSub_08(); ~HudSub_08(); unsigned char m_data[0x518]; };  // sub_1401cd0a0
struct HudSub_10 { HudSub_10(); ~HudSub_10(); unsigned char m_data[0x2a0]; };  // sub_1401ea650
struct HudSub_15 { HudSub_15(); ~HudSub_15(); unsigned char m_data[0x28]; };  // sub_1401b3fe0
typedef HudCutinSspEnemyManager HudSub_16;
typedef HudCutinKo HudSub_17;
// A narrow string (inline default construction, out-of-line destructor).
struct HudSub_18 {  // dtor sub_140041a50
    HudSub_18() {
        m_size = 0;
        m_cap = 15;
        m_buf[0] = 0;
    }
    ~HudSub_18();
    char m_buf[16];
    size_t m_size;
    size_t m_cap;
};
struct HudSub_19 { HudSub_19(); ~HudSub_19(); unsigned char m_data[0x148]; };  // sub_1401ad510
struct HudSub_23 { HudSub_23(); ~HudSub_23(); unsigned char m_data[0x2ff0]; };  // sub_1401df6c0
struct HudSub_24 { HudSub_24(); ~HudSub_24(); unsigned char m_data[0x7a0]; };  // XG::Game::Menu::Talk::Talk_ctor_or_dtor_2
struct HudSub_25 { HudSub_25(); ~HudSub_25(); unsigned char m_data[0x4c0]; };  // XG::Game::Menu::Infomation::Infomation_ctor_or_dtor_2
typedef HudOverLimit HudSub_26;
struct HudSub_27 { HudSub_27(); ~HudSub_27(); unsigned char m_data[0xd0]; };  // sub_1401cbd40
struct HudSub_28 { HudSub_28(); ~HudSub_28(); unsigned char m_data[0x120]; };  // sub_1401ae990
struct HudSub_29 { HudSub_29(); ~HudSub_29(); unsigned char m_data[0x1a40]; };  // sub_1401d4cf0
typedef HudMessage HudSub_30;
struct HudSub_31 { HudSub_31(); ~HudSub_31(); unsigned char m_data[0x158]; };  // XG::Game::Battle::HudUltMessage::HudUltMessage_ctor_or_dtor_2
typedef HudMessageObserver HudSub_32;
typedef HudText HudSub_33;
struct HudSub_35 { HudSub_35(); ~HudSub_35(); unsigned char m_data[0xa0]; };  // sub_1401b2680
struct HudSub_36 { HudSub_36(); ~HudSub_36(); unsigned char m_data[0x660]; };  // sub_14019d460
struct HudSub_37 { HudSub_37(); ~HudSub_37(); unsigned char m_data[0x4d0]; };  // sub_1402480e0
struct HudSub_38 { HudSub_38(); ~HudSub_38(); unsigned char m_data[0x7f0]; };  // XG::Game::Battle::QTEBtlHud::QTEBtlHud_ctor_or_dtor_2
struct HudSub_40 { HudSub_40(); ~HudSub_40(); unsigned char m_data[0x90]; };  // XG::Game::Battle::TtlHudAnnounce::TtlHudAnnounce_ctor_or_dtor_2
struct HudSub_41 { HudSub_41(); ~HudSub_41(); unsigned char m_data[0x20]; };  // XG::Game::Battle::TtlHudCommand::TtlHudCommand_ctor_or_dtor_2
struct HudSub_42 { HudSub_42(); ~HudSub_42(); unsigned char m_data[0x160]; };  // XG::Game::Battle::TtlHudCommandSkip::TtlHudCommandSkip_ctor_or_dtor_2
struct HudSub_43 { HudSub_43(); ~HudSub_43(); unsigned char m_data[0x40]; };  // XG::Game::Battle::TtlHudCutIn::TtlHudCutIn_ctor_or_dtor_2
struct HudSub_44 { HudSub_44(); ~HudSub_44(); unsigned char m_data[0x180]; };  // XG::Game::Battle::TtlHudDamage::TtlHudDamage_ctor_or_dtor_2
struct HudSub_45 { HudSub_45(); ~HudSub_45(); unsigned char m_data[0x290]; };  // XG::Game::Battle::TtlHudEmotion::TtlHudEmotion_ctor_or_dtor_2
struct HudSub_46 { HudSub_46(); ~HudSub_46(); unsigned char m_data[0x480]; };  // XG::Game::Battle::TtlHudTeamGauge::TtlHudTeamGauge_ctor_or_dtor_2
struct HudSub_47 { HudSub_47(); ~HudSub_47(); unsigned char m_data[0xa0]; };  // sub_140894840
struct HudSub_48 { HudSub_48(); ~HudSub_48(); unsigned char m_data[0x40]; };  // XG::Game::Battle::TtlHudTurn::TtlHudTurn_ctor_or_dtor_2
struct HudSub_49 { HudSub_49(); ~HudSub_49(); unsigned char m_data[0xc0]; };  // XG::Game::Battle::TtlHudWindow::TtlHudWindow_ctor_or_dtor_2
struct HudSub_50 { HudSub_50(); ~HudSub_50(); unsigned char m_data[0x2e0]; };  // XG::Game::Battle::TtlHudDetailWindow::TtlHudDetailWindow_ctor_or_dtor_2
struct HudSub_51 { HudSub_51(); ~HudSub_51(); unsigned char m_data[0xdf0]; };  // XG::Game::Battle::TtlBtlHudFigureInfo::TtlBtlHudFigureInfo_ctor_or_dtor_2
struct HudSub_52 { HudSub_52(); ~HudSub_52(); unsigned char m_data[0x90]; };  // XG::Game::Battle::TtlBtlHudProjection::TtlBtlHudProjection_ctor_or_dtor_2
struct HudSub_53 { HudSub_53(); ~HudSub_53(); unsigned char m_data[0x740]; };  // XG::Game::Battle::TtlBtlHudMatching::TtlBtlHudMatching_ctor_or_dtor_2
struct HudSub_54 { HudSub_54(); ~HudSub_54(); unsigned char m_data[0x118]; };  // XG::Game::Battle::TtlBtlHudCharaTexture::TtlBtlHudCharaTexture_ctor_or_dtor_2
struct HudSub_55 { HudSub_55(); ~HudSub_55(); unsigned char m_data[0x28]; };  // XG::Game::Battle::TtlBtlHudFigureDetail::TtlBtlHudFigureDetail_ctor_or_dtor_1
struct HudSub_56 { HudSub_56(); ~HudSub_56(); unsigned char m_data[0xbc0]; };  // XG::Game::Battle::TtlBtlHudMiniGame::TtlBtlHudMiniGame_ctor_or_dtor_2
struct HudSub_57 { HudSub_57(); ~HudSub_57(); unsigned char m_data[0x98]; };  // XG::Game::Battle::TtlBtlHudTotalSpeed::TtlBtlHudTotalSpeed_ctor_or_dtor_2
struct HudSub_58 { HudSub_58(); ~HudSub_58(); unsigned char m_data[0x530]; };  // XG::Game::Battle::TtlBtlHudGenkiAtk::TtlBtlHudGenkiAtk_ctor_or_dtor_2
struct HudSub_59 { HudSub_59(); ~HudSub_59(); unsigned char m_data[0x10]; };  // XG::Game::Battle::TtlBtlHudLoadVs::TtlBtlHudLoadVs_ctor_or_dtor_1
struct HudSub_60 { HudSub_60(); ~HudSub_60(); unsigned char m_data[0x260]; };  // XG::Game::Battle::TtlBtlHudPursuit::TtlBtlHudPursuit_ctor_or_dtor_2
struct HudSub_61 { HudSub_61(); ~HudSub_61(); unsigned char m_data[0x58]; };  // XG::Game::Battle::TtlBtlHudSkill::TtlBtlHudSkill_ctor_or_dtor_2
struct HudSub_62 { HudSub_62(); ~HudSub_62(); unsigned char m_data[0x88]; };  // XG::Game::Battle::TtlBtlHudPursuitTimer::TtlBtlHudPursuitTimer_ctor_or_dtor_2
struct HudSub_63 { HudSub_63(); ~HudSub_63(); unsigned char m_data[0x1c0]; };  // XG::Game::Battle::TtlBtlHudImage::TtlBtlHudImage_ctor_or_dtor_2
struct HudSub_64 { HudSub_64(); ~HudSub_64(); unsigned char m_data[0x38]; };  // XG::Game::Battle::TtlBtlHudTeamDecision::TtlBtlHudTeamDecision_ctor_or_dtor_2
struct HudSub_65 { HudSub_65(); ~HudSub_65(); unsigned char m_data[0x18]; };  // XG::Game::Battle::TtlBtlHudHint::TtlBtlHudHint_ctor_or_dtor_2
struct HudSub_66 { HudSub_66(); ~HudSub_66(); unsigned char m_data[0x20]; };  // XG::Game::Battle::TtlBtlHudTutorial::TtlBtlHudTutorial_ctor_or_dtor_2
struct HudSub_67 { HudSub_67(); ~HudSub_67(); unsigned char m_data[0x20]; };  // XG::Game::Battle::TtlBtlHudCmnDialog::TtlBtlHudCmnDialog_ctor_or_dtor_2

// GUESS: names. Trivially destructible blocks the constructor initializes
// inline between the out-of-line member constructors.
struct HudGapB68 {
    HudGapB68() {
        m_ptr00 = nullptr;
        m_int08 = -1;
        m_value28 = 0.0f;
    }
    void* m_ptr00;
    int m_int08;
    int m_values0c[3];
    int m_previous18[3];  // the values before the last change
    int m_int24;
    float m_value28;
    unsigned char m_pad2c[0x0c];
};
static_assert(sizeof(HudGapB68) == 0x38, "gap size");

struct HudGap3AE0 {
    HudGap3AE0()
        : m_has_started(0), m_has_ended(0), m_is_active(0), m_int0c(0), m_value10(0.0f),
          m_pos(Eva::EmMathConst::vZero), m_int30(-1) {}
    int m_has_started;  // set by the change from off to on
    int m_has_ended;    // set by the change from on to off
    int m_is_active;
    int m_int0c;
    float m_value10;
    int m_pad14[3];
    Eva::EmVector m_pos;        // +0x20
    int m_int30;
    int m_pad34[3];
};
static_assert(sizeof(HudGap3AE0) == 0x40, "gap size");

struct HudPtrPos {
    HudPtrPos() : m_int00(0), m_int04(0), m_pos(Eva::EmMathConst::vZero) {}
    int m_int00;
    int m_int04;
    void* m_pad08;
    Eva::EmVector m_pos;        // +0x10
};
static_assert(sizeof(HudPtrPos) == 0x20, "element size");

struct HudGap4340 {
    HudGap4340() {
        for (int i = 0; i < 8; ++i) m_ptrs[i] = nullptr;
        m_head[0] = -1;
        m_head[1] = -1;
        for (int i = 0; i < 8; ++i) {
            m_slots[i].a = 0;
            m_slots[i].b = -1;
            m_slots[i].c = 0;
            m_slots[i].d = -1;
            m_slots[i].e = -1;
        }
        m_tail[0].a = 0;
        m_tail[0].b = -1;
        m_tail[0].c = -1;
        m_tail[1].a = 0;
        m_tail[1].b = -1;
        m_tail[1].c = -1;
        m_count = 3;
    }
    struct Slot {
        int a, b, c, d, e;
    };
    struct Tail {
        int a, b, c;
    };
    struct Switch {
        void Set(int is_active_) {
            has_started = !is_active && is_active_;
            has_ended = is_active && !is_active_;
            is_active = is_active_;
        }
        int is_active;
        int has_started;
        int has_ended;
        int value0c;
        int value10;
    };
    union {
        void* m_ptrs[8];      // +0x00 as the constructor clears them
        Switch m_switches[3];
    };
    int m_head[2];     // +0x40
    Slot m_slots[8];   // +0x48
    Tail m_tail[2];    // +0xe8
    int m_count;       // +0x100
    unsigned char m_pad104[0x0c];
};
static_assert(sizeof(HudGap4340) == 0x110, "gap size");

struct HudGap23A40 {
    HudGap23A40() {
        m_a = 0x5f;
        m_b = 0;
        m_c = -1;
        m_d = 0;
        m_e = 0;
        m_f = 0;
        m_g = 0;
    }
    int m_a, m_b, m_c, m_d, m_e, m_f, m_g;
    int m_pad1c;
};

class HudCockpit : public IHudCockpitBase {
public:
    HudCockpit();
    virtual ~HudCockpit();
    virtual int vf11();

    // GUESS: all names. A name with an offset or an address has an open meaning.
    // The Forward functions only jump to a member; their parameters are open.
    void AddMessage(const wchar_t* text);  // 0x1401b7340
    void Forward7350();  // 0x1401b7350
    void Forward7680();  // 0x1401b7680
    void ClearValue23a48();  // 0x1401b7ec0
    void Forward8080();  // 0x1401b8080
    void Forward8090();  // 0x1401b8090
    void SetValueB90(float value);  // 0x1401b80a0
    void AddPortrait(int character);  // 0x1401b80b0
    void AddPortraitByName(const char* name);  // 0x1401b80f0
    void Forward81e0();  // 0x1401b81e0
    void Forward81f0();  // 0x1401b81f0
    void SetRow(int is_shown, int count);  // 0x1401b83a0
    void SetRadarTarget(const Eva::EmVector* position, const Eva::EmVector* offset);  // 0x1401b8410
    void SetRadarOther(int index, const Eva::EmVector* position, const Eva::EmVector* offset);  // 0x1401b8420
    void SetFlags23a44(int flags, int is_set);  // 0x1401b8430
    void SetRowMark(int index, int value, int is_lit);  // 0x1401b8450
    void SetFighterValueF4(int index, int value);  // 0x1401b8460
    void SetValue23a54(int value);  // 0x1401b8480
    void SetValue23a50(int value);  // 0x1401b8490
    void SetFighterValueF0(int index, int value);  // 0x1401b84a0
    void SetFighterValuesF8(int index, int first, int second, int third);  // 0x1401b84c0
    void SetValue23a4c(int value);  // 0x1401b84f0
    void SetPosition42a0(int index, int first, int second, const Eva::EmVector* position);  // 0x1401b8500
    void SetSwitch3ae0(int is_active, int value, float rate);  // 0x1401b8540
    void SetValueB8c(int value);  // 0x1401b8590
    void SetText3b20(int index, std::wstring text, float first, float second);  // 0x1401b85a0
    void Forward8650(int index, int value);  // 0x1401b8650
    void SetSwitch4340(int index, int is_active);  // 0x1401b8670
    void SetSwitchValues4340(int index, int first, int second);  // 0x1401b86d0
    void SetFighterValue00(int index, int value);  // 0x1401b8700
    void SetFighterValueC0(int index, int value);  // 0x1401b8720
    void ChangeValueB74(int index, int value);  // 0x1401b8740
    void SetFighterValues110(int index, int first, int second);  // 0x1401b8c10
    void SetPosition1ea60(const Eva::EmVector* position);  // 0x1401b8d60
    void SetValue1f210(int value);  // 0x1401b8d70
    void Forward8d80();  // 0x1401b8d80
    void Forward8d90();  // 0x1401b8d90
    void Forward8da0();  // 0x1401b8da0
    void SetValueB70(int value);  // 0x1401b8db0
    void SetValues19a80(int first, int second);  // 0x1401b8dc0
    void SetFlags23a40(int flags, int is_set);  // 0x1401b8e10
    void Forward8e30();  // 0x1401b8e30
    int IsCharaTextureLoaded();  // 0x1401b8fb0
    void Forward8fc0();  // 0x1401b8fc0
    void Forward8fd0();  // 0x1401b8fd0
    void Forward8fe0();  // 0x1401b8fe0
    int IsTeamGaugeReady();  // 0x1401b8ff0
    int IsTotalSpeedReady();  // 0x1401b9070
    void ShowTeamGauge(int is_shown);  // 0x1401b90d0
    void UpdateTeamGauge();  // 0x1401b9170
    void HideTeamGauge(int with_projection, int with_timer);  // 0x1401b91b0
    void HideTotalSpeed();  // 0x1401b9250
    void UpdateQte(float delta);  // 0x1401b9fc0

private:
    void Finalize();  // sub_1401bb160
    void Setup();     // GUESS: name. sub_1401b77a0

    CharacterFileTable m_chara_files;  // +0x00008
    unsigned char m_block028[0x180];   // +0x00028
    unsigned char m_block1a8[0x980];   // +0x001a8
    unsigned char m_blockb28[0x40];    // +0x00b28
    HudGapB68 m_gapb68;                // +0x00b68
    HudSub_00 m_sub_00ba0[14];  // +0x00ba0
    HudSub_00 m_sub_02340[14];  // +0x02340
    HudGap3AE0 m_gap3ae0;       // +0x03ae0
    HudSub_01 m_sub_03b20[40];  // +0x03b20
    HudPtrPos m_ptrpos42a0[5];  // +0x042a0
    HudGap4340 m_gap4340;       // +0x04340
    HudSub_02 m_sub_04450;  // +0x04450
    HudSub_03 m_sub_04840[35];  // +0x04840
    HudSub_04 m_sub_187a0[3];  // +0x187a0
    HudSub_03 m_sub_18ad0;  // +0x18ad0
    HudSub_05 m_sub_193f0;  // +0x193f0
    HudSub_06 m_sub_199f0;  // +0x199f0
    int m_unk19a80;         // +0x19a80
    int m_unk19a84;         // +0x19a84
    void* m_unk19a88;       // +0x19a88
    HudSub_07 m_sub_19a90;  // +0x19a90
    HudSub_08 m_sub_19c30;  // +0x19c30
    HudSub_09 m_sub_1a148;  // +0x1a148
    HudSub_10 m_sub_1a210;  // +0x1a210
    HudSub_11 m_sub_1a4b0;  // +0x1a4b0
    HudSub_12 m_sub_1a720;  // +0x1a720
    HudSub_13 m_sub_1a8d0;  // +0x1a8d0
    HudSub_14 m_sub_1ac38;  // +0x1ac38
    HudSub_15 m_sub_1ae58[16];  // +0x1ae58
    int m_unk1b0d8;         // +0x1b0d8
    int m_unk1b0dc;         // +0x1b0dc
    HudSub_16 m_sub_1b0e0;  // +0x1b0e0
    HudSub_17 m_sub_1b160;  // +0x1b160
    int m_unk1b478[2];      // +0x1b478
    int m_unk1b480;         // +0x1b480 cleared by vf11
    int m_unk1b484;         // +0x1b484 set by vf11
    HudSub_18 m_sub_1b488;  // +0x1b488
    HudSub_19 m_sub_1b4a8;  // +0x1b4a8
    HudSub_20 m_sub_1b5f0;  // +0x1b5f0
    HudSub_21 m_sub_1b840;  // +0x1b840
    HudSub_22 m_sub_1b870;  // +0x1b870
    void* m_unk1ba58[3];    // +0x1ba58
    HudSub_23 m_sub_1ba70;  // +0x1ba70
    Eva::EmVector m_pos1ea60;     // +0x1ea60
    HudSub_24 m_sub_1ea70;  // +0x1ea70
    int m_unk1f210;         // +0x1f210
    int m_pad1f214[3];
    HudSub_25 m_sub_1f220;  // +0x1f220
    HudSub_26 m_sub_1f6e0;  // +0x1f6e0
    HudSub_27 m_sub_1fba0;  // +0x1fba0
    HudSub_28 m_sub_1fc70;  // +0x1fc70
    HudSub_28 m_sub_1fd90;  // +0x1fd90
    HudSub_29 m_sub_1feb0;  // +0x1feb0
    HudSub_30 m_sub_218f0;  // +0x218f0
    HudSub_31 m_sub_219f0;  // +0x219f0
    HudSub_32 m_sub_21b48;  // +0x21b48
    HudSub_33 m_sub_21b80[2];  // +0x21b80
    HudSub_34 m_sub_21c60;  // +0x21c60
    HudSub_35 m_sub_221f0;  // +0x221f0
    HudSub_36 m_sub_22290;  // +0x22290
    HudSub_37 m_sub_228f0;  // +0x228f0
    HudSub_38 m_sub_22dc0;  // +0x22dc0
    HudSub_39 m_sub_235b0;  // +0x235b0
    int m_portraits[256];   // +0x23640 characters whose portrait is needed, -1 = free
    HudGap23A40 m_gap23a40;  // +0x23a40
    HudSub_40 m_sub_23a60;  // +0x23a60
    HudSub_41 m_sub_23af0;  // +0x23af0
    HudSub_42 m_sub_23b10;  // +0x23b10
    HudSub_43 m_sub_23c70;  // +0x23c70
    HudSub_44 m_sub_23cb0;  // +0x23cb0
    HudSub_45 m_sub_23e30;  // +0x23e30
    HudSub_46 m_sub_240c0[2];  // +0x240c0
    HudSub_47 m_sub_249c0;  // +0x249c0
    HudSub_48 m_sub_24a60;  // +0x24a60
    HudSub_49 m_sub_24aa0;  // +0x24aa0
    HudSub_50 m_sub_24b60;  // +0x24b60
    HudSub_51 m_sub_24e40;  // +0x24e40
    HudSub_52 m_sub_25c30;  // +0x25c30
    HudSub_53 m_sub_25cc0;  // +0x25cc0
    HudSub_54 m_sub_26400;  // +0x26400
    HudSub_55 m_sub_26518;  // +0x26518
    HudSub_56 m_sub_26540;  // +0x26540
    HudSub_57 m_sub_27100[2];  // +0x27100
    HudSub_58 m_sub_27230;  // +0x27230
    HudSub_59 m_sub_27760;  // +0x27760
    HudSub_60 m_sub_27770;  // +0x27770
    HudSub_61 m_sub_279d0;  // +0x279d0
    HudSub_62 m_sub_27a28;  // +0x27a28
    HudSub_63 m_sub_27ab0;  // +0x27ab0
    HudSub_64 m_sub_27c70;  // +0x27c70
    HudSub_65 m_sub_27ca8;  // +0x27ca8
    HudSub_66 m_sub_27cc0;  // +0x27cc0
    HudSub_67 m_sub_27ce0;  // +0x27ce0
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
