// The game calls these through the import table, but the SDK headers declare
// them without dllimport; hide those declarations.
#define DirectInput8Create DirectInput8Create_header
#define XInputGetState XInputGetState_header
#define XInputSetState XInputSetState_header
#define XInputGetCapabilities XInputGetCapabilities_header
#include "Drv/Pad/PadModuleWin.h"
#include <dbt.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <wbemidl.h>
#include <Xinput.h>
#undef DirectInput8Create
#undef XInputGetState
#undef XInputSetState
#undef XInputGetCapabilities

extern "C" __declspec(dllimport) HRESULT WINAPI DirectInput8Create(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
extern "C" __declspec(dllimport) DWORD WINAPI XInputGetState(DWORD, XINPUT_STATE*);
extern "C" __declspec(dllimport) DWORD WINAPI XInputSetState(DWORD, XINPUT_VIBRATION*);
extern "C" __declspec(dllimport) DWORD WINAPI XInputGetCapabilities(DWORD, DWORD, XINPUT_CAPABILITIES*);

namespace XG {
namespace Drv {

extern HWND g_window_handles[];

namespace Pad {

extern const Capabilities s_no_capabilities;
extern const Input s_no_input;
extern const Vibration s_no_vibration;

// Product GUIDs as openDirectInput writes them.
extern const char* const s_dualsense_names[];
extern const char* const s_dualshock_names[];
const char* const s_dualsense_names[] = {
    "0CE6054C-0000-0000-0000-504944564944",
    nullptr,
};
const char* const s_dualshock_names[] = {
    "0268054C-0000-0000-0000-504944564944",
    "05C4054C-0000-0000-0000-504944564944",
    "09CC054C-0000-0000-0000-504944564944",
    "05232563-0000-0000-0000-504944564944",
    "00090F0D-0000-0000-0000-504944564944",
    nullptr,
};

typedef void (*InputFilter)(unsigned int device, Input* input, void* param);

// The same as in PadModule.cpp, but for the way the timers are cleared.
inline Input::Input()
    : left_x(0.0f), left_y(0.0f), left_trigger(0.0f), right_x(0.0f), right_y(0.0f), right_trigger(0.0f), buttons(0),
      pressed(0), released(0), repeated(0) {
    for (int i = 0; i < 32; ++i) timers[i] = 0.0f;
}

// GUESS: a helper; retail has it inlined twice.
static inline void setDefaultRemap(Remap* remap) {
    memset(remap->axes, 0, sizeof(remap->axes));
    for (int i = 0; i < 6; ++i) {
        remap->axes[i].index = i;
        remap->axes[i].scale = 0x7fff;
    }
    remap->axes[1].scale = -0x7fff;
    remap->axes[5].scale = -0x7fff;
    static const unsigned char kButtons[32] = {
        0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
        18, 16, 17, 19, 20, 21, 26, 27, 22, 23, 24, 25, 28, 29, 30, 31,
    };
    memcpy(remap->buttons, kButtons, sizeof(kButtons));
}

static inline bool containsName(const char* const* names, const char* name) {
    for (; *names; ++names) {
        if (strcmp(name, *names) == 0) return true;
    }
    return false;
}

Device::Device()
    : status(0), vibration_enabled(0), vibration_changed(0), dead_zone(DEAD_ZONE_ROUND), index(-1), input(nullptr),
      effect(nullptr) {
    memset(&vibration, 0, sizeof(vibration));
    setDefaultRemap(&remap);
}

ErrorCode PadModuleWin::vf01(int) {
    for (unsigned int i = 0; i < MAX_XINPUT_DEVICES; ++i) {
        Device device;
        ErrorCode error = openXInput(i, &device);
        if (error != kErrorCode_Success) return error;
        m_devices.push_back(device);
        ++m_device_num;
    }
    HRESULT result = DirectInput8Create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, IID_IDirectInput8W,
                                        reinterpret_cast<void**>(&m_direct_input), nullptr);
    if (FAILED(result)) {
        if (result == E_OUTOFMEMORY) return kErrorCode_Failed;
        return result == E_INVALIDARG ? kErrorCode_InvalidArg : kErrorCode_Error;
    }
    if (!m_direct_input) return kErrorCode_Error;
    if (FAILED(m_direct_input->EnumDevices(DI8DEVCLASS_GAMECTRL, onDevice, this, DIEDFL_ATTACHEDONLY))) {
        return kErrorCode_Error;
    }
    ApplyRemap();
    m_status = static_cast<ModuleStatus>(1);
    return kErrorCode_Success;
}

void PadModuleWin::vf02() {
    removeDirectInputDevices();
    if (m_direct_input) {
        m_direct_input->Release();
        m_direct_input = nullptr;
    }
    // PadModule::vf02, inlined here in retail.
    m_status = ModuleStatus();
    m_device_num = 0;
    m_unk2f8 = nullptr;
    m_unk300 = nullptr;
}

ErrorCode PadModuleWin::vf03(float seconds) {
    for (std::vector<Device>::iterator device = m_devices.begin(); device != m_devices.end(); ++device) {
        Input& input = device->inputs[0];
        memset(&input, 0, sizeof(input));
        if (device->input) {
            readDirectInput(&*device);
        } else {
            readXInput(&*device);
        }
        device->inputs[2] = input;

        const unsigned int buttons = input.buttons;
        input.buttons = 0;
        for (int i = 0; i < 32; ++i) {
            if (buttons & (1 << i)) input.buttons |= 1u << static_cast<signed char>(device->remap.buttons[i]);
        }

        float axes[6];
        float zones[6];
        memset(axes, 0, sizeof(axes));
        memset(zones, 0, sizeof(zones));
        for (int i = 0; i < 6; ++i) {
            const Remap::Axis& axis = device->remap.axes[i];
            if (axis.index >= 0 && axis.index < 6) {
                axes[axis.index] = ((&input.left_x)[i] + axis.center) / axis.scale;
                zones[axis.index] = static_cast<float>(axis.deadzone) / axis.scale;
            }
        }
        memcpy(&input.left_x, axes, sizeof(axes));

        switch (device->dead_zone) {
            case DEAD_ZONE_ROUND:
                applyRoundDeadZone(&input.left_x, &input.left_y, zones[0]);
                applyRoundDeadZone(&input.right_x, &input.right_y, zones[3]);
                applyTriggerDeadZone(&input.left_trigger, zones[2]);
                applyTriggerDeadZone(&input.right_trigger, zones[5]);
                break;
            case DEAD_ZONE_SQUARE:
                applySquareDeadZone(&input.left_x, &input.left_y, zones[0]);
                applySquareDeadZone(&input.right_x, &input.right_y, zones[3]);
                applyTriggerDeadZone(&input.left_trigger, zones[2]);
                applyTriggerDeadZone(&input.right_trigger, zones[5]);
                break;
        }

        addStickButtons(&input);
        updateButtons(seconds, &input, &device->last_inputs[0]);
        device->last_inputs[0] = input;
        addStickButtons(&device->inputs[2]);
        updateButtons(seconds, &device->inputs[2], &device->last_inputs[2]);
        device->last_inputs[2] = device->inputs[2];
        device->inputs[1] = input;
        if (m_unk2f8) {
            reinterpret_cast<InputFilter>(m_unk2f8)(device->index, &device->inputs[1], m_unk300);
            updateButtons(seconds, &device->inputs[1], &device->last_inputs[1]);
            device->last_inputs[1] = device->inputs[1];
        }
    }
    return kErrorCode_Success;
}

// The same definition as in PadModule.cpp.
inline void PadModule::applyTriggerDeadZone(float* x, float zone) {
    const float value = *x;
    if (value < zone) {
        *x = 0.0f;
    } else {
        *x = (value - zone) / (1.0f - zone);
    }
}

DeviceStatus PadModuleWin::GetStatus(unsigned int device) {
    if (device == 8 || device == 9) return static_cast<DeviceStatus>(PAD_CONNECTED);
    if (m_devices.size() <= device) return static_cast<DeviceStatus>(PAD_DISCONNECTED);
    return static_cast<DeviceStatus>(m_devices[device].status);
}

const Capabilities& PadModuleWin::GetCapabilities(unsigned int device) {
    if (m_devices.size() <= device) return s_no_capabilities;
    return m_devices[device].capabilities;
}

const Input& PadModuleWin::GetInput(unsigned int device, int kind) {
    if (m_devices.size() <= device) return s_no_input;
    return m_devices[device].inputs[kind];
}

void PadModuleWin::vf13(unsigned int device, const Input& input) {
    if (m_devices.size() <= device) return;
    m_devices[device].inputs[1] = input;
}

const Vibration& PadModuleWin::GetVibration(unsigned int device) {
    if (m_devices.size() <= device) return s_no_vibration;
    return m_devices[device].vibration;
}

int PadModuleWin::IsEnableVibration(unsigned int device) {
    if (m_devices.size() <= device) return 0;
    return m_devices[device].vibration_enabled;
}

void PadModuleWin::EnableVibration(unsigned int device, int enable) {
    if (m_devices.size() <= device) return;
    Device& pad = m_devices[device];
    pad.vibration_changed = 1;
    pad.vibration_enabled = enable;
}

void PadModuleWin::SetVibration(unsigned int device, const Vibration& vibration) {
    if (m_devices.size() <= device) return;
    Device& pad = m_devices[device];
    pad.vibration_changed = 1;
    pad.vibration.strength0 = vibration.strength0;
    if (pad.vibration.strength0 < 0.0f) pad.vibration.strength0 = 0.0f;
    if (pad.vibration.strength0 > 1.0f) pad.vibration.strength0 = 1.0f;
    pad.vibration.strength1 = vibration.strength1;
    if (pad.vibration.strength1 < 0.0f) pad.vibration.strength1 = 0.0f;
    if (pad.vibration.strength1 > 1.0f) pad.vibration.strength1 = 1.0f;
}

void PadModuleWin::vf18(unsigned int device, int dead_zone) {
    if (m_devices.size() <= device) return;
    m_devices[device].dead_zone = dead_zone;
}

const char* PadModuleWin::GetDeviceName(unsigned int device) {
    if (m_devices.size() <= device) return nullptr;
    return m_devices[device].name.c_str();
}

const char* PadModuleWin::vf21(unsigned int device) {
    if (m_devices.size() <= device) return nullptr;
    return m_devices[device].instance_name.c_str();
}

void PadModuleWin::SetRemap(unsigned int device, const Remap* remap) {
    if (m_devices.size() <= device) return;
    Device& pad = m_devices[device];
    if (remap) {
        pad.remap = *remap;
    } else {
        setDefaultRemap(&pad.remap);
    }
    if (pad.input) {
        updateDirectInputCapabilities(&pad);
    } else {
        updateXInputCapabilities(&pad);
    }
}

// Looks for the devices again when one was plugged in or taken out.
LRESULT PadModuleWin::HookWindowMessage(HWND, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DEVICECHANGE && (wp == DBT_DEVICEARRIVAL || wp == DBT_DEVICEREMOVECOMPLETE)) {
        if (reinterpret_cast<const DEV_BROADCAST_HDR*>(lp)->dbch_devicetype == DBT_DEVTYP_DEVICEINTERFACE) {
            removeDirectInputDevices();
            if (m_direct_input &&
                SUCCEEDED(m_direct_input->EnumDevices(DI8DEVCLASS_GAMECTRL, onDevice, this, DIEDFL_ATTACHEDONLY))) {
                ApplyRemap();
            }
        }
    }
    return 0;
}

inline ErrorCode PadModuleWin::openXInput(unsigned int index, Device* device) {
    if (index >= MAX_XINPUT_DEVICES) return kErrorCode_InvalidArg;
    device->index = index;
    device->name = "XInput Device";
    return kErrorCode_Success;
}

void PadModuleWin::remapCapabilities(Device* device) {
    unsigned int buttons = 0;
    unsigned int axes = 0;
    for (int i = 0; i < 6; ++i) {
        if (device->capabilities.axes & (1 << i)) axes |= 1u << device->remap.axes[i].index;
    }
    for (int i = 0; i < 32; ++i) {
        if (device->capabilities.buttons & (1 << i)) {
            buttons |= 1u << static_cast<signed char>(device->remap.buttons[i]);
        }
    }
    device->capabilities.axes = axes;
    device->capabilities.buttons = buttons;
}

void PadModuleWin::updateXInputCapabilities(Device* device) {
    Capabilities& capabilities = device->capabilities;
    memset(&capabilities, 0, sizeof(capabilities));
    XINPUT_CAPABILITIES xinput;
    if (XInputGetCapabilities(device->index, XINPUT_FLAG_GAMEPAD, &xinput) == ERROR_SUCCESS) {
        device->status = PAD_CONNECTED;
        switch (xinput.SubType) {
            case XINPUT_DEVSUBTYPE_ARCADE_STICK: capabilities.type = PAD_ARCADE_STICK; break;
            case XINPUT_DEVSUBTYPE_FLIGHT_STICK: capabilities.type = PAD_FLIGHT_STICK; break;
            case XINPUT_DEVSUBTYPE_GUITAR:
            case XINPUT_DEVSUBTYPE_GUITAR_ALTERNATE: capabilities.type = PAD_GUITAR; break;
            default: capabilities.type = PAD_NORMAL; break;
        }
        if (xinput.Gamepad.sThumbLX) capabilities.axes |= 0x01;
        if (xinput.Gamepad.sThumbLY) capabilities.axes |= 0x02;
        if (xinput.Gamepad.sThumbRX) capabilities.axes |= 0x08;
        if (xinput.Gamepad.sThumbRY) capabilities.axes |= 0x10;
        if (xinput.Gamepad.bLeftTrigger) capabilities.axes |= 0x04;
        if (xinput.Gamepad.bRightTrigger) capabilities.axes |= 0x20;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP) capabilities.buttons |= BUTTON_UP;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) capabilities.buttons |= BUTTON_DOWN;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) capabilities.buttons |= BUTTON_LEFT;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) capabilities.buttons |= BUTTON_RIGHT;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_A) capabilities.buttons |= 0x10000;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_B) capabilities.buttons |= 0x20000;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_X) capabilities.buttons |= 0x40000;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_Y) capabilities.buttons |= 0x80000;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) capabilities.buttons |= 0x100000;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) capabilities.buttons |= 0x200000;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_BACK) capabilities.buttons |= 0x400000;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_START) capabilities.buttons |= 0x800000;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB) capabilities.buttons |= 0x1000000;
        if (xinput.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB) capabilities.buttons |= 0x2000000;
        if (xinput.Gamepad.bLeftTrigger) capabilities.buttons |= 0x4000000;
        if (xinput.Gamepad.bRightTrigger) capabilities.buttons |= 0x8000000;
        if (capabilities.type == PAD_GUITAR) capabilities.axes |= 0x08;
        capabilities.has_vibration = 1;
        capabilities.names[0] = device->name.c_str();
        remapCapabilities(device);
        addStickButtons(&capabilities);
    } else {
        device->status = PAD_DISCONNECTED;
    }
}

void PadModuleWin::readXInput(Device* device) {
    const int last_status = device->status;
    Input& input = device->inputs[0];
    XINPUT_STATE state;
    if (XInputGetState(device->index, &state) == ERROR_SUCCESS) {
        input.left_x = state.Gamepad.sThumbLX;
        input.left_y = state.Gamepad.sThumbLY;
        input.right_x = state.Gamepad.sThumbRX;
        input.right_y = state.Gamepad.sThumbRY;
        input.left_trigger = state.Gamepad.bLeftTrigger;
        input.right_trigger = state.Gamepad.bRightTrigger;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP) input.buttons |= BUTTON_UP;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) input.buttons |= BUTTON_DOWN;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) input.buttons |= BUTTON_LEFT;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) input.buttons |= BUTTON_RIGHT;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_A) input.buttons |= 0x10000;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_B) input.buttons |= 0x20000;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_X) input.buttons |= 0x40000;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_Y) input.buttons |= 0x80000;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) input.buttons |= 0x100000;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) input.buttons |= 0x200000;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_BACK) input.buttons |= 0x400000;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_START) input.buttons |= 0x800000;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB) input.buttons |= 0x1000000;
        if (state.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB) input.buttons |= 0x2000000;
        if (device->capabilities.type != PAD_GUITAR) {
            if (state.Gamepad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD) input.buttons |= 0x4000000;
            if (state.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD) input.buttons |= 0x8000000;
        } else {
            input.right_x = (state.Gamepad.sThumbRX + 32768) / 65535.0f;
            if (state.Gamepad.bLeftTrigger > 127) input.buttons |= 0x4000000;
            if (state.Gamepad.bRightTrigger > 127) input.buttons |= 0x8000000;
        }
        if (device->vibration_changed) {
            device->vibration_changed = 0;
            XINPUT_VIBRATION vibration = {0};
            if (device->vibration_enabled) {
                vibration.wLeftMotorSpeed = static_cast<WORD>(device->vibration.strength0 * 65535.0f);
                vibration.wRightMotorSpeed = static_cast<WORD>(device->vibration.strength1 * 65535.0f);
            }
            XInputSetState(device->index, &vibration);
        }
        device->status = PAD_CONNECTED;
    } else {
        device->status = PAD_DISCONNECTED;
    }
    if (last_status != device->status) updateXInputCapabilities(device);
}

void PadModuleWin::removeDirectInputDevices() {
    for (std::vector<Device>::iterator device = m_devices.begin(); device != m_devices.end();) {
        if (device->input) {
            if (device->effect) device->effect->Release();
            device->input->Unacquire();
            device->input->Release();
            --m_device_num;
            device = m_devices.erase(device);
        } else {
            ++device;
        }
    }
}

ErrorCode PadModuleWin::openDirectInput(const DIDEVICEINSTANCEW* instance, Device* device) {
    IDirectInputDevice8W* input = nullptr;
    if (FAILED(m_direct_input->CreateDevice(instance->guidInstance, &input, nullptr))) return kErrorCode_InvalidArg;
    device->input = input;
    if (FAILED(input->SetDataFormat(&c_dfDIJoystick))) return kErrorCode_InvalidArg;
    if (g_window_handles[0]) {
        input->SetCooperativeLevel(g_window_handles[0], DISCL_EXCLUSIVE | DISCL_BACKGROUND);
    }
    if (FAILED(input->EnumObjects(onAxis, input, DIDFT_AXIS))) return kErrorCode_InvalidArg;
    {
        DIDEVCAPS caps = {sizeof(caps)};
        if (FAILED(input->GetCapabilities(&caps))) return kErrorCode_InvalidArg;
        if (caps.dwFlags & DIDC_FORCEFEEDBACK) {
            if (FAILED(input->EnumEffects(onEffect, device, DIEFT_ALL))) return kErrorCode_InvalidArg;
        }
    }
    device->status = SUCCEEDED(input->Acquire()) ? PAD_CONNECTED : PAD_DISCONNECTED;
    {
        char text[64];
        sprintf(text, "%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X", instance->guidProduct.Data1, instance->guidProduct.Data2, instance->guidProduct.Data3,
                instance->guidProduct.Data4[0], instance->guidProduct.Data4[1], instance->guidProduct.Data4[2], instance->guidProduct.Data4[3], instance->guidProduct.Data4[4], instance->guidProduct.Data4[5],
                instance->guidProduct.Data4[6], instance->guidProduct.Data4[7]);
        device->name = text;
    }
    {
        char text[64];
        sprintf(text, "%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X", instance->guidInstance.Data1, instance->guidInstance.Data2, instance->guidInstance.Data3,
                instance->guidInstance.Data4[0], instance->guidInstance.Data4[1], instance->guidInstance.Data4[2], instance->guidInstance.Data4[3], instance->guidInstance.Data4[4], instance->guidInstance.Data4[5],
                instance->guidInstance.Data4[6], instance->guidInstance.Data4[7]);
        device->instance_name = text;
    }
    return kErrorCode_Success;
}

void PadModuleWin::updateDirectInputCapabilities(Device* device) {
    Capabilities& capabilities = device->capabilities;
    memset(&capabilities, 0, sizeof(capabilities));
    {
        DIJOYSTATE state;
        if (SUCCEEDED(device->input->GetDeviceState(sizeof(state), &state))) {
            device->input->EnumObjects(onObject, device, DIDFT_AXIS | DIDFT_PSHBUTTON | DIDFT_POV);
            device->status = PAD_CONNECTED;
        } else {
            device->status = PAD_DISCONNECTED;
        }
    }
    DIDEVICEINSTANCEW instance = {sizeof(instance)};
    if (SUCCEEDED(device->input->GetDeviceInfo(&instance))) {
        capabilities.names[0] = device->name.c_str();
        capabilities.instance = instance.guidProduct;
        capabilities.names[1] = device->instance_name.c_str();
        capabilities.product = instance.guidInstance;
        wcscpy(capabilities.product_name, instance.tszProductName);
    }
    if (containsName(s_dualshock_names, capabilities.names[0])) {
        capabilities.type = PAD_DUALSHOCK;
    } else if (containsName(s_dualsense_names, capabilities.names[0])) {
        capabilities.type = PAD_DUALSENSE;
    }
    DIDEVCAPS caps = {sizeof(caps)};
    if (SUCCEEDED(device->input->GetCapabilities(&caps)) && (caps.dwFlags & DIDC_FORCEFEEDBACK)) {
        capabilities.has_vibration = 1;
    }
    remapCapabilities(device);
    addStickButtons(&capabilities);
}

void PadModuleWin::readDirectInput(Device* device) {
    IDirectInputDevice8W* input = device->input;
    const int last_status = device->status;
    if (FAILED(input->Poll())) input->Acquire();
    DIJOYSTATE state;
    device->status = SUCCEEDED(input->GetDeviceState(sizeof(state), &state)) ? PAD_CONNECTED : PAD_DISCONNECTED;
    if (last_status != device->status) updateDirectInputCapabilities(device);
    if (device->status != PAD_CONNECTED) return;

    Input& out = device->inputs[0];
    out.left_x = static_cast<float>(state.lX);
    out.left_y = static_cast<float>(state.lY);
    out.left_trigger = static_cast<float>(state.lZ);
    out.right_x = static_cast<float>(state.lRx);
    out.right_y = static_cast<float>(state.lRy);
    out.right_trigger = static_cast<float>(state.lRz);
    if (LOWORD(state.rgdwPOV[0]) != 0xffff) {
        switch (state.rgdwPOV[0]) {
            case 0: out.buttons |= BUTTON_UP; break;
            case 4500: out.buttons |= BUTTON_UP | BUTTON_RIGHT; break;
            case 9000: out.buttons |= BUTTON_RIGHT; break;
            case 13500: out.buttons |= BUTTON_DOWN | BUTTON_RIGHT; break;
            case 18000: out.buttons |= BUTTON_DOWN; break;
            case 22500: out.buttons |= BUTTON_DOWN | BUTTON_LEFT; break;
            case 27000: out.buttons |= BUTTON_LEFT; break;
            case 31500: out.buttons |= BUTTON_UP | BUTTON_LEFT; break;
        }
    }
    for (int i = 0; i < 16; ++i) {
        if (state.rgbButtons[i] & 0x80) out.buttons |= 0x10000 << i;
    }

    if (device->effect && device->vibration_changed) {
        device->vibration_changed = 0;
        float strengths[2] = {0.0f, 0.0f};
        if (device->vibration_enabled) {
            strengths[0] = device->vibration.strength0;
            strengths[1] = device->vibration.strength1;
        }
        LONG directions[2];
        directions[0] = static_cast<LONG>(strengths[0] * DI_FFNOMINALMAX);
        directions[1] = static_cast<LONG>(strengths[1] * DI_FFNOMINALMAX);
        if (directions[0] > DI_FFNOMINALMAX) directions[0] = DI_FFNOMINALMAX;
        if (directions[1] > DI_FFNOMINALMAX) directions[1] = DI_FFNOMINALMAX;
        DICONSTANTFORCE force;
        force.lMagnitude = static_cast<DWORD>(sqrt(static_cast<double>(directions[0]) * directions[0] +
                                                   static_cast<double>(directions[1]) * directions[1]));
        if (force.lMagnitude > DI_FFNOMINALMAX) force.lMagnitude = DI_FFNOMINALMAX;
        DIEFFECT effect = {sizeof(effect)};
        effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
        effect.cAxes = 2;
        effect.rglDirection = directions;
        effect.cbTypeSpecificParams = sizeof(force);
        effect.lpvTypeSpecificParams = &force;
        device->effect->SetParameters(&effect, DIEP_DIRECTION | DIEP_TYPESPECIFICPARAMS | DIEP_START);
    }
}

BOOL CALLBACK PadModuleWin::onDevice(const DIDEVICEINSTANCEW* instance, void* param) {
    PadModuleWin* module = static_cast<PadModuleWin*>(param);
    if (!module) return DIENUM_STOP;
    if (!isXInputDevice(&instance->guidProduct)) {
        Device device;
        device.index = module->m_device_num;
        if (module->openDirectInput(instance, &device) != kErrorCode_Success) return DIENUM_STOP;
        module->m_devices.push_back(device);
        ++module->m_device_num;
    }
    return DIENUM_CONTINUE;
}

BOOL CALLBACK PadModuleWin::onAxis(const DIDEVICEOBJECTINSTANCEW* object, void* param) {
    IDirectInputDevice8W* input = static_cast<IDirectInputDevice8W*>(param);
    if (!input) return DIENUM_STOP;
    DIPROPRANGE range;
    range.diph.dwSize = sizeof(range);
    range.diph.dwHeaderSize = sizeof(range.diph);
    range.diph.dwObj = object->dwType;
    range.diph.dwHow = DIPH_BYID;
    range.lMin = -0x8000;
    range.lMax = 0x7fff;
    input->SetProperty(DIPROP_RANGE, &range.diph);
    return DIENUM_CONTINUE;
}

BOOL CALLBACK PadModuleWin::onObject(const DIDEVICEOBJECTINSTANCEW* object, void* param) {
    Device* device = static_cast<Device*>(param);
    if (object->guidType == GUID_XAxis) {
        device->capabilities.axes |= 0x01;
        return DIENUM_CONTINUE;
    }
    if (object->guidType == GUID_YAxis) {
        device->capabilities.axes |= 0x02;
        return DIENUM_CONTINUE;
    }
    if (object->guidType == GUID_RxAxis) {
        device->capabilities.axes |= 0x08;
        return DIENUM_CONTINUE;
    }
    if (object->guidType == GUID_RyAxis) {
        device->capabilities.axes |= 0x10;
        return DIENUM_CONTINUE;
    }
    if (object->guidType == GUID_ZAxis) {
        device->capabilities.axes |= 0x04;
        return DIENUM_CONTINUE;
    }
    if (object->guidType == GUID_RzAxis) {
        device->capabilities.axes |= 0x20;
        return DIENUM_CONTINUE;
    }
    if (object->guidType == GUID_POV) {
        if (DIDFT_GETINSTANCE(object->dwType) == 0) {
            device->capabilities.buttons |= BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT;
        }
        return DIENUM_CONTINUE;
    }
    if (object->guidType == GUID_Button) {
        unsigned int button = DIDFT_GETINSTANCE(object->dwType);
        if (button < 16) device->capabilities.buttons |= 0x10000 << button;
    }
    return DIENUM_CONTINUE;
}

BOOL CALLBACK PadModuleWin::onEffect(const DIEFFECTINFOW* info, void* param) {
    Device* device = static_cast<Device*>(param);
    IDirectInputDevice8W* input = device->input;
    DWORD axes[2] = {DIJOFS_X, DIJOFS_Y};
    LONG directions[2] = {0, 0};
    DICONSTANTFORCE force = {0};
    DIEFFECT effect = {sizeof(effect)};
    effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    effect.dwDuration = INFINITE;
    effect.dwSamplePeriod = 0;
    effect.dwGain = DI_FFNOMINALMAX;
    effect.dwTriggerButton = DIEB_NOTRIGGER;
    effect.dwTriggerRepeatInterval = 0;
    effect.cAxes = 2;
    effect.rgdwAxes = axes;
    effect.rglDirection = directions;
    effect.lpEnvelope = nullptr;
    effect.cbTypeSpecificParams = sizeof(force);
    effect.lpvTypeSpecificParams = &force;
    effect.dwStartDelay = 0;
    input->CreateEffect(info->guid, &effect, &device->effect, nullptr);
    return DIENUM_STOP;
}

// Asks WMI whether a device with this vendor and product has "IG_" in its
// identifier, which marks XInput devices.
int PadModuleWin::isXInputDevice(const GUID* product) {
    IWbemLocator* locator = nullptr;
    IEnumWbemClassObject* enumerator = nullptr;
    IWbemClassObject* devices[20] = {0};
    IWbemServices* services = nullptr;
    BSTR name_space = nullptr;
    BSTR device_id = nullptr;
    BSTR class_name = nullptr;
    DWORD returned = 0;
    UINT i = 0;
    VARIANT value;

    HRESULT result = CoInitialize(nullptr);
    int is_xinput = 0;
    const bool initialized = SUCCEEDED(result);
    result = CoCreateInstance(__uuidof(WbemLocator), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IWbemLocator),
                              reinterpret_cast<void**>(&locator));
    if (FAILED(result) || locator == nullptr) goto cleanup;
    name_space = SysAllocString(L"\\\\.\\root\\cimv2");
    if (name_space == nullptr) goto cleanup;
    class_name = SysAllocString(L"Win32_PNPEntity");
    if (class_name == nullptr) goto cleanup;
    device_id = SysAllocString(L"DeviceID");
    if (device_id == nullptr) goto cleanup;
    result = locator->ConnectServer(name_space, nullptr, nullptr, nullptr, 0, nullptr, nullptr, &services);
    if (FAILED(result) || services == nullptr) goto cleanup;
    CoSetProxyBlanket(services, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr, RPC_C_AUTHN_LEVEL_CALL,
                      RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);
    result = services->CreateInstanceEnum(class_name, 0, nullptr, &enumerator);
    if (FAILED(result) || enumerator == nullptr) goto cleanup;

    for (;;) {
        result = enumerator->Next(10000, 20, devices, &returned);
        if (FAILED(result)) goto cleanup;
        if (returned == 0) break;
        for (i = 0; i < returned; ++i) {
            result = devices[i]->Get(device_id, 0, &value, nullptr, nullptr);
            if (SUCCEEDED(result) && value.vt == VT_BSTR && value.bstrVal != nullptr) {
                if (wcsstr(value.bstrVal, L"IG_")) {
                    DWORD pid = 0;
                    DWORD vid = 0;
                    const wchar_t* text = wcsstr(value.bstrVal, L"VID_");
                    if (text && swscanf(text, L"VID_%4X", &vid) != 1) vid = 0;
                    text = wcsstr(value.bstrVal, L"PID_");
                    if (text && swscanf(text, L"PID_%4X", &pid) != 1) pid = 0;
                    if (static_cast<DWORD>(MAKELONG(vid, pid)) == product->Data1) {
                        is_xinput = 1;
                        goto cleanup;
                    }
                }
            }
            if (devices[i]) {
                devices[i]->Release();
                devices[i] = nullptr;
            }
        }
    }

cleanup:
    if (name_space) SysFreeString(name_space);
    if (device_id) SysFreeString(device_id);
    if (class_name) SysFreeString(class_name);
    for (i = 0; i < 20; ++i) {
        if (devices[i]) {
            devices[i]->Release();
            devices[i] = nullptr;
        }
    }
    if (enumerator) {
        enumerator->Release();
        enumerator = nullptr;
    }
    if (locator) {
        locator->Release();
        locator = nullptr;
    }
    if (services) {
        services->Release();
        services = nullptr;
    }
    if (initialized) CoUninitialize();
    return is_xinput;
}

}  // namespace Pad
}  // namespace Drv
}  // namespace XG
