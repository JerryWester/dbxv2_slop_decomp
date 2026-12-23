#pragma once

namespace XG { namespace Game {
namespace Sound { class Handle; }
namespace Menu {
// Music and menu sounds of the archive. RTTI gives the class without a parent;
// vtable 0x1410db798. GUESS: method and member names.
class OsqSound {
public:
    OsqSound();               // 0x14063ae60
    virtual ~OsqSound();      // 0x14063ae80, ??_G 0x14063aeb0

    void PlayBgm(int block);  // 0x14063af00
    void StopBgm(int time);   // 0x14063af70
    void Create();            // 0x14063af90
    int IsLoaded();           // 0x14063aff0
    void Request();           // 0x14063b040
    void Release();           // 0x14063b0a0
    int IsStopped();          // 0x14063b110, the menu sound
    void PlaySe(int index);   // 0x14063b130

private:
    int m_is_requested08;
    int m_is_created0c;
    int m_is_playing10;
    Sound::Handle* m_handle18;
};
static_assert(sizeof(OsqSound) == 0x20, "end of the members");
}}}  // namespace XG::Game::Menu
