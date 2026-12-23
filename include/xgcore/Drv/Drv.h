#pragma once
#include <list>
#include <stdexcept>  // string classes without <string>, see docs/matching_idioms.md
#include <vector>
#include <string.h>
#include <windows.h>
#include "XG/Api.h"
#include "XG/ErrorCode.h"

namespace XG {
namespace Drv {

enum DeviceStatus { };
enum ModuleType { MODULE_PAD, MODULE_KEYBD, MODULE_MOUSE, MODULE_TOUCH, MODULE_COUNT };
enum ModuleStatus { };

class IActionMap;
class Gesture;
struct GestureCreationDesc;

// Common part of the input modules (pad, keyboard, mouse, touch). GUESS:
// the names of slots 1 to 4.
class ModuleInterface {
public:
    virtual ~ModuleInterface();
    virtual ErrorCode vf01(int param) = 0;
    virtual void vf02() = 0;
    virtual ErrorCode vf03(float seconds) = 0;
    virtual ModuleType GetModuleType() = 0;                                        // [4]
    virtual ModuleStatus GetModuleStatus() = 0;                                    // [5]
    virtual int GetDeviceNum() = 0;                                                // [6]
    virtual LRESULT HookWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) = 0;  // [7]
};

namespace Keybd {
struct Event;
struct ModifierKey;

class ModuleBase : public ModuleInterface {
public:
    virtual int GetEventNum(unsigned int device) = 0;                     // [8]
    virtual const Event& GetEvent(unsigned int device, int index) = 0;    // [9]
    virtual int GetKeyState(int key) = 0;                                 // [10]
    virtual int IsKeyDown(int key) = 0;                                   // [11]
    virtual int IsKeyDownRepeat(int key) = 0;                             // [12]
    virtual int IsKeyUp(int key) = 0;                                     // [13]
    virtual const ModifierKey& GetModifier() = 0;                         // [14]
    // GUESS: the trailing argument (the original passes an unset register
    // before it, which LTCG allowed since the callee ignores it).
    virtual std::string GetKeyLabel(unsigned int key, int unused, int flags) = 0;  // [15]
    virtual DeviceStatus GetStatus(unsigned int device) = 0;              // [16]
    virtual void ResetInput() = 0;                                        // [17]
    virtual void JustActivated(bool activated) = 0;                       // [18]
    virtual int IsJustActivated() = 0;                                    // [19]
    virtual int IsAppActive() = 0;                                        // [20]
    virtual void SetActive(bool active) = 0;                              // [21]
    virtual unsigned int GetScanFromVirtual(unsigned int vk) = 0;         // [22]
    virtual unsigned int GetVirtualFromScan(unsigned int scan) = 0;       // [23]
};

// GUESS: the name. Allocates the 0xf30-byte concrete module; retail inlines it.
ModuleBase* CreateModule();

XGCORE_API int GetEventNum(unsigned int device);
XGCORE_API const Event& GetEvent(unsigned int device, int index);
XGCORE_API int GetKeyState(int key);
XGCORE_API int IsKeyDown(int key);
XGCORE_API int IsKeyDownRepeat(int key);
XGCORE_API int IsKeyUp(int key);
XGCORE_API const ModifierKey& GetModifier();
XGCORE_API DeviceStatus GetStatus(unsigned int device);
XGCORE_API std::string GetKeyLabel(unsigned int key);
XGCORE_API void ResetInput();
XGCORE_API int IsJustActivated();
XGCORE_API void JustActivated(bool activated);
XGCORE_API void Activate();
XGCORE_API void Deactivate();
XGCORE_API int IsAppActive();
XGCORE_API unsigned int GetScanFromVirtual(unsigned int vk);
XGCORE_API unsigned int GetVirtualFromScan(unsigned int scan);
}  // namespace Keybd

namespace Mouse {
enum CursorMode {
    CURSOR_NORMAL,
    CURSOR_HIDDEN,  // over the window
    CURSOR_LOCKED,  // stays where it is
};

enum EventType {
    EVENT_MOVE,
    EVENT_BUTTON_DOWN,
    EVENT_BUTTON_UP,
    EVENT_WHEEL,
};

enum Button {
    BUTTON_LEFT = 0x1,
    BUTTON_RIGHT = 0x2,
    BUTTON_MIDDLE = 0x4,
    BUTTON_X1 = 0x8,
    BUTTON_X2 = 0x10,
};

// The empty Event and Input returned for a missing device are function
// statics with a guard in the original.
struct Event {
    Event() {
        type = 0;
        buttons = 0;
        position.x = 0;
        position.y = 0;
        wheel = 0;
    }

    int type;               // 0x00 EventType
    unsigned int buttons;   // 0x04 the button of a button event, else all that are down
    POINT position;         // 0x08
    int wheel;              // 0x10
};
static_assert(sizeof(Event) == 0x14, "Event size");

struct Input {
    Input() {
        position.x = 0;
        position.y = 0;
        movement.x = 0;
        movement.y = 0;
        buttons = 0;
        pressed = 0;
        released = 0;
        wheel = 0;
    }
    void Clear() { memset(this, 0, sizeof(*this)); }

    POINT position;         // 0x00
    POINT movement;         // 0x08 since the last update
    union {
        struct {
            unsigned int buttons;  // 0x10
            unsigned int pressed;  // 0x14 since the last update
        };
        unsigned __int64 unk10;    // the name that Game/Battle uses
    };
    unsigned int released;  // 0x18
    int wheel;              // 0x1c
};
static_assert(sizeof(Input) == 0x20, "Input size");

class EventSource;

// What a source reports, before the device adds it up.
struct RawEvent {
    enum Type {
        MOVE_BY,          // x and y count as movement only
        MOVE_TO,
        MOVE_CURSOR_BY,   // moves the position too
        SET_BUTTONS,      // x is the new state
        TURN_WHEEL,       // x is the distance
    };
    RawEvent(int type_) : type(type_) {}

    int type;  // Type
    int x, y;
};

struct Device {
    Device() : cursor_mode(CURSOR_NORMAL), cursor_timeout(0.0f) {}

    std::list<EventSource*> sources;
    std::list<RawEvent> raw_events;  // 0x10
    std::vector<Event> events;       // 0x20
    Input input;                     // 0x38
    Input last_input;                // 0x58
    CursorMode cursor_mode;          // 0x78
    float cursor_timeout;            // 0x7c
};
static_assert(sizeof(Device) == 0x80, "Device size");

class ModuleBase : public ModuleInterface {
public:
    virtual void ResetInput() = 0;                           // [8]
    virtual int IsCursorVisible() = 0;                       // [9]
    virtual void SetScreenSize(int width, int height) = 0;   // [10] GUESS name
    // A device by its number or its window.
    virtual Device* GetDevice(ULONG_PTR device) = 0;         // [11]
    virtual Device* AddDevice(ULONG_PTR device) = 0;         // [12]
    virtual void vf13(float seconds) = 0;
    virtual const Input& GetWInput() = 0;                    // [14]
    virtual DeviceStatus GetStatus(unsigned int device) = 0;  // [15]
};

// GUESS: the name. Allocates the 0x2e0-byte concrete module; retail inlines it.
ModuleBase* CreateModule();

XGCORE_API void SetCursorMode(unsigned int device, CursorMode mode);
XGCORE_API CursorMode GetCursorMode(unsigned int device);
XGCORE_API void SetCursorTimeout(unsigned int device, float timeout);
XGCORE_API int GetEventNum(unsigned int device);
XGCORE_API const Event& GetEvent(unsigned int device, int index);
XGCORE_API const Input& GetInput(unsigned int device);
XGCORE_API void ResetInput();
XGCORE_API const Input& GetWInput();
XGCORE_API DeviceStatus GetStatus(unsigned int device);
}  // namespace Mouse

namespace Pad {
struct Capabilities;
struct Input;
// #1319: CVibration 0x1402ef8d0 initializes 0x20 bytes before its cookie.
// Only the two float fields are identified; +8..+0x1f are observed as zero.
struct Vibration {
    float strength0;
    float strength1;
    unsigned char opaque08[0x18];
};
static_assert(sizeof(Vibration) == 0x20, "observed vibration value extent");
struct Remap;

class ModuleBase : public ModuleInterface {
public:
    virtual int GetConnectedDeviceCount() = 0;                          // [8]
    virtual int GetMaxDeviceCount() = 0;                                // [9]
    virtual DeviceStatus GetStatus(unsigned int device) = 0;            // [10]
    virtual const Capabilities& GetCapabilities(unsigned int device) = 0;  // [11]
    // GUESS: 1 is the remapped input, 2 the raw one.
    virtual const Input& GetInput(unsigned int device, int kind) = 0;   // [12]
    virtual void vf13() = 0;
    virtual const Vibration& GetVibration(unsigned int device) = 0;     // [14]
    virtual int IsEnableVibration(unsigned int device) = 0;             // [15]
    virtual void EnableVibration(unsigned int device, int enable) = 0;  // [16]
    virtual void SetVibration(unsigned int device, const Vibration& vibration) = 0;  // [17]
    virtual void vf18() = 0;
    virtual void vf19(void* unk0, void* unk1) = 0;
    virtual const char* GetDeviceName(unsigned int device) = 0;         // [20]
    virtual void vf21() = 0;
    virtual void SetRemap(unsigned int device, const Remap* remap) = 0;  // [22]
};

ModuleBase* CreateModule();

XGCORE_API int GetConnectedDeviceCount();
XGCORE_API int GetMaxDeviceCount();
XGCORE_API DeviceStatus GetStatus(unsigned int device);
XGCORE_API const Capabilities& GetCapabilities(unsigned int device);
XGCORE_API const Input& GetInput(unsigned int device);
XGCORE_API const Input& GetRawInput(unsigned int device);
XGCORE_API const Vibration& GetVibration(unsigned int device);
XGCORE_API int IsEnableVibration(unsigned int device);
XGCORE_API void EnableVibration(unsigned int device, int enable);
XGCORE_API void SetVibration(unsigned int device, const Vibration& vibration);
XGCORE_API void RegisterRemap(const char* name, const Remap& remap);
XGCORE_API void ApplyRemap();
// Copies the registered (or default) remap of a device; both return nonzero
// when there is none, GetRemap after filling in a built-in fallback.
XGCORE_API ErrorCode GetRemap(const char* name, Remap& remap);
XGCORE_API ErrorCode GetDefaultRemap(const char* name, Remap& remap);
XGCORE_API const Remap* GetRemap(const std::string& name);
}  // namespace Pad

namespace Touch {
struct Data;
struct Motion;

class ModuleBase : public ModuleInterface {
public:
    virtual const Data& GetData(unsigned int device) = 0;                   // [8]
    virtual int GetMotionNum(unsigned int device) = 0;                      // [9]
    virtual const Motion& GetMotion(unsigned int device, int index) = 0;    // [10]
};

XGCORE_API const Data& GetData(unsigned int device);
XGCORE_API int GetMotionNum(unsigned int device);
XGCORE_API const Motion& GetMotion(unsigned int device, int index);
}  // namespace Touch

// Owner of the active modules and the action maps. GUESS: all names. Its
// module table is what Drv.cpp reads as g_modules, so there is one global
// instance; LTCG dropped the unused `this` at every call to it.
class ModuleManager {
public:
    ErrorCode Initialize(int flags);
    void Finalize();
    ErrorCode Sync();
    ErrorCode StartModule(ModuleInterface* module, int param);
    void StopModule(ModuleType type);
    IActionMap& CreateActionMap(const char* name);
    void DeleteActionMap(const char* name);
    IActionMap& GetActionMap(const char* name);
    void CollectActionMap(std::vector<IActionMap*>& out);
};

class GestureManager {
public:
    Gesture* Create(const GestureCreationDesc& desc);
    void Release(Gesture* gesture);
};

XGCORE_API ErrorCode Initialize(int flags);
XGCORE_API void Finalize();
XGCORE_API ErrorCode Sync();
// GUESS: the parameter goes to the new module's Initialize, meaning unknown.
XGCORE_API ErrorCode StartPadModule(int param);
XGCORE_API ErrorCode StartKeybdModule(int param);
XGCORE_API ErrorCode StartMouseModule(int param);
XGCORE_API void StopModule(ModuleType type);
XGCORE_API IActionMap& CreateActionMap(const char* name);
XGCORE_API void DeleteActionMap(const char* name);
XGCORE_API IActionMap& GetActionMap(const char* name);
XGCORE_API void CollectActionMap(std::vector<IActionMap*>& out);
XGCORE_API Gesture* CreateGesture(const GestureCreationDesc& desc);
XGCORE_API void ReleaseGesture(Gesture* gesture);
XGCORE_API Pad::ModuleBase& GetPad();
XGCORE_API Keybd::ModuleBase& GetKeybd();
XGCORE_API Mouse::ModuleBase& GetMouse();
XGCORE_API Touch::ModuleBase& GetTouch();
XGCORE_API ModuleStatus GetModuleStatus(ModuleType type);
XGCORE_API int GetDeviceNum(ModuleType type);
XGCORE_API void SetWindowHandle(unsigned int index, HWND hwnd);
XGCORE_API HWND GetWindowHandle(unsigned int index);
XGCORE_API LRESULT HookWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

}  // namespace Drv
}  // namespace XG
