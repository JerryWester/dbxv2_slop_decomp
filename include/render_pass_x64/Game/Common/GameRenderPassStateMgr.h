#pragma once
// XG::Game::Common::GameRenderPassStateMgr: the per-frame render state the game
// hands to the render pass, the per-target settings, and the split-screen
// layout (which screen renders into which buffer, and the screen rectangles).
#include "XG/Api.h"
#include "XG/NonCopyable.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Common {

// GUESS: field meanings are unknown except where named.
struct GameRenderPassState {
    GameRenderPassState()
        : unk00(0), unk04(0), unk08(0), unk0c(0), unk10(0), unk14(0), unk18(0), unk1c(0), unk20(0), unk24(0),
          unk28(0), divided(0), unk30(0), unk34(0), unk38(0), unk3c(0), frame_rate(60.0f), unk44(0), unk48(0),
          unk4c(0), unk50(0) {}

    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    int unk1c;
    int unk20;
    int unk24;
    int unk28;
    int divided;       // 0x2c set while two screens render
    int unk30;
    int unk34;
    int unk38;
    int unk3c;
    float frame_rate;  // 0x40
    int unk44;
    int unk48;
    int unk4c;
    int unk50;
    int unk54;
    int unk58;
    int unk5c;
    int unk60;
};

struct GameRenderPassTargetState {
    GameRenderPassTargetState()
        : unk00(0.5f), unk04(9.0f), unk08(3.0f), unk0c(0.6f), unk10(0), unk14(0), unk18(0), unk1c(1.0f),
          unk20(1.0f), unk24(0), unk28(0), unk2c(0), unk40(0), unk44(0), unk48(1.0f), unk4c(1.0f), unk50(0),
          unk54(3.0f), unk58(0), unk5c(1.0f), unk60(0), unk64(0), unk68(1.0f), unk6c(0), unk70(0) {
        color.r = 1.0f;
        color.g = 1.0f;
        color.b = 1.0f;
        color.a = 1.0f;
    }

    float unk00;
    float unk04;
    float unk08;
    float unk0c;
    int unk10;
    int unk14;
    int unk18;
    float unk1c;
    float unk20;
    float unk24;
    float unk28;
    float unk2c;
    Eva::EmColor color;  // 0x30
    float unk40;
    float unk44;
    float unk48;
    float unk4c;
    float unk50;
    float unk54;
    float unk58;
    float unk5c;
    float unk60;
    float unk64;
    float unk68;
    float unk6c;
    float unk70;
};

// One screen's quad: four corners with position and texture coordinate.
struct DividedScreenRect {
    struct Vertex {
        float position[2];  // 0..1
        float texcoord[2];
    };

    DividedScreenRect() {
        vertices[0].position[0] = 0.0f;
        vertices[0].position[1] = 0.0f;
        vertices[0].texcoord[0] = 0.0f;
        vertices[0].texcoord[1] = 0.0f;
        vertices[1].position[0] = 0.0f;
        vertices[1].position[1] = 1.0f;
        vertices[1].texcoord[0] = 0.0f;
        vertices[1].texcoord[1] = 1.0f;
        vertices[2].position[0] = 1.0f;
        vertices[2].position[1] = 0.0f;
        vertices[2].texcoord[0] = 1.0f;
        vertices[2].texcoord[1] = 0.0f;
        vertices[3].position[0] = 1.0f;
        vertices[3].position[1] = 1.0f;
        vertices[3].texcoord[0] = 1.0f;
        vertices[3].texcoord[1] = 1.0f;
    }

    Vertex vertices[4];  // corners (0,0) (0,1) (1,0) (1,1)
};

class RENDERPASS_API GameRenderPassStateMgr : public NonCopyable<GameRenderPassStateMgr> {
public:
    enum { SCREEN_NUM_MAX = 2 };

    GameRenderPassStateMgr();
    // GUESS: empty and defined out of sight; Uninstantiate calls it, and the
    // linker folded it into NonCopyable<CommonSceneShadow>::~NonCopyable.
    ~GameRenderPassStateMgr();

    static GameRenderPassStateMgr* Instantiate(const char* name, int line, const char* file);
    void Uninstantiate();

    void UpdateState(const GameRenderPassState& state);
    void GetCurrentState(GameRenderPassState& state) const;
    void UpdateTargetState(const GameRenderPassTargetState& state);
    void UpdateTargetState(const GameRenderPassTargetState& state, unsigned int screen);
    void GetCurrentTargetState(GameRenderPassTargetState& state) const;
    void GetCurrentTargetState(GameRenderPassTargetState& state, unsigned int screen) const;

    void UpdateScreenState(unsigned int screen_num, float divide_line);
    unsigned int GetScreenCurrentScreenIndex() const;
    unsigned int GetRenderingScreenNum() const;
    unsigned int GetPresentScreenNum() const;
    unsigned int GetScreenCurrentRenderTargetIndex() const;
    void GetScreenDivideLineParams(float& angle) const;
    unsigned int GetScreenPresentBufferIndex(unsigned int screen) const;
    unsigned int GetScreenRenderBufferIndex(unsigned int screen) const;
    const DividedScreenRect& GetDividedScreenRect(unsigned int screen) const;

private:
    struct BufferIndex {
        BufferIndex() : present(0), render(0) {}
        void Set(unsigned int present_, unsigned int render_) {  // GUESS: name
            present = present_;
            render = render_;
        }

        unsigned int present;
        unsigned int render;
    };

    void calcDividedScreenRect(unsigned int screen_num, float angle);

    GameRenderPassState m_state;                                     // 0x000
    GameRenderPassTargetState m_target_states[SCREEN_NUM_MAX];       // 0x070
    unsigned int m_current_screen_index;                             // 0x170
    unsigned int m_rendering_screen_num;                             // 0x174
    unsigned int m_present_screen_num;                               // 0x178
    unsigned int m_current_render_target_index;                      // 0x17c
    float m_divide_line_angle;                                       // 0x180
    DividedScreenRect m_rects[SCREEN_NUM_MAX];                       // 0x184
    BufferIndex m_buffer_indices[SCREEN_NUM_MAX];                    // 0x204
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
