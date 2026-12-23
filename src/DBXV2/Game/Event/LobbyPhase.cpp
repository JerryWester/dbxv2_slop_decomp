#include "Game/Event/LobbyPhase.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {

// Input configuration of the players, only the call made here.
struct PadConfig {
    void Func1402F36D0();  // 0x1402f36d0
};
extern PadConfig* g_141568158;

namespace Event {

IPhase* LobbyPhase::Create(int mode) {
    g_141568158->Func1402F36D0();
    return XG_NEW LobbyPhase();
}

// Translates the way the player left the lobby into the phase that follows.
int LobbyPhase::GetNextPhase() {
    switch (ILobby::GetInstance()->vf08()) {
        case 0:
            return 4;
        case 4:
        case 6:
        case 9:
        case 13:
        case 14:
        case 21:
        case 23:
        case 24:
        case 35:
        case 36:
        case 37:
        case 38:
        case 41:
        case 45:
            return 20;
        case 22:
            return 14;
        case 7:
        case 8:
        case 10:
        case 11:
        case 12:
        case 15:
        case 16:
        case 33:
        case 34:
        case 46:
        case 47:
            return 15;
        case 17:
            return 16;
        case 5:
            return 13;
        case 18:
        case 19:
            return 6;
        case 20:
            return 5;
        case 1:
            return 17;
        case 2:
            return 18;
        case 3:
            return 19;
        case 30:
            return 27;
        case 29:
            return 26;
        case 31:
            return 29;
        case 32:
            return 30;
        case 39:
            return 32;
        case 40:
            return 12;
        case 25:
        case 26:
        case 27:
        case 28:
            return 33;
        default:
            return 4;
    }
}

int LobbyPhase::IsFinished() {
    return ILobby::GetInstance()->IsFinalized();
}

void LobbyPhase::Update() {
    ILobby::GetInstance()->Update();
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
