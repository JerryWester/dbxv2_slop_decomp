#include "Game/Lobby/CLobbyFrame.h"

#include <xmmintrin.h>

#include "Eva/EmDrawContext.h"
#include "Eva/EmMath.h"
#include "Eva/EmVertexDeclaration.h"
#include "RenderPass/RenderPass.h"

namespace XG {
namespace Game {
namespace Lobby {

CLobbyFrame::CLobbyFrame() {
    Reset();
}

void CLobbyFrame::Draw(Eva::EmDrawContext* context) {
    struct Vertex {
        float x, y, z;
        unsigned int color;

        void Set(float new_x, float new_y, float new_z, unsigned int new_color) {
            x = new_x;
            y = new_y;
            z = new_z;
            color = new_color;
        }
    };
    const float kHalf = 0.05f;  // half the height of a bar, in half screens
    const unsigned int kBlack = 0xff000000;

    if (m_state == kClosed) return;
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    Vertex* vertices = static_cast<Vertex*>(device->AllocCommandBuffer(sizeof(Vertex) * 4, 8));
    vertices[0].Set(-1.0f, -kHalf, 0.0f, kBlack);
    vertices[1].Set(-1.0f, kHalf, 0.0f, kBlack);
    vertices[2].Set(1.0f, -kHalf, 0.0f, kBlack);
    vertices[3].Set(1.0f, kHalf, 0.0f, kBlack);

    device->SetZBufferState(0, 0);
    device->SetAlphaTestState(0);
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    GE::Blend blend = {0x06250625};
    device->SetBlendState(0, blend);
    Eva::EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 1, -1);
    Eva::EmTechniqueContainer* techniques = Eva::EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(
        context, RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0xb3)));

    // The bars come in from outside of the picture.
    const float offset = (m_size - 0.5f) * 0.1f;
    const float places[2] = {1.0f - offset, offset - 1.0f};
    const float* place = places;
    for (int i = 0; i < 2; ++i, ++place) {
        const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
        Eva::EmMatrix world;
        for (int j = 0; j < 4; ++j) world.Row(j) = identity.Row(j);
        world.Row(3).x = 0.0f;
        world.Row(3).y = *place;
        world.Row(3).z = 0.0f;
        _MM_TRANSPOSE4_PS(world.r[0], world.r[1], world.r[2], world.r[3]);
        device->SetVertexShaderConstantF(0, &world.m[0][0], 4);
        device->DrawPrimitiveDirect(static_cast<Eva::EmPrimitiveType>(5), 2, vertices, sizeof(Vertex));
    }

    device->SetZBufferState(1, 1);
    device->SetAlphaTestState(0);
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    GE::Blend no_blend = {0x01220122};
    device->SetBlendState(0, no_blend);
}

void CLobbyFrame::Close() {
    if (m_state == kClosed) return;
    m_state = kClosing;
    m_time = 0.0f;
    m_size = 0.0f;
}

void CLobbyFrame::Open() {
    m_state = kOpening;
    m_time = 0.0f;
    m_size = 0.0f;
}

void CLobbyFrame::Update(float elapsed) {
    switch (m_state) {
    case kOpening:
        m_time += elapsed;
        m_size = m_time;
        if (m_time >= 1.0f) {
            m_state = kOpen;
            m_size = 1.0f;
        }
        break;
    case kOpen:
        m_size = 1.0f;
        break;
    case kClosing:
        m_time += elapsed;
        m_size = 1.0f - m_time;
        if (m_size <= 0.0f) {
            m_size = 0.0f;
            m_state = kClosed;
        }
        break;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
