#include "Game/Battle/TtlLoadVsCore.h"
#include "Game/Menu/LoadVs.h"
#include "Eva/EmDrawContext.h"
#include "Game/Menu/OggyBaseSe.h"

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

    for (int i = 0; i < sizeof(m_textures) / sizeof(m_textures[0]); ++i) {
        if (m_textures[i] != nullptr) {
            m_textures[i]->Uninstantiate();
        }
    }

    if (m_res10d8 != nullptr) {
        m_res10d8->Release();
    }
    m_res10d8 = nullptr;
}

void TtlLoadVsCore::vf17(const Menu::OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4 && static_cast<int>(event->first_number) == 0) {
        for (int i = 0; i < 6; ++i) {
            if (m_players[i] != nullptr) m_players[i]->vf34(0);
        }
        if (static_cast<int>(g_ttl_load_vec_7a58.size()) > 30 && g_ttl_load_vec_7a58[30] != nullptr &&
            m_flag10d0 != 0) {
            TtlLoadFunc348520(30, 0);
            m_flag10d0 = 0;
        }
        m_statef20 = 10;
    }
}

void TtlLoadVsCore::vf20(Eva::EmDrawContext* context) {
    DrawPlayers(context);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->ApplyPriority();
    if (m_obj10c0 != nullptr) {
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
        m_obj10c0->vf11(context);
    }
    device->PopPriority();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
