// Turning by angles in the lobby, in radians. No class is known for these two.
// GUESS: the name of the file.

namespace XG {
namespace Game {
namespace Lobby {

namespace {

const float PI = 3.14159265f;
const float TWO_PI = 6.28318531f;

}  // namespace

float sub_140447580(float angle);

// Turns an angle towards another by at most `step`, the shorter way round.
float sub_1404474e0(float angle, float target, float step) {
    float from = sub_140447580(angle);
    float to = sub_140447580(target);
    if (to - from >= PI) {
        to -= TWO_PI;
    } else if (from - to >= PI) {
        to += TWO_PI;
    }
    if (from < to) {
        from += step;
        from = from < to ? from : to;
    } else {
        from -= step;
        from = from > to ? from : to;
    }
    return from;
}

// The same direction as an angle from 0 to below a full turn.
float sub_140447580(float angle) {
    if (angle < 0.0f) {
        unsigned int turns = static_cast<unsigned int>(-angle / TWO_PI) + 1;
        angle += turns * TWO_PI;
    } else if (angle >= TWO_PI) {
        unsigned int turns = static_cast<unsigned int>(angle / TWO_PI);
        angle -= turns * TWO_PI;
    }
    return angle;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
