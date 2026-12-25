#include "Game/Menu/MenuDraw.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Menu/Character.h"
#include "Game/Menu/Main.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;

namespace Game {
namespace Common {
extern SubSceneProcedureManager* g_1415681d8;
}
namespace Menu {

// Retail has SetProcedures as a function and expands the same body in Initialize
// and ResetProcedures.
inline void MenuDraw::SetImpl(const MenuSlotTable& procedures) {
    Common::SubSceneProcedureManager* manager = Common::g_1415681d8;
    for (unsigned int i = 0; i < 20; ++i) manager->Set(i, procedures.m_ptrs[i]);
}

void MenuDraw::Initialize(const void* param) {
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    Common::GameRenderPassStateMgr* states = pass->GetGRPStateMgr();
    pass->ResetGameRenderPassState();
    pass->InitializeDynToonRenderer();
    pass->InitializeDynToonLight();
    pass->InitializeSSPL();
    pass->InitializePostFx(Common::GetFrameRateMultiplier(), 1);
    pass->SetFrameRate(Common::GetFrameRateMultiplier());
    {
        Common::GameRenderPassState state;
        states->GetCurrentState(state);
        state.unk00 = 1;
        state.unk04 = 1;
        state.unk28 = 0;
        states->UpdateState(state);
    }
    pass->Start(0x33b);
    MenuSlotTable procedures;
    procedures.m_ptrs[5] = &DrawCharacterShadows;
    procedures.m_ptrs[7] = &DrawCharacters;
    SetImpl(procedures);
}

void MenuDraw::Finalize() {
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    Common::g_1415681d8->Clear();
    pass->Stop();
    pass->FinalizePostFx();
    pass->FinalizeSSPL();
    pass->FinalizeDynToonLight();
    pass->FinalizeDynToonRenderer();
    pass->ResetGameRenderPassState();
}

void MenuDraw::ResetProcedures() {
    MenuSlotTable procedures;
    procedures.m_ptrs[5] = &DrawCharacterShadows;
    procedures.m_ptrs[7] = &DrawCharacters;
    SetImpl(procedures);
}

void MenuDraw::SetProcedures(const MenuSlotTable& procedures) {
    SetImpl(procedures);
}

void MenuDraw::GetProcedures(MenuSlotTable& procedures) const {
    Common::SubSceneProcedureManager* manager = Common::g_1415681d8;
    for (unsigned int i = 0; i < 20; ++i) procedures.m_ptrs[i] = manager->Get(i);
}

void MenuDraw::GetParam(Common::GameRenderPassState& param) const {
    Common::GameRenderPass::GetInstancePtr()->GetGRPStateMgr()->GetCurrentState(param);
}

void MenuDraw::SetParam(const Common::GameRenderPassState& param) {
    Common::GameRenderPass::GetInstancePtr()->GetGRPStateMgr()->UpdateState(param);
}

void MenuDraw::DrawCharacters(Eva::EmDrawContext* context) {
    Main* menu = Main::GetInstancePtr();
    if (menu == nullptr || context == nullptr) return;
    const int num = menu->GetCharacterNum();
    for (int i = 0; i < num; ++i) {
        Character* character = menu->GetCharacter(i);
        if (character != nullptr) character->DrawAfter(context);
    }
}

void MenuDraw::DrawCharacterShadows(Eva::EmDrawContext* context) {
    Main* menu = Main::GetInstancePtr();
    if (menu == nullptr || context == nullptr) return;
    const int num = menu->GetCharacterNum();
    for (int i = 0; i < num; ++i) {
        Character* character = menu->GetCharacter(i);
        if (character != nullptr) character->DrawShadow(context);
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
