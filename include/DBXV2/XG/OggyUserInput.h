#pragma once
#include "XG/COggyPlayer.h"

namespace XG {

// Gives the input of a device to a movie before it advances (class name from
// the RTTI). COggyPlayer.h knows the first slot as IOggyTickListener. GUESS:
// the method name.
class OggyUserInput {
public:
    // `force_tick` is set when the movie got something.
    virtual void OnTick(OggyPlayer* player, int* force_tick) = 0;  // [0]
    virtual ~OggyUserInput() {}                                    // [1] deleting: 0x1402ed470
};

}  // namespace XG

// Events of the movie library. GUESS: all names but those of the functions;
// the contents stay opaque.
struct IggyEvent {
    unsigned int opaque[6];
};
struct IggyEventResult {
    unsigned int opaque[3];
};
enum IggyKeyEventType { IGGY_KEY_UP = 9, IGGY_KEY_DOWN = 10 };

extern "C" {
__declspec(dllimport) void IggyMakeEventKey(IggyEvent* event, int type, int key, int location);
__declspec(dllimport) void IggyMakeEventChar(IggyEvent* event, unsigned int character);
__declspec(dllimport) int IggyPlayerDispatchEventRS(Iggy* player, IggyEvent* event, IggyEventResult* result);
}
