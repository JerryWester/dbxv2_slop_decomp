#pragma once
#include <string>

namespace XG {
namespace Game {
namespace Common {
namespace Message {

// The string class of many texts. GUESS: name. The element type follows from the code:
// 0x140158980 is byte for byte basic_string<unsigned short>::assign(const unsigned short*),
// and cl 19.16 expands assign(pointer, count) outside a loop for this type, but not for
// wchar_t (Menu/OptionForGallery::AddItem).
typedef std::basic_string<unsigned short> Utf16String;

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
