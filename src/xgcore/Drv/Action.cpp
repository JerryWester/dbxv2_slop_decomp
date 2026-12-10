#include "Drv/Action.h"
#include "XG/Heap.h"
#include <algorithm>

namespace XG {
namespace Drv {

static_assert(sizeof(ActionKey) == 0x0c, "ActionKey size");
static_assert(sizeof(Action::State) == 0x08, "Action::State size");
static_assert(sizeof(Action) == 0x60, "Action size");

Action::Action(const char* name)
    : m_keys(), m_name(name), m_digital(0), m_analog(0.0f), m_unk58(0) {}

int Action::GetState() const { return m_states[0].state; }
int Action::GetDown() const { return m_states[0].down; }
int Action::GetUp() const { return m_states[0].up; }
unsigned char Action::GetRepeat() const { return m_states[0].repeat; }
const char* Action::GetName() const { return m_name.c_str(); }
int Action::Count() const { return static_cast<int>(m_keys.size()); }

void Action::BindKey(ActionType type, unsigned int device, int code) {
    ActionKey key;
    key.device = device;
    key.type = type;
    key.code = code;
    m_keys.push_back(key);
}

void Action::UnbindKey(ActionType type) {
    struct MatchType {
        ActionType target;
        bool operator()(const ActionKey& key) const { return key.type == target; }
    };
    MatchType pred;
    pred.target = type;
    m_keys.erase(std::remove_if(m_keys.begin(), m_keys.end(), pred), m_keys.end());
}

void Action::Collect(std::vector<ActionKey*>& out) {
    out.clear();
    for (std::vector<ActionKey>::iterator it = m_keys.begin(); it != m_keys.end(); ++it) {
        ActionKey* key = &(*it);
        out.push_back(key);
    }
}

}  // namespace Drv
}  // namespace XG
