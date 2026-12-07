#pragma once
// XG::Game::Common::SceneColorPaletteManager: a 16x16 table of colours drawn
// once into a small canvas, which shaders look colours up in by index.
#include "XG/Api.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmSprite.h"
#include "RenderPass/RenderPass.h"

namespace XG {
namespace Eva { class EmDrawContext; class EmTask; }
namespace Game {
namespace Common {

class RENDERPASS_API SceneColorPaletteManager {
public:
    // One entry of the palette.
    struct PaletteParam {
        Eva::EmColor32 color;
    };

    SceneColorPaletteManager();
    virtual ~SceneColorPaletteManager();

    void Initialize();
    void Finalize();

    void SetColorPaletteParam(int index, const PaletteParam& param);
    const PaletteParam& GetColorPaletteParam(int index) const;

    void MakeColorPaletteCanvasDesc(Eva::EmCanvasDesc& desc) const;
    void RegisterCanvas(unsigned int canvas);
    void MakeColorPaletteRenderPassTaskState(int arg, RenderPass::SubScenePriority priority);
    void DrawColorPalette(Eva::EmDrawContext* context) const;

private:
    static void taskProcRender(Eva::EmTask& task);

    int m_initialized;             // 0x008
    int m_drawn;                   // 0x00c set once the canvas holds the current palette
    PaletteParam m_params[0x100];  // 0x010
    unsigned int m_canvas;         // 0x410
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
