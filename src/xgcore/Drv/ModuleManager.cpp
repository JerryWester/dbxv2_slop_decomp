#include "Drv/ModuleManager.h"
#include "Afx/IFramework.h"
#include "Drv/ActionMap.h"
#include "XG/HeapManager.h"

// Called in retail, not expanded.
extern template int std::string::compare(const std::string&) const noexcept;
extern template std::pair<std::map<std::string, XG::Drv::ActionMap*>::iterator, bool>
std::map<std::string, XG::Drv::ActionMap*>::_Try_emplace<std::string>(std::string&&);
extern template void std::vector<XG::Drv::IActionMap*>::push_back(XG::Drv::IActionMap* const&);

namespace XG {
namespace Drv {

namespace Touch {

static Data s_no_data;
static Motion s_no_motion;

const Data& TouchModule::GetData(unsigned int) { return s_no_data; }
const Motion& TouchModule::GetMotion(unsigned int, int) { return s_no_motion; }

}  // namespace Touch

ModuleManager g_module_manager;

DefaultModules::DefaultModules() {
    modules[MODULE_PAD] = &pad;
    modules[MODULE_KEYBD] = &keybd;
    modules[MODULE_MOUSE] = &mouse;
    modules[MODULE_TOUCH] = &touch;
}

ModuleManager::ModuleManager() : m_action_maps(), m_flags(0) {
    for (int i = 0; i < MODULE_COUNT; ++i) m_modules[i] = m_defaults.modules[i];
    for (int i = 0; i < 4; ++i) m_window_handles[i] = nullptr;
}

ModuleManager::~ModuleManager() {}

ErrorCode ModuleManager::Initialize(int flags) {
    g_module_manager.m_flags = flags;
    g_module_manager.m_timer.Start();
    g_module_manager.CreateActionMap("");
    g_module_manager.m_remaps.Initialize();
    GestureCreationDesc desc;
    desc.type = GESTURE_TAP;
    g_module_manager.m_gestures.Create(desc);
    desc.type = GESTURE_DRAG;
    g_module_manager.m_gestures.Create(desc);
    desc.type = GESTURE_PINCH;
    g_module_manager.m_gestures.Create(desc);
    return kErrorCode_Success;
}

void ModuleManager::Finalize() {
    g_module_manager.m_remaps.Finalize();
    g_module_manager.m_gestures.Finalize();
    ActionMaps::iterator end = g_module_manager.m_action_maps.end();
    for (ActionMaps::iterator it = g_module_manager.m_action_maps.begin(); it != end; ++it) {
        delete it->second;
    }
    g_module_manager.m_action_maps.clear();
    for (int i = 0; i < MODULE_COUNT; ++i) {
        g_module_manager.StopModule(static_cast<ModuleType>(i));
    }
}

ErrorCode ModuleManager::Sync() {
    ErrorCode first = kErrorCode_Success;
    if (!Afx::IFramework::GetInstance()->IsAppActive()) return kErrorCode_Success;
    g_module_manager.m_timer.Update();
    float seconds = g_module_manager.m_timer.GetElapsedTime();
    ErrorCode result = kErrorCode_Success;
    for (int i = 0; i < MODULE_COUNT; ++i) {
        result = g_module_manager.m_modules[i]->vf03(seconds);
        // The first error is kept, but the last result is returned.
        if (result != kErrorCode_Success && first == kErrorCode_Success) first = result;
    }
    ActionMaps::iterator end = g_module_manager.m_action_maps.end();
    for (ActionMaps::iterator it = g_module_manager.m_action_maps.begin(); it != end; ++it) {
        it->second->Update(seconds);
    }
    g_module_manager.m_gestures.Update();
    return result;
}

ErrorCode ModuleManager::StartModule(ModuleInterface* module, int param) {
    if (!module) return kErrorCode_Success;
    ModuleType type = module->GetModuleType();
    g_module_manager.StopModule(type);
    if (g_module_manager.m_flags & FLAG_NO_MODULES) {
        delete module;
        module = nullptr;
    }
    ErrorCode result = kErrorCode_Success;
    if (module) {
        g_module_manager.m_modules[type] = module;
        result = module->vf01(param);
        if (result == kErrorCode_Success) return result;
        delete module;
        // GUESS: there is no such device, which is no error.
        if (result == kErrorCode_NotFound) result = kErrorCode_Success;
    }
    g_module_manager.m_modules[type] = g_module_manager.m_defaults.modules[type];
    return result;
}

void ModuleManager::StopModule(ModuleType type) {
    ModuleInterface*& module = g_module_manager.m_modules[type];
    if (module != g_module_manager.m_defaults.modules[type]) {
        if (module) {
            module->vf02();
            delete module;
        }
        module = g_module_manager.m_defaults.modules[type];
    }
}

void ModuleManager::DeleteActionMap(const char* name) {
    if (!name || !*name) return;
    ActionMaps::iterator it = g_module_manager.m_action_maps.find(name);
    if (it != g_module_manager.m_action_maps.end()) {
        delete it->second;
        g_module_manager.m_action_maps.erase(it);
    }
}

IActionMap& ModuleManager::GetActionMap(const char* name) {
    ActionMaps::iterator it = g_module_manager.m_action_maps.find(name ? name : "");
    if (it != g_module_manager.m_action_maps.end() && it->second) return *it->second;
    return *g_module_manager.m_action_maps[""];
}

void ModuleManager::CollectActionMap(std::vector<IActionMap*>& out) {
    out.clear();
    ActionMaps::iterator end = g_module_manager.m_action_maps.end();
    for (ActionMaps::iterator it = g_module_manager.m_action_maps.begin(); it != end; ++it) {
        out.push_back(it->second);
    }
}

}  // namespace Drv
}  // namespace XG
