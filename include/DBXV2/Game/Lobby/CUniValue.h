#pragma once
#include <string>

namespace XG {
namespace Game {
namespace Lobby {

// Hash-map value (0x30 bytes): vtable dat_1410837e0, one word, a string.
class CUniValue {
public:
    virtual ~CUniValue();
    void* m_unk08;      // +0x08
    std::string m_str;  // +0x10
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
