#pragma once
// The part of the pad module that does not depend on the input API.
// GUESS: the class name and all member names.
#include "Drv/Drv.h"
#include "Drv/Pad/Capabilities.h"

namespace XG {
namespace Drv {
namespace Pad {

enum Button {
    BUTTON_UP = 0x1,
    BUTTON_DOWN = 0x2,
    BUTTON_LEFT = 0x4,
    BUTTON_RIGHT = 0x8,
    BUTTON_LSTICK_UP = 0x10,
    BUTTON_LSTICK_DOWN = 0x20,
    BUTTON_LSTICK_LEFT = 0x40,
    BUTTON_LSTICK_RIGHT = 0x80,
    BUTTON_RSTICK_UP = 0x100,
    BUTTON_RSTICK_DOWN = 0x200,
    BUTTON_RSTICK_LEFT = 0x400,
    BUTTON_RSTICK_RIGHT = 0x800,
    BUTTON_ANY_UP = 0x1000,  // the cross or the left stick
    BUTTON_ANY_DOWN = 0x2000,
    BUTTON_ANY_LEFT = 0x4000,
    BUTTON_ANY_RIGHT = 0x8000,
};

// Always at rest here; only the constructor is known.
struct Motion {
    Motion();

    float unk00, unk04, unk08;
    float rotation_w, rotation_x, rotation_y, rotation_z;  // 0x0c a quaternion
    float unk1c, unk20, unk24;
};

struct Input {
    Input();

    float left_x, left_y;    // 0x00 -1 to 1
    float left_trigger;      // 0x08 0 to 1
    float right_x, right_y;  // 0x0c
    float right_trigger;     // 0x14
    Motion motions[2];       // 0x18
    unsigned int buttons;    // 0x68
    unsigned int pressed;    // 0x6c since the last update
    unsigned int released;   // 0x70
    unsigned int repeated;   // 0x74 pressed, or held long enough
    float timers[32];        // 0x78 seconds after the first repeat of each button; negative before it
};
static_assert(sizeof(Input) == 0xf8, "Input size");

// Table 0x180355c08.
class PadModule : public ModuleBase {
public:
    enum { MAX_DEVICES = 16 };

    PadModule();
    virtual ~PadModule() {}
    virtual ErrorCode vf01(int) { return kErrorCode_Success; }
    virtual void vf02();
    virtual ErrorCode vf03(float seconds);
    virtual ModuleType GetModuleType() { return MODULE_PAD; }
    virtual ModuleStatus GetModuleStatus() { return m_status; }
    virtual int GetDeviceNum() { return m_device_num; }
    virtual LRESULT HookWindowMessage(HWND, UINT, WPARAM, LPARAM) { return 0; }
    virtual int GetConnectedDeviceCount();
    virtual int GetMaxDeviceCount() { return MAX_DEVICES; }
    virtual DeviceStatus GetStatus(unsigned int) { return DeviceStatus(); }
    virtual const Capabilities& GetCapabilities(unsigned int device);
    virtual const Input& GetInput(unsigned int device, int kind);
    virtual void vf13(unsigned int, const Input&) {}
    virtual const Vibration& GetVibration(unsigned int device);
    virtual int IsEnableVibration(unsigned int) { return 0; }
    virtual void EnableVibration(unsigned int, int) {}
    virtual void SetVibration(unsigned int, const Vibration&) {}
    virtual void vf18(unsigned int, int) {}
    virtual void vf19(void* unk0, void* unk1);
    virtual const char* GetDeviceName(unsigned int) { return nullptr; }
    virtual const char* vf21(unsigned int) { return nullptr; }
    virtual void SetRemap(unsigned int, const Remap*) {}
    // All devices together.
    virtual const Input& GetMergedInput(int kind);  // [23]
    // Whether any device has one of the buttons; stores the first one.
    virtual int IsDown(int kind, unsigned int buttons, unsigned int* device);      // [24]
    virtual int IsPressed(int kind, unsigned int buttons, unsigned int* device);   // [25]
    virtual int IsReleased(int kind, unsigned int buttons, unsigned int* device);  // [26]
    virtual int IsRepeated(int kind, unsigned int buttons, unsigned int* device);  // [27]

protected:
    void addStickButtons(Input* input);
    void addStickButtons(Capabilities* capabilities);
    void mergeInput(Input* out, int kind);

    // Scale what is outside the dead zone to the whole range. The round one is
    // called, not inlined, in the original.
    __declspec(noinline) static void applyRoundDeadZone(float* x, float* y, float zone);
    static void applySquareDeadZone(float* x, float* y, float zone);
    static void applyTriggerDeadZone(float* x, float zone);
    static void updateButtons(float seconds, Input* input, const Input* last);

    ModuleStatus m_status;  // 0x08
    int m_device_num;       // 0x0c
    Input m_merged[3];      // 0x10 by the kind of GetInput; vf03 fills the first two
    void* m_unk2f8;
    void* m_unk300;
};
static_assert(sizeof(PadModule) == 0x308, "PadModule size");

}  // namespace Pad
}  // namespace Drv
}  // namespace XG
