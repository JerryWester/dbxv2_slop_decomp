#include "Game/Lobby/CActionCursor.h"

#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Eva/IEmSpriteContainer.h"
#include "Eva/IEmSpriteNode.h"
#include "Eva/IEmSpriteSystem.h"
#include "XG/OggyManager.h"

namespace XG {
namespace Game {
namespace Lobby {

CActionCursor::CActionCursor() {
    m_container = nullptr;
    m_node = nullptr;
    m_unk70 = nullptr;
    m_ready = false;
    m_visible = 0;
}

CActionCursor::~CActionCursor() {
    Release();
    Eva::IEmSpriteSystem::GetInstance()->SetStepScale(1.0f);
}

void CActionCursor::Draw(Eva::EmDrawContext* context) {
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    if (!m_ready || !m_visible) {
        return;
    }
    Eva::EmViewportRange saved;
    saved.x = 0;
    saved.y = 0;
    saved.width = 0;
    saved.height = 0;
    saved.min_z = 0.0f;
    saved.max_z = 0.0f;
    context->GetGeDeviceContext()->GetViewport(saved);
    Eva::EmViewportRange viewport;
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = 0;
    viewport.height = 0;
    viewport.min_z = 0.0f;
    viewport.max_z = 0.0f;
    viewport.x = framework->GetViewportX();
    viewport.y = framework->GetViewportY();
    viewport.width = framework->GetViewportWidth();
    viewport.height = framework->GetViewportHeight();
    viewport.min_z = saved.min_z;
    viewport.max_z = saved.max_z;
    context->GetGeDeviceContext()->SetViewport(viewport);
    m_node->Draw(context);
    context->GetGeDeviceContext()->SetViewport(saved);
    if (m_unk70 != nullptr) {
        sub_140790710()->BeginDraw(context->GetGeDevice());
        m_textDraw.CallCb690(reinterpret_cast<std::uintptr_t>(context));
        sub_140790710()->SetDevice(context->GetGeDevice());
    }
}

void CActionCursor::Release() {
    Hide();
    if (m_node != nullptr) {
        m_node->Uninstantiate();
        m_node = nullptr;
    }
    if (m_container != nullptr) {
        m_container->Uninstantiate();
        m_container = nullptr;
    }
    if (m_textDraw.HasSlot()) {
        m_textDraw.ReleaseSlot();
    }
}

void CActionCursor::Hide() {
    if (m_node != nullptr) {
        m_node->Reset();
    }
    m_visible = 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
