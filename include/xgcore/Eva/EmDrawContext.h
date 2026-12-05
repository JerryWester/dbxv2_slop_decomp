#pragma once
#include "XG/Api.h"

namespace XG {
namespace GE { class DeviceWin32Dx11; }
namespace Eva {

enum EmPriorityScene { };
enum EmPriorityPass { };
enum EmPriorityUser { };

class XGCORE_API EmGeDeviceContext {
public:
    GE::DeviceWin32Dx11* GetGeDevice();
    void PushPriority();
    void PopPriority();
    void SetPriorityScene(EmPriorityScene scene);
    void SetPrioritySubScene(unsigned int sub);
    void SetPriorityPass(EmPriorityPass pass);
    void ApplyPriority();
};

class XGCORE_API EmDrawContext {
public:
    EmGeDeviceContext* GetGeDeviceContext();
};

}  // namespace Eva
}  // namespace XG
