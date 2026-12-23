#pragma once
#include <vector>

namespace XG {
namespace Game {
namespace Battle {

class HudMessageListener;

// What a listener asks the observer and what the observer passes on.
// GUESS: all names.
struct HudMessageRequest {
    enum Kind { ASK = 1, GRANT = 2 };

    HudMessageRequest() : sender(nullptr), kind(0), id(0), is_refused(0) {}

    HudMessageListener* sender;
    int kind;
    int id;
    int is_refused;  // set by a listener that is still in the way

    bool operator==(const HudMessageRequest& other) const {
        return sender == other.sender && kind == other.kind && id == other.id;
    }
};
static_assert(sizeof(HudMessageRequest) == 0x18, "HudMessageRequest");

// Decides which of the message displays may show something, so that two of them
// do not cover each other. The class name comes from the RTTI. GUESS: member
// and method names.
class HudMessageObserver {
public:
    HudMessageObserver();   // 0x1401d90a0
    ~HudMessageObserver();  // 0x1401d91c0

    virtual void Request(const HudMessageRequest& request);  // 0x1401d9290

    void ClearRequests();  // 0x1401d9360
    void Update();         // 0x1401d94a0

    void Add(HudMessageListener* listener) {
        for (HudMessageListener* entry : m_listeners) {
            if (entry == listener) return;
        }
        m_listeners.push_back(listener);
    }
    void Remove(HudMessageListener* listener) {
        for (auto it = m_requests.begin(); it != m_requests.end();) {
            if (it->sender == listener) {
                it = m_requests.erase(it);
            } else {
                ++it;
            }
        }
        for (auto it = m_listeners.begin(); it != m_listeners.end();) {
            if (*it == listener) {
                it = m_listeners.erase(it);
            } else {
                ++it;
            }
        }
    }

private:
    void Clear();

    std::vector<HudMessageListener*> m_listeners;  // +0x08
    std::vector<HudMessageRequest> m_requests;     // +0x20
};
static_assert(sizeof(HudMessageObserver) == 0x38, "HudMessageObserver");

// A message display. The class name comes from the RTTI. GUESS: member and
// method names.
class HudMessageListener {
    friend class HudMessageObserver;

public:
    HudMessageListener();  // 0x1401d9060
    virtual ~HudMessageListener();                         // 0x1401d91b0
    virtual void OnRequest(HudMessageRequest& request) = 0;

    void Attach(HudMessageObserver* observer);  // 0x1401d92f0
    void SetWaiting(int is_waiting);            // 0x1401d9370
    void Detach();                              // 0x1401d93c0

protected:
    explicit HudMessageListener(HudMessageObserver* observer);
    void SetLeaving(int is_leaving);  // 0x14017ab20, folded

    HudMessageObserver* m_observer;  // +0x08
    int m_is_waiting;                // +0x10, has asked and got no answer yet
    int m_is_leaving;                // +0x14, another display has asked
    int m_next_id;                   // +0x18
};
static_assert(sizeof(HudMessageListener) == 0x20, "HudMessageListener");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
