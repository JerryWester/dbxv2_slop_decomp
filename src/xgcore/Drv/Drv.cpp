#include "Drv/Drv.h"
#include "Afx/IFramework.h"
#include "Drv/Pad/RemapManager.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Drv {

// Modules indexed by ModuleType, and the window each device listens to.
extern ModuleInterface* g_modules[MODULE_COUNT];
extern HWND g_window_handles[];
extern ModuleManager g_module_manager;
extern GestureManager* g_gesture_manager;

static inline Pad::ModuleBase& pad() { return *static_cast<Pad::ModuleBase*>(g_modules[MODULE_PAD]); }
static inline Keybd::ModuleBase& keybd() { return *static_cast<Keybd::ModuleBase*>(g_modules[MODULE_KEYBD]); }
static inline Mouse::ModuleBase& mouse() { return *static_cast<Mouse::ModuleBase*>(g_modules[MODULE_MOUSE]); }
static inline Touch::ModuleBase& touch() { return *static_cast<Touch::ModuleBase*>(g_modules[MODULE_TOUCH]); }

namespace Keybd {

int GetEventNum(unsigned int device) { return keybd().GetEventNum(device); }
const Event& GetEvent(unsigned int device, int index) { return keybd().GetEvent(device, index); }
int GetKeyState(int key) { return keybd().GetKeyState(key); }
int IsKeyDown(int key) { return keybd().IsKeyDown(key); }
int IsKeyDownRepeat(int key) { return keybd().IsKeyDownRepeat(key); }
int IsKeyUp(int key) { return keybd().IsKeyUp(key); }
const ModifierKey& GetModifier() { return keybd().GetModifier(); }
DeviceStatus GetStatus(unsigned int device) { return keybd().GetStatus(device); }
std::string GetKeyLabel(unsigned int key) { return keybd().GetKeyLabel(key, 0, 0); }
void ResetInput() { keybd().ResetInput(); }
int IsJustActivated() { return keybd().IsJustActivated(); }
void JustActivated(bool activated) { keybd().JustActivated(activated); }
void Activate() { keybd().SetActive(true); }
void Deactivate() { keybd().SetActive(false); }
int IsAppActive() { return keybd().IsAppActive(); }
unsigned int GetScanFromVirtual(unsigned int vk) { return keybd().GetScanFromVirtual(vk); }
unsigned int GetVirtualFromScan(unsigned int scan) { return keybd().GetVirtualFromScan(scan); }

}  // namespace Keybd

namespace Mouse {

void SetCursorMode(unsigned int device, CursorMode mode) {
    Device* dev = mouse().GetDevice(device);
    if (dev) dev->cursor_mode = mode;
}

CursorMode GetCursorMode(unsigned int device) {
    Device* dev = mouse().GetDevice(device);
    if (dev) return dev->cursor_mode;
    return CursorMode();
}

void SetCursorTimeout(unsigned int device, float timeout) {
    Device* dev = mouse().GetDevice(device);
    if (dev) dev->cursor_timeout = timeout;
}

int GetEventNum(unsigned int device) {
    Device* dev = mouse().GetDevice(device);
    if (dev) return static_cast<int>(dev->events.size());
    return 0;
}

const Event& GetEvent(unsigned int device, int index) {
    Device* dev = mouse().GetDevice(device);
    if (dev && index >= 0 && static_cast<size_t>(index) < dev->events.size()) return dev->events[index];
    static Event s_empty;
    return s_empty;
}

const Input& GetInput(unsigned int device) {
    Device* dev = mouse().GetDevice(device);
    if (dev && Afx::IFramework::GetInstance()->IsAppActive()) return dev->input;
    static Input s_empty;
    return s_empty;
}

void ResetInput() { mouse().ResetInput(); }
const Input& GetWInput() { return mouse().GetWInput(); }
DeviceStatus GetStatus(unsigned int device) { return mouse().GetStatus(device); }

}  // namespace Mouse

namespace Pad {

int GetConnectedDeviceCount() { return pad().GetConnectedDeviceCount(); }
int GetMaxDeviceCount() { return pad().GetMaxDeviceCount(); }
DeviceStatus GetStatus(unsigned int device) { return pad().GetStatus(device); }
const Capabilities& GetCapabilities(unsigned int device) { return pad().GetCapabilities(device); }
const Input& GetInput(unsigned int device) { return pad().GetInput(device, 1); }
const Input& GetRawInput(unsigned int device) { return pad().GetInput(device, 2); }
const Vibration& GetVibration(unsigned int device) { return pad().GetVibration(device); }
int IsEnableVibration(unsigned int device) { return pad().IsEnableVibration(device); }
void EnableVibration(unsigned int device, int enable) { pad().EnableVibration(device, enable); }
void SetVibration(unsigned int device, const Vibration& vibration) { pad().SetVibration(device, vibration); }

void RegisterRemap(const char* name, const Remap& remap) {
    RemapManager::GetInstancePtr()->RegisterRemap(name, remap);
}

void ApplyRemap() {
    int count = pad().GetDeviceNum();
    for (int i = 0; i < count; ++i) {
        const char* name = pad().GetDeviceName(i);
        const Remap* remap = RemapManager::GetInstancePtr()->GetRemap(name);
        if (!remap) {
            Remap fallback = *RemapManager::GetInstancePtr()->GetDefaultRemap(name);
            fallback.is_default = true;
            RemapManager::GetInstancePtr()->RegisterRemap(name, fallback);
        }
        pad().SetRemap(i, remap);
    }
}

ErrorCode GetRemap(const char* name, Remap& remap) {
    if (name) {
        const Remap* found = RemapManager::GetInstancePtr()->GetRemap(name);
        if (found) {
            remap = *found;
            return kErrorCode_Success;
        }
    }
    Remap fallback;
    memset(fallback.axes, 0, sizeof(fallback.axes));
    fallback.axes[0].index = 0;
    fallback.axes[0].scale = 0x7fff;
    fallback.axes[1].index = 1;
    fallback.axes[1].scale = -0x7fff;
    fallback.axes[2].index = 2;
    fallback.axes[2].scale = 0x7fff;
    fallback.axes[3].index = 3;
    fallback.axes[3].scale = 0x7fff;
    fallback.axes[4].index = 4;
    fallback.axes[4].scale = 0x7fff;
    fallback.axes[5].index = 5;
    fallback.axes[5].scale = -0x7fff;
    static const unsigned char kDefaultButtons[32] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
        18, 16, 17, 19, 20, 21, 26, 27, 22, 23, 24, 25, 28, 29, 30, 31,
    };
    memcpy(fallback.buttons, kDefaultButtons, sizeof(kDefaultButtons));
    remap = fallback;
    return kErrorCode_Error;
}

ErrorCode GetDefaultRemap(const char* name, Remap& remap) {
    if (name) {
        const Remap* found = RemapManager::GetInstancePtr()->GetDefaultRemap(name);
        if (found) {
            remap = *found;
            return kErrorCode_Success;
        }
        return kErrorCode_InvalidName;
    }
    return kErrorCode_InvalidName;
}

const Remap* GetRemap(const std::string& name) { return RemapManager::GetInstancePtr()->GetRemap(name); }

}  // namespace Pad

namespace Touch {

const Data& GetData(unsigned int device) { return touch().GetData(device); }
int GetMotionNum(unsigned int device) { return touch().GetMotionNum(device); }
const Motion& GetMotion(unsigned int device, int index) { return touch().GetMotion(device, index); }

}  // namespace Touch

Pad::ModuleBase& GetPad() { return pad(); }
Keybd::ModuleBase& GetKeybd() { return keybd(); }
Mouse::ModuleBase& GetMouse() { return mouse(); }
Touch::ModuleBase& GetTouch() { return touch(); }

void CollectActionMap(std::vector<IActionMap*>& out) { g_module_manager.CollectActionMap(out); }

ErrorCode Initialize(int flags) { return g_module_manager.Initialize(flags); }
void Finalize() { g_module_manager.Finalize(); }
ErrorCode Sync() { return g_module_manager.Sync(); }

ErrorCode StartPadModule(int param) {
    return g_module_manager.StartModule(Pad::CreateModule(), param);
}

ErrorCode StartKeybdModule(int param) {
    return g_module_manager.StartModule(Keybd::CreateModule(), param);
}

ErrorCode StartMouseModule(int param) {
    return g_module_manager.StartModule(Mouse::CreateModule(), param);
}

void StopModule(ModuleType type) {
    if (static_cast<unsigned int>(type) <= MODULE_TOUCH) g_module_manager.StopModule(type);
}

ModuleStatus GetModuleStatus(ModuleType type) {
    if (static_cast<unsigned int>(type) <= MODULE_TOUCH) return g_modules[type]->GetModuleStatus();
    return ModuleStatus();
}

int GetDeviceNum(ModuleType type) {
    if (static_cast<unsigned int>(type) <= MODULE_TOUCH) return g_modules[type]->GetDeviceNum();
    return 0;
}

IActionMap& CreateActionMap(const char* name) { return g_module_manager.CreateActionMap(name); }
void DeleteActionMap(const char* name) { g_module_manager.DeleteActionMap(name); }
IActionMap& GetActionMap(const char* name) { return g_module_manager.GetActionMap(name); }

void SetWindowHandle(unsigned int index, HWND hwnd) { g_window_handles[index] = hwnd; }
HWND GetWindowHandle(unsigned int index) { return g_window_handles[index]; }

LRESULT HookWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    pad().HookWindowMessage(hwnd, msg, wp, lp);
    keybd().HookWindowMessage(hwnd, msg, wp, lp);
    mouse().HookWindowMessage(hwnd, msg, wp, lp);
    return 0;
}

Gesture* CreateGesture(const GestureCreationDesc& desc) { return g_gesture_manager->Create(desc); }
void ReleaseGesture(Gesture* gesture) { g_gesture_manager->Release(gesture); }

namespace Mouse {

Event::Event() {
    x = 0;
    y = 0;
    z = 0;
    button = 0;
    type = 0;
}

Input::Input() {
    x = 0;
    y = 0;
    wheel = 0;
    buttons = 0;
    unk10 = 0;
    unk18 = 0;
}

}  // namespace Mouse

}  // namespace Drv
}  // namespace XG
