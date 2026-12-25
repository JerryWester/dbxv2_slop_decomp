#pragma once
// The pad module of Windows: four XInput pads, then what DirectInput finds.
// GUESS: the class name and all member names.
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <vector>
#include "Drv/Pad/PadModule.h"
#include "Drv/Pad/RemapManager.h"
#include <dinput.h>

namespace XG {
namespace Drv {
namespace Pad {

enum PadStatus { PAD_CONNECTED = 1, PAD_DISCONNECTED = 2 };

enum PadType {
    PAD_NORMAL = 0,
    PAD_ARCADE_STICK = 1,
    PAD_FLIGHT_STICK = 2,
    PAD_GUITAR = 3,
    PAD_DUALSHOCK = 4,
    PAD_DUALSENSE = 5,
};

enum DeadZone { DEAD_ZONE_NONE, DEAD_ZONE_ROUND, DEAD_ZONE_SQUARE };

struct Device {
    Device();

    int status;                    // 0x000 PadStatus
    Capabilities capabilities;     // 0x008
    // By kind: 0 is the remapped input, 1 the same after the filter or vf13,
    // 2 what the device reported.
    Input inputs[3];               // 0x250
    Input last_inputs[3];          // 0x538
    Vibration vibration;           // 0x820
    int vibration_enabled;         // 0x840
    int vibration_changed;         // 0x844
    int dead_zone;                 // 0x848 DeadZone
    union {                        // 0x84c
        int index;
        int xinput_index;
    };
    std::string name;              // 0x850 the product GUID as text, or "XInput Device"
    std::string instance_name;     // 0x870 the instance GUID as text
    Remap remap;                   // 0x890
    IDirectInputDevice8W* input;   // 0x918 null for XInput
    IDirectInputEffect* effect;    // 0x920
};
static_assert(sizeof(Device) == 0x928, "Device size");

// Table 0x180356388.
class PadModuleWin : public PadModule {
public:
    enum { MAX_XINPUT_DEVICES = 4 };

    virtual ~PadModuleWin();
    virtual ErrorCode vf01(int param);
    virtual void vf02();
    virtual ErrorCode vf03(float seconds);
    virtual ModuleType GetModuleType() { return MODULE_PAD; }
    virtual LRESULT HookWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    virtual DeviceStatus GetStatus(unsigned int device);
    virtual const Capabilities& GetCapabilities(unsigned int device);
    virtual const Input& GetInput(unsigned int device, int kind);
    virtual void vf13(unsigned int device, const Input& input);
    virtual const Vibration& GetVibration(unsigned int device);
    virtual int IsEnableVibration(unsigned int device);
    virtual void EnableVibration(unsigned int device, int enable);
    virtual void SetVibration(unsigned int device, const Vibration& vibration);
    virtual void vf18(unsigned int device, int dead_zone);
    virtual const char* GetDeviceName(unsigned int device);
    virtual const char* vf21(unsigned int device);
    virtual void SetRemap(unsigned int device, const Remap* remap);

private:
    ErrorCode openXInput(unsigned int index, Device* device);
    ErrorCode openDirectInput(const DIDEVICEINSTANCEW* instance, Device* device);
    void removeDirectInputDevices();
    // These four do not use the module; retail does not pass it (link-time
    // code generation).
    void updateXInputCapabilities(Device* device);
    void updateDirectInputCapabilities(Device* device);
    void readXInput(Device* device);
    void readDirectInput(Device* device);
    void remapCapabilities(Device* device);

    static BOOL CALLBACK onDevice(const DIDEVICEINSTANCEW* instance, void* module);
    static BOOL CALLBACK onAxis(const DIDEVICEOBJECTINSTANCEW* object, void* input);
    static BOOL CALLBACK onObject(const DIDEVICEOBJECTINSTANCEW* object, void* device);
    static BOOL CALLBACK onEffect(const DIEFFECTINFOW* info, void* device);
    static int isXInputDevice(const GUID* product);

    IDirectInput8W* m_direct_input;  // 0x308
    std::vector<Device> m_devices;   // 0x310
};
static_assert(sizeof(PadModuleWin) == 0x328, "PadModuleWin size");

}  // namespace Pad
}  // namespace Drv
}  // namespace XG
