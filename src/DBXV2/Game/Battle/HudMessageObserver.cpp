#include "XG/Heap.h"
#include "Game/Battle/HudMessageObserver.h"

namespace std {
extern template vector<XG::Game::Battle::HudMessageListener*>::~vector();      // 0x14003e8b0
extern template vector<XG::Game::Battle::HudMessageRequest>::~vector();        // 0x1400edb40
}  // namespace std

namespace XG {
namespace Game {
namespace Battle {

HudMessageListener::HudMessageListener(HudMessageObserver* observer)
    : m_observer(observer), m_is_waiting(0), m_is_leaving(0), m_next_id(0) {
    Detach();
}
HudMessageListener::HudMessageListener() : HudMessageListener(nullptr) {}

HudMessageListener::~HudMessageListener() { Detach(); }

HudMessageObserver::HudMessageObserver() {
    m_listeners.reserve(8);
    m_requests.reserve(8);
    Clear();
}

HudMessageObserver::~HudMessageObserver() { Clear(); }

inline void HudMessageObserver::Clear() {
    for (HudMessageListener* listener : m_listeners) listener->m_observer = nullptr;
    m_listeners.clear();
    m_requests.clear();
}

void HudMessageObserver::Request(const HudMessageRequest& request) {
    for (const HudMessageRequest& entry : m_requests) {
        if (entry == request) return;
    }
    m_requests.push_back(request);
}

void HudMessageListener::Attach(HudMessageObserver* observer) {
    Detach();
    if (observer) {
        m_observer = observer;
        observer->Add(this);
    }
}

void HudMessageObserver::ClearRequests() { m_requests.clear(); }

void HudMessageListener::SetWaiting(int is_waiting) {
    m_is_waiting = is_waiting;
    if (is_waiting) {
        HudMessageRequest request;
        request.id = m_next_id++;
        request.sender = this;
        request.kind = HudMessageRequest::ASK;
        if (m_observer) m_observer->Request(request);
    }
}

void HudMessageListener::Detach() {
    if (m_observer) {
        m_observer->Remove(this);
        m_observer = nullptr;
    }
}

// The oldest request is granted when no other display refuses it.
void HudMessageObserver::Update() {
    if (m_requests.empty()) return;
    auto first = m_requests.begin();
    HudMessageRequest request = *first;
    request.is_refused = 0;
    for (HudMessageListener* listener : m_listeners) {
        if (listener == request.sender) continue;
        listener->OnRequest(request);
    }
    if (!request.is_refused && request.sender) {
        HudMessageRequest answer;
        answer.kind = HudMessageRequest::GRANT;
        request.sender->OnRequest(answer);
        m_requests.erase(first);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
