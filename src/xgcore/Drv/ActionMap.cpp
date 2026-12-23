#include "Drv/ActionMap.h"
#include "XG/Heap.h"

// Called in retail, not expanded.
extern template int std::string::compare(const std::string&) const noexcept;
extern template std::pair<std::map<std::string, XG::Drv::Action*>::iterator, bool>
std::map<std::string, XG::Drv::Action*>::_Try_emplace<std::string>(std::string&&);
extern template void std::vector<XG::Drv::IAction*>::push_back(XG::Drv::IAction* const&);

namespace XG {
namespace Drv {

static_assert(sizeof(ActionMap) == 0x48, "ActionMap size");

ActionMap::ActionMap(const char* name, int input_level)
    : m_actions(),
      m_name(name),
      m_input_level(input_level),
      m_repeat_delay(0.5f),
      m_repeat_interval(1.0f / 12.0f) {}

ActionMap::~ActionMap() {
    for (std::map<std::string, Action*>::iterator it = m_actions.begin(); it != m_actions.end(); ++it) {
        delete it->second;
    }
}

// Returns the action of that name if there is one already.
IAction& ActionMap::Create(const char* name) {
    std::map<std::string, Action*>::iterator it = m_actions.find(name);
    if (it != m_actions.end()) return *it->second;
    Action* action = XG_NEW_ALIGNED(16) Action(name);
    m_actions[name] = action;
    return *action;
}

void ActionMap::Delete(const char* name) {
    m_actions.erase(std::string(name));
}

// An unknown name gives an action without keys.
IAction& ActionMap::Get(const char* name) {
    if (m_actions.find(name) == m_actions.end()) {
        static Action s_empty("");
        return s_empty;
    }
    return *m_actions[name];
}

void ActionMap::SetInputLevel(int level) {
    m_input_level = level;
}

const char* ActionMap::GetName() const {
    return m_name.c_str();
}

void ActionMap::SetRepeat(unsigned int delay_ms, unsigned int interval_ms) {
    m_repeat_delay = static_cast<float>(delay_ms) * 0.001f;
    m_repeat_interval = static_cast<float>(interval_ms) * 0.001f;
}

void ActionMap::Update(float delta) {
    std::map<std::string, Action*>::iterator end = m_actions.end();
    for (std::map<std::string, Action*>::iterator it = m_actions.begin(); it != end; ++it) {
        it->second->Update(m_input_level, delta, m_repeat_delay, m_repeat_interval);
    }
}

void ActionMap::Collect(std::vector<IAction*>& out) {
    out.clear();
    for (const auto& entry : m_actions) {
        out.push_back(entry.second);
    }
}

}  // namespace Drv
}  // namespace XG
