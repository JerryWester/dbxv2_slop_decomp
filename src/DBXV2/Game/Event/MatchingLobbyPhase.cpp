#include "Game/Event/MatchingLobbyPhase.h"
#include "Game/Common/System/ResetManager.h"
#include "Game/Lobby/CharaPet.h"
#include "XG/Heap.h"
#include <string>

namespace XG {
namespace Game {

// GUESS: names. Neighbor of the LobbyPreload constructor (0x1404bdb30).
class LobbyPreload {
public:
    static LobbyPreload* GetInstance();  // 0x1404bdbd0
    void FuncBDCB0();                    // sub_1404bdcb0
};

namespace Event {

// GUESS: global services whose refresh hook is an empty, folded member (0x14001f580).
struct EditService {
    void Refresh();
};
extern EditService* g_141568330;
extern EditService* g_141568338;

struct Service690F10 {
    void Func6911C0(int first, int second);  // sub_1406911c0
};
Service690F10* sub_140690f10();

// Start position of the player; the lobby's setup code reads it.
extern int g_14158b280;          // 1: use the named position
extern std::string g_1414b8cb8;  // name of the position
extern int g_14158b284;
extern int g_14158b288;

IPhase* MatchingLobbyPhase::Create(int mode) {
    return XG_NEW MatchingLobbyPhase();
}

void MatchingLobbyPhase::Finish() {
    Common::System::ResetManager::GetInstance()->SetPermission(1);
}

int MatchingLobbyPhase::IsFinished() {
    return IMatchingLobby::GetInstance()->IsFinalized();
}

void MatchingLobbyPhase::Start() {
    Common::System::ResetManager::GetInstance()->SetPermission(0);
    LobbyPreload::GetInstance()->FuncBDCB0();
    g_14158b280 = 1;
    g_1414b8cb8 = "_initPos";
    g_14158b284 = 0;
    g_14158b288 = 0;
    if (!Lobby::CLobbyNetControl::GetInstance()->IsStarted()) {
        Lobby::CLobbyNetControl::GetInstance()->Start();
    }
    IMatchingLobby::GetInstance()->Initialize();
    g_141568338->Refresh();
    g_141568330->Refresh();
    sub_140690f10()->Func6911C0(1, 0);
}

void MatchingLobbyPhase::Update() {
    IMatchingLobby::GetInstance()->Update();
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
