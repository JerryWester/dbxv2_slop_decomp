#pragma once
#include "Game/Common/GameRenderPassStateMgr.h"
#include "Game/Common/SubSceneProcedureManager.h"

namespace XG { namespace Game { namespace Menu {

// The functions that draw the parts of a scene. The number is a signed int in the
// constructor (retail: an 8x-unrolled loop of two iterations plus four).
struct MenuSlotTable {
    MenuSlotTable() {
        for (int i = 0; i < 20; ++i) m_ptrs[i] = nullptr;
    }
    Common::SubSceneProcedureManager::Procedure m_ptrs[20];
};

// Sets up the render pass for the scene of the menus. No function reads the
// object itself. GUESS: all names.
class MenuDraw {
public:
    void Finalize();                                            // 0x14067f710
    void GetParam(Common::GameRenderPassState& param) const;    // 0x14067f770
    void GetProcedures(MenuSlotTable& procedures) const;        // 0x14067f790
    void Initialize(const void* param);                         // 0x14067f7e0, param is not used
    void ResetProcedures();                                     // 0x14067f960
    void SetParam(const Common::GameRenderPassState& param);    // 0x14067fa10
    void SetProcedures(const MenuSlotTable& procedures);        // 0x14067fa30

private:
    void SetImpl(const MenuSlotTable& procedures);
    static void DrawCharacters(Eva::EmDrawContext* context);        // 0x14067fa80
    static void DrawCharacterShadows(Eva::EmDrawContext* context);  // 0x14067fb00
};
extern MenuDraw* g_14158ced8;

}}}  // namespace XG::Game::Menu
