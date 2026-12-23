#pragma once
#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}

namespace Game {
namespace Lobby {
class ILobbyChara;

// Sets the render pass of the lobby up and submits the jobs that draw a character into its sub scenes.
// RTTI: XG::Game::Lobby::CRenderPass, vtable 0x14108c978. GUESS: the names of the methods and members.
class CRenderPass : public CSingleton<CRenderPass> {
public:
    CRenderPass();                                   // 0x140412560
    virtual ~CRenderPass() override { Finalize(); }  // deleting 0x1404125e0

    void Finalize();    // 0x140412900
    void Initialize();  // 0x140412990

    // The jobs of one character; the number is the sub scene.
    void SubmitDraw7(ILobbyChara* chara);   // 0x140412710
    void SubmitDrawMain(ILobbyChara* chara);  // 0x140412790 sub scene 1, and 21, 2 and 22 if the model has parts for them
    void SubmitDraw20(ILobbyChara* chara);  // 0x140412890

    void DrawMap(Eva::EmDrawContext* context);                  // expanded
    void DrawReflectionIfEnabled(Eva::EmDrawContext* context);  // expanded
    void DrawReflection(Eva::EmDrawContext* context);  // 0x140412ff0

private:
    int m_initialized8;
    unsigned char m_unkc[0x280];  // only cleared here
    bool m_unk28c;
};
static_assert(sizeof(CRenderPass) == 0x290, "allocation size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
