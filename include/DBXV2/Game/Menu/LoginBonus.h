#pragma once
#include "Game/Menu/OggyBase.h"
#include <cstdint>
#include <string>
#include <vector>

namespace XG {
namespace Game {
namespace Menu {
// GUESS: names and field meanings. The original eight-byte element copy
// accesses two words, a byte and a final word, leaving byte five as padding.
struct LoginBonusEntry {
    unsigned short value00;
    unsigned short value02;
    unsigned char value04;
    unsigned short value06;
    LoginBonusEntry(const LoginBonusEntry&);
};
static_assert(sizeof(LoginBonusEntry) == 8, "observed vector stride");

struct LoginBonusParameters {
    std::vector<LoginBonusEntry> entries00;
    std::vector<LoginBonusEntry> entries18;
    std::uint64_t value30;
    bool value38;
};

// GUESS: type name. Cleanup identifies all 104 SDK strings, grouped by
// their original array-destruction boundaries. Construction stays external.
struct LoginBonusTextState {
    LoginBonusTextState(int first, int second, float scale, int flags);
    std::wstring strings00[69];
    std::wstring strings8a0[6];
    std::wstring strings960[8];
    std::wstring stringsa60[3];
    std::wstring stringsac0[12];
    std::wstring stringc40;
    std::wstring stringc60;
    std::wstring stringc80;
    std::wstring stringca0;
    std::wstring stringcc0;
    std::wstring stringce0;
};
static_assert(sizeof(LoginBonusTextState) == 0xd00, "observed text allocation");

class LoginBonus : public OggyBase {
public:
    explicit LoginBonus(const LoginBonusParameters& parameters);
    ~LoginBonus() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;

private:
    // GUESS: unnamed member helpers; implementations remain external.
    void sub_14057e000();
    int sub_14057de30();

    unsigned char m_unknown1d8[8];
    LoginBonusParameters m_parameters;  // +0x1e0; copied, owned vectors.
    OggyBase* m_primary;                // +0x220, owned polymorphic child.
    OggyBase* m_secondary;              // +0x228, owned polymorphic child.
    LoginBonusTextState* m_text;        // +0x230, owned.
};
}  // namespace Menu
}  // namespace Game
}  // namespace XG
