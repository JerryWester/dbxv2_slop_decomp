#pragma once
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Movie {

// Plays the movie files. RTTI name, instance at 0x1415681c8. Only declared: it
// is a layer above the movie library, its bodies and members are unread. What
// the arguments mean is a GUESS from the calls in Demo::Movie; the player -1
// stands for all of them.
class MainSystem : public Singleton<MainSystem> {
public:
    void sub_1402ff680();
    int sub_1402ff920();                               // 0 ready for a file, -3 not yet
    int sub_1402ffb50(int player);                     // whether the file is loaded
    int sub_1402ffc10(int player);                     // whether the movie is over
    void sub_1402ffe40(int pause, int player);
    void sub_1402ffe80(int player);                    // starts it
    void sub_1402fffa0(const char* path, int player);  // loads a file
    void sub_140300140();
    void sub_1403001a0(int player);                    // stops it
    void sub_140300250();
};

}  // namespace Movie
}  // namespace Game
}  // namespace XG
