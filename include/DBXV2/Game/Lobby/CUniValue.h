#pragma once
#include <string>

namespace XG {
namespace Game {
namespace Lobby {

// Hash-map value (0x30 bytes): vtable dat_1410837e0, a kind, a number, a string.
class CUniValue {
public:
    // GUESS: names. The setters of CLobbyScript show which field goes with a kind.
    enum Kind { kInt = 1, kFloat = 2, kString = 3 };

    CUniValue();           // 0x1403bb750
    virtual ~CUniValue();  // 0x1403bb9f0

    int m_kind08;  // +0x08
    union {
        int m_int0c;  // +0x0c
        float m_float0c;
    };
    std::string m_str;  // +0x10
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
