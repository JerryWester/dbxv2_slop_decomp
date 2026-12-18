#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <unordered_set>
#include <vector>

namespace XG {
namespace Game {
namespace Battle {

template <typename Command>
class ShenronSubject;

// RTTI ShenronObserver<Command> (base of ShenronCallBackObserver<Command> and
// ShenronActionObserver / ShenronAttackObserver / ShenronBarrierObserver / ShenronErodeObserver).
// GUESS: method and member names.
template <typename Command>
class ShenronObserver {
public:
    ShenronObserver() : m_subject08(nullptr) {}
    virtual ~ShenronObserver() { Detach(); }
    virtual void OnNotify(const Command& cmd) = 0;

    void Attach(ShenronSubject<Command>* subject);

    void Detach() {
        if (m_subject08 != nullptr) {
            m_subject08->Remove(this);
        }
        m_subject08 = nullptr;
    }

    ShenronSubject<Command>* m_subject08;  // +0x08
};

// RTTI ShenronCallBackObserver<Command> (0x50 bytes: ShenronObserver + std::function callback).
// GUESS: method and member names.
template <typename Command>
class ShenronCallBackObserver : public ShenronObserver<Command> {
public:
    ShenronCallBackObserver() : ShenronObserver<Command>(), m_callback10() {}
    ~ShenronCallBackObserver() override = default;

    void OnNotify(const Command& cmd) override {
        if (m_callback10) {
            m_callback10(cmd);
        }
    }

    void SetCallback(const std::function<void(const Command&)>& cb) {
        m_callback10 = cb;
    }

    std::function<void(const Command&)> m_callback10;  // +0x10..+0x4f
};

// RTTI ShenronSubject<Command> (0x48 bytes: vptr + std::unordered_set<ShenronObserver<Command>*>).
// Instantiated for ShenronActionCommand, ShenronAttackCommand, ShenronBarrierCommand,
// and ShenronErodeCommand.
// GUESS: method and member names.
template <typename Command>
class ShenronSubject {
public:
    ShenronSubject() : m_observers08() {}

    virtual ~ShenronSubject() {
        const std::size_t count = m_observers08.size();
        std::vector<ShenronObserver<Command>*> copy(count);
        std::size_t idx = 0;
        for (ShenronObserver<Command>* obs : m_observers08) {
            copy[idx++] = obs;
        }
        for (std::size_t i = 0; i < count; ++i) {
            copy[i]->Detach();
        }
    }

    void Remove(ShenronObserver<Command>* observer) {
        if (m_observers08.find(observer) != m_observers08.end()) {
            m_observers08.erase(observer);
            observer->Detach();
        }
    }

    void Notify(const Command& cmd) {
        std::vector<ShenronObserver<Command>*> copy;
        copy.reserve(m_observers08.size());
        for (typename std::unordered_set<ShenronObserver<Command>*>::iterator it = m_observers08.begin();
             it != m_observers08.end(); ++it) {
            copy.push_back(*it);
        }
        for (typename std::vector<ShenronObserver<Command>*>::iterator it = copy.begin();
             it != copy.end(); ++it) {
            if (*it != nullptr) {
                (*it)->OnNotify(cmd);
            }
        }
    }

    std::unordered_set<ShenronObserver<Command>*> m_observers08;  // +0x08..+0x47
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
