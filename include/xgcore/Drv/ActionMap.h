#pragma once
#include "XG/Api.h"
#include "Drv/Action.h"
#include <map>
#include <string>
#include <vector>

namespace XG {
namespace Drv {

class IActionMap {
public:
    virtual ~IActionMap() {}
    virtual IAction& Create(const char* name) = 0;
    virtual void Delete(const char* name) = 0;
    virtual IAction& Get(const char* name) = 0;
    virtual void SetRepeat(unsigned int delay_ms, unsigned int interval_ms) = 0;
};

class XGCORE_API ActionMap : public IActionMap {
    // The DLL exports no copy members.
    ActionMap(const ActionMap&) = delete;
    ActionMap& operator=(const ActionMap&) = delete;

public:
    ActionMap(const char* name, int input_level);
    virtual ~ActionMap();

    virtual IAction& Create(const char* name);
    virtual void Delete(const char* name);
    virtual IAction& Get(const char* name);
    virtual void SetRepeat(unsigned int delay_ms, unsigned int interval_ms);

    void SetInputLevel(int level);
    const char* GetName() const;
    void Update(float delta);
    void Collect(std::vector<IAction*>& out);

private:
    std::map<std::string, Action*> m_actions;  // +0x08
    std::string m_name;                        // +0x18
    int m_input_level;                         // +0x38
    float m_repeat_delay;                      // +0x3c
    float m_repeat_interval;                   // +0x40
};

}  // namespace Drv
}  // namespace XG
