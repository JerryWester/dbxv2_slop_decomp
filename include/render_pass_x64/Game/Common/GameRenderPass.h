#pragma once
// XG::Game::Common::GameRenderPass: the game's render pass. Only what the
// decompiled callers use is declared so far.
#include "XG/Api.h"
#include <xmmintrin.h>
#include "XG/Singleton.h"
#include "Eva/EmMath.h"

namespace XG { namespace Eva { class EmDrawContext; } }

namespace XG {
namespace Game {
namespace Common {

// GUESS: values are not named yet.
enum CanvasId { };

class RENDERPASS_API GameRenderPass : public Singleton<GameRenderPass> {
public:
    // GUESS: names. SceneSSPLManager copies it and checks only `enable`.
    // 16-byte aligned: the copy lands in an aligned stack slot.
    struct SSPLConfig {
        union {
            __m128 v;
            struct {
                int enable;
                int unk04;
                int unk08;
                int unk0c;
            };
        };
    };

    GameRenderPass();
    virtual ~GameRenderPass();

    unsigned int GetTextureHandle(CanvasId id);
    SSPLConfig GetSSPLConfig() const { return m_sspl_config; }  // GUESS: name

    static void DrawRectangleScreenViewPos(Eva::EmDrawContext* context, float x, float y, float w, float h,
                                           float u, float v);

private:
    GameRenderPass(const GameRenderPass&);
    GameRenderPass& operator=(const GameRenderPass&);

    unsigned char m_unk008[0x1018];
    SSPLConfig m_sspl_config;  // 0x1020
    unsigned char m_unk1030[0x60];

public:
    // GUESS: name. x is the edge width the portrait edge filter uses.
    Eva::EmVector m_portrait_edge;  // 0x1090
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
