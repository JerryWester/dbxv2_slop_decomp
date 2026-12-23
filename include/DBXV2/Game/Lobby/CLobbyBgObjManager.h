#pragma once
#include <string>

#include "Game/Lobby/CDataManager.h"
#include "Game/Lobby/CLobbyBGObject.h"
#include "Game/Lobby/CameraManager.h"

namespace XG {
namespace Game {
namespace Lobby {

// GUESS: name. What Add makes an object from.
struct LobbyBGObjectEntry {
    int m_unk00;
    unsigned char m_pad04[0x24];
    LobbyBGObjectParam m_param28;  // +0x28, starts with the number of the map
    std::string m_name30;          // +0x30
};

// XG::Game::Lobby::CLobbyBgObjManager, vtable 0x14109d210, which owns the
// background objects of the lobby. Method names are GUESSES.
class CLobbyBgObjManager : public CSingleton<CLobbyBgObjManager> {
public:
    CLobbyBgObjManager();                         // 0x140484e50
    ~CLobbyBgObjManager() override { Release(); }  // deleting 0x140484f40
    int Add(const LobbyBGObjectEntry* entry);     // 0x140485000 the number, -1: no room
    int Find(const LobbyBGObjectEntry* entry);    // 0x1404850f0 by name and map
    int sub_1404851c0(unsigned int index) const;  // 0x1404851c0 (folded) the number at a place
    void sub_1404851e0();                         // 0x1404851e0
    void Initialize(unsigned int capacity);       // 0x140485270
    void Remove(unsigned int id);                 // 0x140485340
    void Show();                                  // 0x140485410
    void sub_140485490();                         // 0x140485490
    void Hide();                                  // 0x140485520
    void RemoveFinished();                        // 0x1404855a0

private:
    void Release() {
        while (m_objects.GetCount() > 0) {
            Remove(sub_1404851c0(0));
        }
    }

    Utility::CDataManager<CLobbyBGObject> m_objects;  // +0x08
};
static_assert(sizeof(CLobbyBgObjManager) == 0x28, "CLobbyBgObjManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
