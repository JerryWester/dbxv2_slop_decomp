#include "Game/Battle/TtlLoadVsCore.h"

namespace XG {
namespace Game {
namespace Battle {

TtlLoadVsCore::~TtlLoadVsCore() {
    if (g_ttl_load_sys_81c0 != nullptr) {
        g_ttl_load_sys_81c0->Func1580C0(0);
    }

    m_sampler.Finalize();
    ReleaseCharacterFiles(&m_char_files);
    Func883C00();

    if (m_buf210 != nullptr) {
        delete[] m_buf210;
        m_buf210 = nullptr;
    }
    if (m_buf218 != nullptr) {
        delete[] m_buf218;
        m_buf218 = nullptr;
    }

    g_ttl_load_sys_81d0->Func668700();

    if (static_cast<int>(g_ttl_load_vec_7a58.size()) > 30 &&
        g_ttl_load_vec_7a58[30] != nullptr &&
        m_flag10d0 != 0) {
        TtlLoadFunc348520(30, 0);
    }

    if (m_obj10c8 != nullptr) {
        delete m_obj10c8;
        m_obj10c8 = nullptr;
    }
    if (m_obj10c0 != nullptr) {
        delete m_obj10c0;
        m_obj10c0 = nullptr;
    }

    Common::GameRenderPass::GetInstancePtr()->FinalizeMenuLoadVS();

    TtlLoadGetResMgr()->vf11(4)->vf00(0);

    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    if (portfolio != nullptr) {
        for (int i = 0; i < 6; ++i) {
            if (m_canvas_ids[i] != 0xffffffffu) {
                Eva::EmCanvas* canvas = portfolio->GetCanvas(m_canvas_ids[i]);
                if (canvas != nullptr) {
                    canvas->SetNoResize(0);
                }
            }
        }
    }

    for (unsigned int i = 0; i < 18; ++i) {
        if (m_textures[i] != nullptr) {
            m_textures[i]->Uninstantiate();
        }
    }

    if (m_res10d8 != nullptr) {
        m_res10d8->Release();
    }
    m_res10d8 = nullptr;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
