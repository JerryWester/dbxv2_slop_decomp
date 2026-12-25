#pragma once
#include <string>
#include <vector>

#include "Eva/EmMath.h"
#include "Game/Lobby/CActionCursor.h"
#include "Game/Lobby/CLobbyCtrlProc.h"
#include "Game/Lobby/CSingleton.h"
#include "Job/Helper.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Common {
class OggyBase;
}

namespace Lobby {

// GUESS: name and meaning. A place of the map with a radius, set by SetArea.
struct LobbyControlArea {
    LobbyControlArea()
        : m_position(Eva::EmMathConst::vW), m_radius_squared(0.0f), m_unk34(0.0f), m_unk58(0), m_unk5c(0),
          m_unk60(-1), m_unk64(-1) {}

    std::vector<void*> m_unk00;  // GUESS: type
    Eva::EmVector m_position;    // +0x20
    float m_radius_squared;      // +0x30
    float m_unk34;               // +0x34
    std::string m_name;          // +0x38
    int m_unk58;                 // +0x58
    int m_unk5c;                 // +0x5c
    int m_unk60;                 // +0x60
    int m_unk64;                 // +0x64
};
static_assert(sizeof(LobbyControlArea) == 0x70, "LobbyControlArea size");

// Only the slot that CControl uses.
class LobbyControlView {
public:
    virtual ~LobbyControlView();
    virtual void vf01();
    virtual void vf02(Eva::EmDrawContext* context);
};

// XG::Game::Lobby::CControl, the flow of the lobby: its steps, and the jobs that draw a frame of it. Bases and their
// places are from RTTI (vtables 0x141087c88 and 0x141087c98). Only the drawing part is reviewed.
// GUESS: the names of all methods and members.
class CControl : public CSingleton<CControl>, public CLobbyCtrlProc<CControl>, public Job::Helper {
public:
    CControl();           // 0x1403d1a40
    virtual ~CControl();  // expanded in the deleting destructor 0x1403d2160

    void FinishJob(Job::HandlePrefix* job);  // 0x1403d31d0
    void QueueDrawJobs();                    // 0x1403d32d0
    void UpdateFront();                      // 0x1403d3590 updates m_front220 and draws it
    static int GetMapKind();                 // 0x1403d5230

    int sub_1403d55a0();              // 0x1403d55a0
    int sub_1403d5750();              // 0x1403d5750
    void sub_1403d75d0(int arg);      // 0x1403d75d0 uses CLobbySound
    int sub_1403e27d0(int arg);       // 0x1403e27d0 asks CMap whether it is ready
    void sub_1403e2ba0(const std::string& name);  // 0x1403e2ba0 looks for an object of CLobbyBgObjManager
    int sub_1403e2d90(int arg);       // 0x1403e2d90 looks for an object of CLobbyBgObjManager
    void SetArea(const std::string& name, const std::string& place, float radius, float arg);  // 0x1403e37d0
    void sub_1403e3990(int arg);      // 0x1403e3990 sets a value of CMap
    void SetPlayerSubBuffer(int enable);  // 0x1403e9070
    void FlushVfx(float elapsed);        // 0x1403e96e0, the argument (GUESS: the time) is not used

private:
    // The jobs of a frame.
    void DrawFrontJob(Job::HandlePrefix* job);         // 0x1403d5a90
    void DrawBillBoardsJob(Job::HandlePrefix* job);    // 0x1403d5c10
    void DrawUnk178Job(Job::HandlePrefix* job);        // 0x1403d5e60
    void QueueHudJob(Job::HandlePrefix* job);          // 0x1403d5f60
    void DrawCharaJob(Job::HandlePrefix* job);         // 0x1403d61f0
    void DrawNamesJob(Job::HandlePrefix* job);         // 0x1403d62f0
    void DrawMapJob(Job::HandlePrefix* job);           // 0x1403d64e0
    void DrawHudJob(Job::HandlePrefix* job);           // 0x1403d65c0
    void DrawOtherCharaJob(Job::HandlePrefix* job);    // 0x1403d6910
    void FinishRenderMainJob(Job::HandlePrefix* job);  // 0x1403d6a10
    void RenderJob(Job::HandlePrefix* job);            // 0x1403d6a50
    void SubmitCharas(float elapsed);                  // 0x1403d6c20, the time (GUESS) is not used
    void DrawMapEffectsJob(Job::HandlePrefix* job);    // 0x1403d6f00

    void QueueJob(int section, void (CControl::*callback)(Job::HandlePrefix*), void* target);
    // Whether step 0x1c shows the lobby and not its menu.
    int IsLobbyShown() const { return m_unk648 == 0 && (m_menu190 == nullptr || m_unk188 > 1); }

    unsigned char m_pad068[0x8];
    CActionCursor m_cursor;            // +0x070
    int m_unk110;                      // +0x110, -1: no cursor
    LobbyControlView* m_view118;       // +0x118
    unsigned char m_pad120[0x10];
    LobbyControlArea* m_area;          // +0x130
    unsigned char m_pad138[0x18];
    Common::OggyBase* m_menu150;       // +0x150
    Common::OggyBase* m_menu158;       // +0x158
    Common::OggyBase* m_menu160;       // +0x160
    Common::OggyBase* m_menu168;       // +0x168
    int m_unk170;                      // +0x170, not 0: the text log is not drawn
    Common::OggyBase* m_menu178;       // +0x178
    Common::OggyBase* m_menu180;       // +0x180
    unsigned int m_unk188;             // +0x188
    Common::OggyBase* m_menu190;       // +0x190
    Common::OggyBase* m_menu198;       // +0x198
    Common::OggyBase* m_menu1a0;       // +0x1a0
    int m_unk1a8;                      // +0x1a8, not 0: the map and the characters are not drawn
    unsigned char m_pad1ac[0x1c];
    Monitor m_monitor;                 // +0x1c8, guards the list of the jobs
    unsigned char m_pad1f0[0x28];
    Common::OggyBase* m_front218;      // +0x218
    Common::OggyBase* m_front220;      // +0x220
    unsigned char m_pad228[0x418];
    Common::OggyBase* m_menu640;       // +0x640
    int m_unk648;                      // +0x648
    unsigned char m_pad64c[0x10];

public:
    int m_unk65c;                     // +0x65c
    int m_unk660;                     // +0x660
    unsigned char m_pad664[0xac];
};
static_assert(sizeof(CControl) == 0x710, "allocation size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
