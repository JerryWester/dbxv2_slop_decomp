#pragma once
// The touch module. GUESS: the class name.
#include "Drv/Drv.h"

namespace XG {
namespace Drv {
namespace Touch {

// Nothing recovered but that it exists; the size is unknown.
struct Data {
    int unk00;
};

// A screen that nobody touches, table 0x180355cf8. The DLL has no other one.
class TouchModule : public ModuleBase {
public:
    TouchModule() : m_status(ModuleStatus()) {}
    virtual ~TouchModule() {}
    virtual ErrorCode vf01(int) { return kErrorCode_Success; }
    virtual void vf02() { m_status = ModuleStatus(); }
    virtual ErrorCode vf03(float) { return kErrorCode_Success; }
    virtual ModuleType GetModuleType() { return MODULE_TOUCH; }
    virtual ModuleStatus GetModuleStatus() { return m_status; }
    virtual int GetDeviceNum() { return 0; }
    virtual LRESULT HookWindowMessage(HWND, UINT, WPARAM, LPARAM) { return 0; }
    virtual const Data& GetData(unsigned int device);
    virtual int GetMotionNum(unsigned int) { return 0; }
    virtual const Motion& GetMotion(unsigned int device, int index);

private:
    ModuleStatus m_status;  // 0x08
};
static_assert(sizeof(TouchModule) == 0x10, "TouchModule size");

}  // namespace Touch
}  // namespace Drv
}  // namespace XG
