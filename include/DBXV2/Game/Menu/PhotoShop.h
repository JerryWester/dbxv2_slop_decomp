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
// The roles of the last 0x20 bytes and the remaining API are unrecovered.
class PhotoShop : public OggyBaseSe {
public:
    explicit PhotoShop(LoginBonusTextState* text);
    ~PhotoShop() override;
    void vf09(float elapsed) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;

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
    unsigned char m_unknown2c0[0x20];
};
static_assert(sizeof(PhotoShop) == 0x2e0, "observed allocation in StampList");
}  // namespace Menu
}  // namespace Game
}  // namespace XG
