#pragma once
#include "Eva/EmCamera.h"
#include "Game/Lobby/CSingleton.h"
#include "Game/Lobby/Command.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

// The camera of the player, vtable not reviewed. GUESS: signatures.
class CameraLocal {
public:
    virtual ~CameraLocal();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual Eva::EmCamera* vf19();
    virtual void vf20();
    virtual void* vf21();

    void sub_1403b84f0(ILobbyChara* chara);             // 0x1403b84f0
    void sub_1403b87b0();                               // 0x1403b87b0
    void sub_1403b8af0(float elapsed, Command* command);  // 0x1403b8af0
};

// RTTI: the player's own character in the lobby. GUESS: every member and
// method name.
class CLobbyPlayer : public ILobbyChara, public CSingleton<CLobbyPlayer> {
public:
    CLobbyPlayer();                    // 0x1404b0250
    virtual ~CLobbyPlayer() override {  // deleting 0x1404b02e0
        if (m_camerabe8 != nullptr) {
            delete m_camerabe8;
            m_camerabe8 = nullptr;
        }
        vf19();
    }

    CameraLocal* GetCamera();  // 0x1404b0380
    void sub_1404b0630();      // 0x1404b0630 the camera, for this character
    int sub_1404b08a0();       // 0x1404b08a0 bit 18 of the flags at +0x3c8

    // Questions to the pad, one method of LobbyCommandPad each.
    int sub_1404b08b0();  // 0x1404b08b0
    int sub_1404b08d0();  // 0x1404b08d0
    int sub_1404b08f0();  // 0x1404b08f0
    int sub_1404b0910();  // 0x1404b0910
    int sub_1404b0970();  // 0x1404b0970
    int sub_1404b0990();  // 0x1404b0990
    int sub_1404b09b0();  // 0x1404b09b0
    int sub_1404b09d0();  // 0x1404b09d0
    int sub_1404b0a40();  // 0x1404b0a40
    int sub_1404b0a60();  // 0x1404b0a60

    int sub_1404b0930() const;     // 0x1404b0930, not reviewed
    int sub_1404b09f0();           // 0x1404b09f0 bit 19 of the flags at +0x3b4
    int CanAct();                  // 0x1404b0a00 not in the air by itself, no teleport, no script
    int CanActOnFoot();            // 0x1404b0a80 the same and not on a ride
    void sub_1404b0ad0();          // 0x1404b0ad0 clears what 0x1404b08a0 asks for
    void StopInput();              // 0x1404b0ae0 also ends a ride
    void sub_1404b0b10();          // 0x1404b0b10
    void CameraJob(Job::HandlePrefix* job);  // 0x1404b0b30

private:
    CameraLocal* m_camerabe8;  // +0xbe8, owned
    int m_unkbf0;              // +0xbf0
};
static_assert(sizeof(CLobbyPlayer) == 0xc00, "CLobbyPlayer size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
