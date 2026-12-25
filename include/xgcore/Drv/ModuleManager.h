#pragma once
// Owner of the active input modules, the action maps and the gestures. GUESS:
// all names.
#include <map>
#include "Drv/Drv.h"
#include "Drv/GestureManager.h"
#include "Drv/Keybd/KeybdModule.h"
#include "Drv/Mouse/MouseModule.h"
#include "Drv/Pad/PadModule.h"
#include "Drv/Pad/RemapManager.h"
#include "Drv/Touch/TouchModule.h"
#include "XG/Timer.h"

namespace XG {
namespace Drv {

class ActionMap;

// What is active while no real module is: devices without input.
struct DefaultModules {
    DefaultModules();

    ModuleInterface* modules[MODULE_COUNT];  // +0x000 the four below, by ModuleType
    Pad::PadModule pad;                      // +0x020
    Keybd::KeybdModule keybd;                // +0x328
    Mouse::MouseModule mouse;                // +0x340
    Touch::TouchModule touch;                // +0x3b0
};
static_assert(sizeof(DefaultModules) == 0x3c0, "DefaultModules size");

class ModuleManager {
public:
    enum Flag {
        FLAG_NO_MODULES = 1,  // StartModule deletes what it gets
    };

    ModuleManager();
    ~ModuleManager();

    ErrorCode Initialize(int flags);
    void Finalize();
    ErrorCode Sync();
    ErrorCode StartModule(ModuleInterface* module, int param);
    void StopModule(ModuleType type);
    IActionMap& CreateActionMap(const char* name);
    void DeleteActionMap(const char* name);
    IActionMap& GetActionMap(const char* name);
    void CollectActionMap(std::vector<IActionMap*>& out);

private:
    typedef std::map<std::string, ActionMap*> ActionMaps;

    ModuleInterface* m_modules[MODULE_COUNT];  // +0x000 g_modules of Drv.cpp
    ActionMaps m_action_maps;                  // +0x020
    GestureManager m_gestures;                 // +0x030
    int m_flags;                               // +0x048 Flag
    Timer m_timer;                             // +0x050
    Pad::RemapManager m_remaps;                // +0x078
    HWND m_window_handles[4];                  // +0x090 g_window_handles of Drv.cpp
    DefaultModules m_defaults;                 // +0x0b0
};
static_assert(sizeof(ModuleManager) == 0x470, "ModuleManager size");

// The only instance, 0x1805d3780. The linker knew that (probably LTCG): the
// methods of the game use its address and ignore `this`, so they name it here.
extern ModuleManager g_module_manager;

}  // namespace Drv
}  // namespace XG
