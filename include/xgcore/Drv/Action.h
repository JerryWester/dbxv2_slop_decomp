#pragma once
#include "XG/Api.h"
#include <string>
#include <vector>

namespace XG {
namespace Drv {

enum ActionType : int {};

struct ActionKey {
    unsigned int device;  // +0x00
    ActionType type;      // +0x04
    int code;             // +0x08
};

class IAction {
public:
    virtual ~IAction() {}
    virtual void BindKey(ActionType type, unsigned int device, int code) = 0;
    virtual void UnbindKey(ActionType type) = 0;
    virtual int GetDigital() const = 0;
    virtual float GetAnalog() const = 0;
    virtual int GetState() const = 0;
    virtual int GetDown() const = 0;
    virtual int GetUp() const = 0;
    virtual unsigned char GetRepeat() const = 0;
    virtual float GetHoldTime() const = 0;
};

class XGCORE_API Action : public IAction {
    // The DLL exports no copy members.
    Action(const Action&) = delete;
    Action& operator=(const Action&) = delete;

public:
    struct State {
        State() : state(0), down(0), up(0), repeat(0), hold_time(0.0f) {}
        unsigned char state;   // +0x00
        unsigned char down;    // +0x01
        unsigned char up;      // +0x02
        unsigned char repeat;  // +0x03
        float hold_time;       // +0x04
    };

    explicit Action(const char* name);
    virtual ~Action() = default;

    virtual void BindKey(ActionType type, unsigned int device, int code);
    virtual void UnbindKey(ActionType type);
    virtual int GetDigital() const { return m_digital; }
    virtual float GetAnalog() const { return m_analog; }
    virtual int GetState() const;
    virtual int GetDown() const;
    virtual int GetUp() const;
    virtual unsigned char GetRepeat() const;
    virtual float GetHoldTime() const { return m_states[0].hold_time; }

    const char* GetName() const;
    int Count() const;
    void Update(int input_level, float delta, float repeat_delay, float repeat_interval);
    void Collect(std::vector<ActionKey*>& out);

private:
    std::vector<ActionKey> m_keys;  // +0x08
    std::string m_name;             // +0x20
    int m_digital;                  // +0x40
    float m_analog;                 // +0x44
    State m_states[2];              // +0x48
    unsigned char m_unk58;          // +0x58
};

}  // namespace Drv
}  // namespace XG
