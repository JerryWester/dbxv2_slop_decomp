#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <array>
#include <string>

namespace XG {
namespace Game {
namespace Menu {
struct LoginBonusTextState;

// The text-state name is an allocation/lifetime view shared with LoginBonus;
// both original constructors call the same external 0xd00 state constructor.
// Complete menu allocation/alignment and the remaining API are unrecovered.
class ShopPopup : public OggyBaseSe {
public:
    explicit ShopPopup(LoginBonusTextState* text);
    ~ShopPopup() override;
    void vf09(float elapsed) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;
    // Observed extra slots: string value uses the hidden return buffer;
    // borrowed text pointer and signed quantity result follow integer inputs.
    virtual std::wstring vf18(int index);
    virtual const wchar_t* vf19(int category, int item);
    virtual int vf20(int category, int item, int argument);

protected:
    // sub_1405efb60 (body unrecovered): opens the popup. TtlShopPopup::Show
    // passes 0, its four arguments, 1, 1 and nine -1 values.
    void Func5EFB60(int mode, int first, int second, int third, int fourth,
                    int fifth, int sixth, int a7, int a8, int a9, int a10,
                    int a11, int a12, int a13, int a14, int a15);

private:
    int m_value1f0;
    // Grouped construction/cleanup boundary is evidenced by original EH maps.
    std::array<std::wstring, 4> m_strings1f8;
    int m_value278;
    LoginBonusTextState* m_text280;
    void* m_handle288;
    int m_owns_text290;
    std::wstring m_string298;
    int m_value2b8;
};
}  // namespace Menu
}  // namespace Game
}  // namespace XG
