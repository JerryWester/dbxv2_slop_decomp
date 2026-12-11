#include "Afx/IFramework.h"
#include "XG/Heap.h"

namespace XG {
namespace Afx {

IFramework::IFramework() {}
IFramework::~IFramework() {}

// GUESS: states 4 and up are shutdown; 5 ends the loop.
void IFramework::Run() {
    if (DoGetState() < 4) {
        while (DoGetState() != 5) DoUpdate();
    }
}

void IFramework::ChangeViewportSize(int width, int height) { DoChangeViewportSize(0, width, height); }
void IFramework::SetAspectMode(AspectMode mode) { DoSetAspectMode(-1, mode); }
void IFramework::SetScalingMode(ScalingMode mode) { DoSetScalingMode(-1, mode); }
void IFramework::SetClearColor(Color color) { DoSetClearColor(-1, color); }

int IFramework::GetScreenWidth() const { return DoGetScreenInfo(0)->screen_width; }
int IFramework::GetScreenHeight() const { return DoGetScreenInfo(0)->screen_height; }
int IFramework::GetClientX() const { return DoGetScreenInfo(0)->client_x; }
int IFramework::GetClientY() const { return DoGetScreenInfo(0)->client_y; }
int IFramework::GetClientWidth() const { return DoGetScreenInfo(0)->client_width; }
int IFramework::GetClientHeight() const { return DoGetScreenInfo(0)->client_height; }
int IFramework::GetViewportX() const { return DoGetScreenInfo(0)->viewport_x; }
int IFramework::GetViewportY() const { return DoGetScreenInfo(0)->viewport_y; }
int IFramework::GetViewportWidth() const { return DoGetScreenInfo(0)->viewport_width; }
int IFramework::GetViewportHeight() const { return DoGetScreenInfo(0)->viewport_height; }
float IFramework::GetAspectRatio() const { return DoGetScreenInfo(0)->aspect_ratio; }

}  // namespace Afx
}  // namespace XG
