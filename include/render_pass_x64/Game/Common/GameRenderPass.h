#pragma once
// XG::Game::Common::GameRenderPass: the game's render pass. Only what the
// decompiled callers use is declared so far.
#include "XG/Api.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {

// GUESS: values are not named yet.
enum CanvasId { };

class RENDERPASS_API GameRenderPass : public Singleton<GameRenderPass> {
public:
    GameRenderPass();
    virtual ~GameRenderPass();

    unsigned int GetTextureHandle(CanvasId id);

private:
    GameRenderPass(const GameRenderPass&);
    GameRenderPass& operator=(const GameRenderPass&);
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
