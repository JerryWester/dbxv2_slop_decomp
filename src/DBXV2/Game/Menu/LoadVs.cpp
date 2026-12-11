#include "Game/Menu/LoadVs.h"
#include "Game/Common/GameRenderPass.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmTexture.h"
#include "Eva/EmDrawContext.h"
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

// The original client imports this explicit render-pass specialization's data.
namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
}

namespace {
// Same external texture service contract FesReceptionState uses: slot 17
// looks up an entry by id, whose slot 0 releases it.
struct TextureServiceResult {
    struct Interface { void (*release)(TextureServiceResult* self, int value); };
    const Interface* table;
};
struct TextureServicePrefix {
    struct Interface {
        void* unknown_slots[17];
        TextureServiceResult* (*lookup)(TextureServicePrefix* self, int id);
    };
    const Interface* table;
};
}  // namespace

namespace XG {
namespace Game {
namespace Menu {

void* sub_140790710();

// GUESS: names. Same global menu service RoomControl calls (dat_1415681d0).
struct LoadVsMenuMain {
    void Func668700();  // sub_140668700
};
extern LoadVsMenuMain* g_1415681d0;

// GUESS: names. Global pointer table (dat_141587a58); entry 30 gates the
// sub_140348520(30, 0) call.
extern std::vector<void*> g_141587a58;
void sub_140348520(int index, int value);

extern LoadVsSystem* g_1415681c0;  // dat_1415681c0

LoadVs::~LoadVs() {
    m_sampler.Finalize();
    Battle::ReleaseCharacterFiles(&m_chara_files);
    ReleaseParts();

    if (m_buf210 != nullptr) {
        XG::HeapFree(m_buf210);
        m_buf210 = nullptr;
    }
    if (m_buf218 != nullptr) {
        XG::HeapFree(m_buf218);
        m_buf218 = nullptr;
    }

    g_1415681d0->Func668700();

    if (static_cast<int>(g_141587a58.size()) > 30 && g_141587a58[30] != nullptr && m_flag10b0 != 0) {
        sub_140348520(30, 0);
    }

    if (m_child10a8 != nullptr) {
        delete m_child10a8;
        m_child10a8 = nullptr;
    }
    if (m_child10a0 != nullptr) {
        delete m_child10a0;
        m_child10a0 = nullptr;
    }

    Common::GameRenderPass::GetInstancePtr()->FinalizeMenuLoadVS();

    auto* service = static_cast<TextureServicePrefix*>(sub_140790710());
    auto* result = service->table->lookup(service, 4);
    result->table->release(result, 0);

    if (Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance()) {
        for (int i = 0; i < 6; ++i) {
            if (m_canvas_ids[i] != 0xffffffffu) {
                if (Eva::EmCanvas* canvas = portfolio->GetCanvas(m_canvas_ids[i])) {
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
}

void LoadVs::vf17(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4 && static_cast<int>(event->first_number) == 0) {
        g_1415681c0->m_flags24 |= 0x800;
        for (int i = 0; i < 6; ++i) {
            if (m_players[i] != nullptr) m_players[i]->vf34(0);
        }
        if (static_cast<int>(g_141587a58.size()) > 30 && g_141587a58[30] != nullptr && m_flag10b0 != 0) {
            sub_140348520(30, 0);
            m_flag10b0 = 0;
        }
        m_statef00 = 10;
    }
}

void LoadVs::vf20(Eva::EmDrawContext* context) {
    DrawPlayers(context);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->ApplyPriority();
    if (m_child10a0 != nullptr) {
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
        m_child10a0->vf11(context);
    }
    device->PopPriority();
}

void LoadVs::vf21() {
    Load::vf21();
    if (m_child10a0 != nullptr) m_child10a0->vf21();
}

int LoadVs::vf22() {
    if (Load::vf22()) {
        if (m_child10a0 == nullptr || m_child10a0->vf22()) return 1;
    }
    return 0;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
