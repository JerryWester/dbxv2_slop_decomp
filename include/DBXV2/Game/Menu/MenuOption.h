#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

class MenuOptionChild {
public:
    virtual ~MenuOptionChild();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual int vf07();
    virtual void vf08();
    virtual void vf09(float elapsed);
    virtual void vf10();
    virtual void vf11(void* arg);
    virtual void vf12();
};

// The option list's help-text source at +0x458.
class MenuOptionHelpText {
public:
    std::wstring GetText() const;  // sub_1406a0ea0
    void Reset();                  // sub_1406a1230
};

// The option list held at MenuOption+0x290; only the help text is placed here.
class MenuOptionList : public MenuOptionChild {
public:
    unsigned char m_opaque08[0x450];
    MenuOptionHelpText m_help;  // 0x458
};

// Snapshot of the option values, compared field by field to detect changes.
struct MenuOptionValues {
    unsigned short m_values00[14];  // 0x00
    unsigned short m_values1c[3];   // 0x1c
    unsigned short m_value22[1];    // 0x22
    unsigned short m_value24[1];    // 0x24
    unsigned short m_values26[4];   // 0x26
    unsigned short m_values2e[7];   // 0x2e
};
static_assert(sizeof(MenuOptionValues) == 0x3c, "MenuOption+0x1f0..0x22b");

// Child menus MenuOption creates; only their constructors are referenced here.
class CmnList : public MenuOptionChild {
public:
    explicit CmnList(std::size_t count);

private:
    unsigned char m_opaque08[0x238];  // layout not recovered here
};
static_assert(sizeof(CmnList) == 0x240, "MenuOption::vf18 allocation size");

class CmnMenuFade : public MenuOptionChild {
public:
    CmnMenuFade();

private:
    unsigned char m_opaque08[0x1e8];  // layout not recovered here
};
static_assert(sizeof(CmnMenuFade) == 0x1f0, "MenuOption::vf18 allocation size");

class TitleCmn : public MenuOptionChild {
public:
    TitleCmn(int first, int second);

private:
    unsigned char m_opaque08[0x1e8];  // layout not recovered here
};
static_assert(sizeof(TitleCmn) == 0x1f0, "MenuOption::vf18 allocation size");

class MenuOption : public OggyBaseSe {
public:
    MenuOption(int kind, int mode);  // 0x1405837c0
    virtual ~MenuOption();
    void vf09(float elapsed) override;
    virtual void vf11(Eva::EmDrawContext* arg) override;
    void vf12() override;
    virtual void vf18(int first, int second);

private:
    void closeList();

    MenuOptionValues m_values;     // 0x1f0
    int m_mode;                    // 0x22c  vf18 second argument
    std::vector<int> m_unk230;     // 0x230..0x247
    unsigned char m_pad248[0x48];  // 0x248..0x28f
    MenuOptionList* m_unk290;      // 0x290
    int m_unk298;                  // 0x298
    unsigned char m_pad29c[0x04];  // 0x29c..0x29f
    void* m_unk2a0;                // 0x2a0
    MenuOptionChild* m_unk2a8;     // 0x2a8
    MenuOptionChild* m_unk2b0;     // 0x2b0
    MenuOptionChild* m_unk2b8;     // 0x2b8
    MenuOptionChild* m_unk2c0;     // 0x2c0
    int m_unk2c8;                  // 0x2c8
    unsigned char m_pad2cc[0x04];  // 0x2cc..0x2cf
    int m_unk2d0;                  // 0x2d0
    unsigned char m_pad2d4[0x04];  // 0x2d4..0x2d7
    int m_unk2d8;                  // 0x2d8
    unsigned char m_pad2dc[0x04];  // 0x2dc..0x2df
    std::wstring m_unk2e0;         // 0x2e0..0x2ff
    unsigned char m_pad300[0x08];  // 0x300..0x307
    MenuOptionChild* m_unk308;     // 0x308
    MenuOptionChild* m_unk310;     // 0x310
    MenuOptionChild* m_unk318;     // 0x318
    int m_unk320;                  // 0x320
    unsigned char m_pad324[0x0c];  // 0x324..0x32f
    MenuOptionChild* m_unk330;     // 0x330
    unsigned char m_pad338[0x08];  // 0x338..0x33f
};
static_assert(sizeof(MenuOption) == 0x340, "SelectCharacter::vf09 allocation size");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
