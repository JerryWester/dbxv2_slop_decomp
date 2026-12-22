#include "Game/Event/Logo.h"
#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmShaderContext.h"
#include "Game/Common/ScrFade.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Event {

struct LogoScene {
    void Func4F60C0(int value);  // sub_1404f60c0
};
extern LogoScene* g_141568300;
extern Common::ScrFade* g_141568230;

IPhase* Logo::Create(int mode) {
    return XG_NEW Logo();
}

int Logo::IsFinished() {
    return m_logo.GetFinished() != 0;
}

void Logo::Start() {
    if (g_141568300 != nullptr) {
        g_141568300->Func4F60C0(0);
    }
    Common::ScrFade* fade = g_141568230;
    fade->Stop();
    fade->SetEnable(0);
}

// Steps the logos and draws them on a screen of the window's size.
void Logo::Update() {
    m_logo.Step();

    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(0);
    Eva::EmShaderContext* shader = context->GetShaderContext();
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    draw->SetFullScreenSize(framework->GetClientWidth(), framework->GetClientHeight());
    Eva::EmDrawUtil::SetScreenSize(context, framework->GetClientWidth(), framework->GetClientHeight());
    shader->SetScreenSize2D(framework->GetClientWidth(), framework->GetClientHeight());

    device->BeginCommandBuffer();
    device->PushPriority();
    device->ApplyPrioritySet(static_cast<Eva::EmPriorityScene>(0),
                             device->GetSystemPrioritySubScene(static_cast<Eva::EmSystemPrioritySubSceneId>(0)),
                             static_cast<Eva::EmPriorityPass>(13), static_cast<Eva::EmPriorityUser>(0));
    m_logo.Draw(context);
    device->PopPriority();
    device->EndCommandBuffer();
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
