#pragma once
#include <string>
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Battle/HudText.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Game {
namespace Menu { class ButtonGuide; }
namespace Battle {

// Text and sprite panel owned by HudCockpit, without RTTI. GUESS: names.
struct HudSub_29 {
    enum { SPRITE_NUM = 24, TRANSFORM_NUM = 21, GROUP_NUM = 4, RECORD_NUM = 8, ENTRY_NUM = 6 };

    struct Transform {
        Transform() : position(Eva::EmMathConst::vZero), scale(Eva::EmMathConst::vOne), color(Eva::EmMathConst::cOne) {}
        void Reset() {
            position = Eva::EmMathConst::vZero;
            scale = Eva::EmMathConst::vOne;
            color = Eva::EmMathConst::cOne;
        }
        Eva::EmVector position;
        Eva::EmVector scale;
        Eva::EmColor color;
    };
    struct Group {
        Group() { Reset(); }
        void Reset() { id = -1; for (int i = 0; i < GROUP_NUM; ++i) values[i] = 0; }
        int id;
        int values[GROUP_NUM];
    };
    struct Record {
        Record() { Reset(); }
        void Reset() { id = -1; value04 = value08 = value0c = value10 = 0; group = sprite = -1; }
        int id;
        int value04;
        int value08;
        int value0c;
        int value10;
        int group;
        int sprite;
    };
    struct Entry {
        Entry();   // 0x1401d43f0
        ~Entry();  // 0x1401d4c80
        void Release();  // 0x1401d4df0
        void sub_1401d6ca0(HudText* text, std::wstring* saved, const wchar_t* value, int align_x);
        HudText name;
        HudText first;
        HudText second;
        std::wstring saved_name;
        std::wstring saved_first;
        std::wstring saved_second;
    };
    struct GroupInput { int id; std::vector<int> links; };

    HudSub_29();   // 0x1401d4480
    ~HudSub_29();  // 0x1401d4cf0

    void DrawTexts(Eva::EmDrawContext* context);  // 0x1401d4e60
    void DrawSprites();                         // 0x1401d4f90
    void RequestHide();                         // 0x1401d5320
    void Release();                             // 0x1401d5340
    int HasFlags(int mask);                      // 0x1401d5490
    int IsFinished();                            // 0x1401d54a0
    void Reset();                               // 0x1401d54c0
    void ShowText4(unsigned long long first, unsigned long long second);  // 0x1401d5910
    void ShowText9(unsigned long long first, unsigned long long second);  // 0x1401d5950
    void ShowText1(unsigned long long first, unsigned long long second);  // 0x1401d5990
    void SetFlags(int mask, int enabled);         // 0x1401d59d0
    void SetEntry(int index, int first_half, const wchar_t* name, int first, int second);  // 0x1401d59f0
    void SetGroupNumber(int index, int value);    // 0x1401d5b00
    void SetGroupName(int index, const wchar_t* name);  // 0x1401d5c70
    void SetRelation(int first, int second, int value); // 0x1401d5d00
    void SetSelection(int selection, int enabled);      // 0x1401d5db0
    void SetRecord(int index, int id, int unused, int value08, int value0c, int value10, int group);  // 0x1401d5dc0
    void SetModeText(unsigned long long first, unsigned long long second); // 0x1401d5e10
    // Retail indexes four mapping entries without clamping this input size.
    void SetGroups(const std::vector<GroupInput>& groups);  // 0x1401d5f10
    void Bind(int slot, void* provider, void* auxiliary);  // 0x1401d60a0
    void Show();                                 // 0x1401d6150
    void Update(float seconds);                  // 0x1401d6170

private:
    static const int kGroupOrder[GROUP_NUM];  // 0x140f875c0, exactly 16 bytes
    static const int kRelationSprites[GROUP_NUM][GROUP_NUM]; // 0x140f87580, 64 bytes
    void sub_1401d66a0(int node, int text, const wchar_t* value);
    void sub_1401d67d0(const std::vector<GroupInput>& groups);
    void UpdateTransforms();                    // 0x1401d6da0
    void RefreshGroups();                       // 0x1401d7190
    void RefreshAlternateGroups();              // 0x1401d7520
    void PlaceTexts();                          // 0x1401d7790
    Sprite::Sprite* m_sprites[SPRITE_NUM];  // +0x000
    int m_nodes[SPRITE_NUM];               // +0x0c0
    int m_mode;                            // +0x120; initialized by mode setup
    int m_flags;                           // +0x124
    int m_state;                           // +0x128
    int m_nodes12c[7];                     // +0x12c
    float m_frame;                         // +0x148
    Transform m_transforms[TRANSFORM_NUM]; // +0x150
    Group m_groups[GROUP_NUM];             // +0x540
    Record m_records[RECORD_NUM];          // +0x590
    int m_selection;                       // +0x670
    int m_selection_enabled;               // +0x674
    HudText m_group_names[GROUP_NUM];       // +0x678
    HudText m_group_numbers[GROUP_NUM];     // +0x838
    HudText m_texts[10];                   // +0x9f8
    std::wstring m_group_saved[GROUP_NUM]; // +0xe58
    std::wstring m_saved[10];              // +0xed8
    Entry m_entries[ENTRY_NUM];            // +0x1018
    Menu::ButtonGuide* m_guide;             // +0x1a38
};
static_assert(sizeof(HudSub_29::Transform) == 0x30, "HudSub_29 transform size");
static_assert(sizeof(HudSub_29::GroupInput) == 0x20, "HudSub_29 input stride");
static_assert(sizeof(HudSub_29::Group) == 0x14, "HudSub_29 group size");
static_assert(sizeof(HudSub_29::Record) == 0x1c, "HudSub_29 record size");
static_assert(sizeof(HudSub_29::Entry) == 0x1b0, "HudSub_29 entry size");
static_assert(sizeof(HudSub_29) == 0x1a40, "HudSub_29 size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
