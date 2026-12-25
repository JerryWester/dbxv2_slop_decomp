#pragma once
#include <string>
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Job {
struct HandlePrefix;
}

namespace Game {
namespace Battle {
class CharacterFileHandle;
}

namespace Lobby {

class ILobbyNpcOwnedBase {
public:
    virtual ~ILobbyNpcOwnedBase();
};

// Loads the script of a character. RTTI: XG::Game::Lobby::CLobbyScriptFileLoader, vtable 0x1410943b8.
class CLobbyScriptFileLoader {
public:
    // GUESS: the arguments, two values of CLobbyScriptDataManager.
    CLobbyScriptFileLoader(const void* script, const void* arg2);  // 0x14042c950
    virtual ~CLobbyScriptFileLoader();                             // deleting 0x14042cf20

private:
    std::string m_path08;                   // the folder and the name of the script
    std::string m_unk28;
    int m_unk48;
    int m_id4c;                             // the script id
    Battle::CharacterFileHandle* m_file50;
    const void* m_unk58;                    // arg2
};
static_assert(sizeof(CLobbyScriptFileLoader) == 0x60, "CLobbyScriptFileLoader size");

// GUESS: the names of the methods. Slot 3 (0x1404a9800) is not reviewed.
class ILobbyNpc : public ILobbyChara {
public:
    ILobbyNpc();
    virtual ~ILobbyNpc();
    virtual void vf02() override;

    int sub_1404a90c0() const;               // 0x1404a90c0 (+0xbe4)
    int GetScriptState() const;              // 0x1404a90d0
    const std::string& sub_1404a90f0() const;  // 0x1404a90f0 (+0xc20)
    const std::string& sub_1404a9100() const;  // 0x1404a9100 (+0xc00)
    void LoadScript(int id);                 // 0x1404a9110
    int HasScript() const;                   // 0x1404a9430
    void StopAi();                           // 0x1404a9440
    void SetScriptState(int state);          // 0x1404a9770
    void sub_1404a97a0(const std::string& value);  // 0x1404a97a0 (+0xc20)
    void sub_1404a97d0(const std::string& value);  // 0x1404a97d0 (+0xc00)

protected:
    int m_scriptStatebe0;               // 0xbe0 GUESS: 0 when a script was requested, 6 at first
    int m_unkbe4;                       // 0xbe4
    CLobbyScriptFileLoader* m_loaderbe8;  // 0xbe8
    ILobbyNpcOwnedBase* m_scriptbf0;    // 0xbf0 GUESS: the script that runs
    int m_scriptIdbf8;                  // 0xbf8
    std::string m_unkc00;               // 0xc00
    std::string m_unkc20;               // 0xc20
};
static_assert(sizeof(ILobbyNpc) == 0xc40, "ILobbyNpc size");

// A character that stands in the lobby. RTTI: XG::Game::Lobby::CLobbyNpc, vtable 0x1410a1200.
class CLobbyNpc : public ILobbyNpc {
public:
    CLobbyNpc();             // 0x1404a8df0
    virtual ~CLobbyNpc() {}  // deleting 0x1404a8fd0

    const int& sub_1404a90e0() const;  // 0x1404a90e0 (+0xc60)
    // GUESS: the arguments. Makes the character and registers its jobs.
    void Create(int mapId, const int& id, const int& isCurrentMap, int arg4, int arg5, int arg6);  // 0x1404a9230
    int sub_1404a9420() const;                            // 0x1404a9420 whether +0xc60 is set
    void sub_1404a9780(const Eva::EmVector& value);       // 0x1404a9780 (+0xc50)
    void sub_1404a9790(const Eva::EmVector& value);       // 0x1404a9790 (+0xc40)

private:
    // The jobs. The last four have the bodies of ILobbyChara; none is reviewed here.
    void UpdateJob(Job::HandlePrefix* job);      // 0x1404a9f50
    void sub_140489690(Job::HandlePrefix* job);  // 0x140489690
    void sub_140489850(Job::HandlePrefix* job);  // 0x140489850
    void sub_140489910(Job::HandlePrefix* job);  // 0x140489910
    void sub_140489960(Job::HandlePrefix* job);  // 0x140489960

    Eva::EmVector m_unkc40;  // 0xc40
    Eva::EmVector m_unkc50;  // 0xc50
    int m_unkc60;            // 0xc60 -1: none
};
static_assert(sizeof(CLobbyNpc) == 0xc70, "CLobbyNpc size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
