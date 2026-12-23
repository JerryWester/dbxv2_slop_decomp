#pragma once

namespace XG {
namespace Game {
namespace Menu {

// The panel at the bottom of the screen in a cutscene: a text and the picture
// of who speaks. RTTI name (its job functor). Only declared; the bodies and
// members (0x1405343a0-0x1405357ae) are unread. What the calls do is a GUESS
// from Demo::Caption.
class HudDemo {
public:
    HudDemo();   // 0x140534480
    ~HudDemo();  // 0x1405345e0

    void sub_140534630(int value1, int value2);
    void sub_1405348c0();                                                       // before another load
    void sub_140534950(const char* directory, const char* name, const char* sprite);  // loads the files
    int sub_140534df0();                                                        // whether they are loaded
    void sub_140534fa0();                                                       // releases them
    void sub_140534fb0(const char* name, int value1, int value2);               // shows a text
    void sub_140535420(int value1, int value2);                                 // shows a picture
    void sub_1405355d0();                                                       // hides the text
    void sub_140535600();                                                       // hides the picture

private:
    unsigned char m_unknown00[0x180];
};
static_assert(sizeof(HudDemo) == 0x180, "allocated by Demo::Caption");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
