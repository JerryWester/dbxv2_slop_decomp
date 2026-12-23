#pragma once
#include <string>

namespace XG {
namespace Game {
namespace Common {
namespace Message {

// Stand-in for std::wstring in units where the game expands assign(pointer, count) without
// a loop. GUESS: name and element type. With unsigned short cl 19.16 gives the code of the
// game there (Menu/OptionForGallery::AddItem), and 0x140158980 is byte for byte its
// assign(pointer). But the argument of the constructor of Menu/CmnGuideWindow is built in the
// wchar_t way in MenuOption and Result (0x1401ba050) and in the other way in LobbyMenu, so the
// form depends on the file and does not prove the type. Do not use it in shared interfaces.
typedef std::basic_string<unsigned short> Utf16String;

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
