#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// External menu cleanup observed before BaseSe destruction in this wrapper.
void sub_14066dbd0(OggyBase* self);

// RTTI identifies BaseSe directly. No additional member storage is accessed
// by the listed methods; this is not a complete original layout/API claim.
class LobbyMenuHud : public OggyBaseSe {
public:
    LobbyMenuHud();
    ~LobbyMenuHud() override { sub_14066dbd0(this); }
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override; // Shared external thunk.
    // GUESS: names, from observed indexed UI writes; other semantics unknown.
    void SetFlag(int enabled);
    void ResetValue();
    void RefreshCounter();
};
static_assert(sizeof(LobbyMenuHud) == 0x1f0, "observed owning allocation");
}}}  // namespace XG::Game::Menu
