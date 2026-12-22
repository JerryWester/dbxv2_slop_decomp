#pragma once
#include <string>
#include <vector>

namespace XG {
namespace Game {
namespace Agent {
namespace Client {

// GUESS: slot names. The 50 notification slots precede the destructor
// (vtable 0x1410eb4e8); each container slot k forwards to m_slot<k>.
class IInformationListener {
public:
    virtual void vf00(const void* arg) = 0;
    virtual void vf01(const void* arg) = 0;
    virtual void vf02(const void* arg) = 0;
    virtual void vf03(const void* arg) = 0;
    virtual void vf04(const void* arg) = 0;
    virtual void vf05(const void* arg) = 0;
    virtual void vf06(const void* arg) = 0;
    virtual void vf07(const void* arg) = 0;
    virtual void vf08(const void* arg) = 0;
    virtual void vf09(const std::string& text) = 0;
    virtual void vf10(const void* arg) = 0;
    virtual void vf11(const void* arg) = 0;
    virtual void vf12(const void* arg) = 0;
    virtual void vf13(const void* arg) = 0;
    virtual void vf14(const void* arg) = 0;
    virtual void vf15(const void* arg) = 0;
    virtual void vf16(const void* arg) = 0;
    virtual void vf17(const void* arg) = 0;
    virtual void vf18(const void* arg) = 0;
    virtual void vf19(const void* arg) = 0;
    virtual void vf20(const void* arg) = 0;
    virtual void vf21(const void* arg) = 0;
    virtual void vf22(const void* arg) = 0;
    virtual void vf23(const void* arg) = 0;
    virtual void vf24(const void* arg) = 0;
    virtual void vf25(const void* arg) = 0;
    virtual void vf26(const void* arg) = 0;
    virtual void vf27(const void* arg) = 0;
    virtual void vf28(const void* arg) = 0;
    virtual void vf29(const void* arg) = 0;
    virtual void vf30(const void* arg) = 0;
    virtual void vf31(const void* arg) = 0;
    virtual void vf32(const void* arg) = 0;
    virtual void vf33(const void* arg) = 0;
    virtual void vf34(const void* arg) = 0;
    virtual void vf35(const void* arg) = 0;
    virtual void vf36(const void* arg) = 0;
    virtual void vf37(const void* arg) = 0;
    virtual void vf38(const void* arg) = 0;
    virtual void vf39(const void* arg) = 0;
    virtual void vf40(const void* arg) = 0;
    virtual void vf41(const void* arg) = 0;
    virtual void vf42(const void* arg) = 0;
    virtual void vf43(const void* arg) = 0;
    virtual void vf44(const void* arg) = 0;
    virtual void vf45(const void* arg) = 0;
    virtual void vf46(const void* arg, const std::string& text) = 0;
    virtual void vf47(const void* arg) = 0;
    virtual void vf48(const void* arg) = 0;
    virtual void vf49(const void* arg) = 0;
    virtual ~IInformationListener() {}
};

// A registered callback: an opaque receiver and the function invoked with it.
struct ListenerEntry {
    ListenerEntry(void* receiver, void* func) : m_receiver(receiver), m_func(func) {}
    ListenerEntry(const ListenerEntry& other)
        : m_receiver(other.m_receiver), m_func(other.m_func) {}
    ListenerEntry& operator=(const ListenerEntry& other) {
        if (this != &other) {
            m_receiver = other.m_receiver;
            m_func = other.m_func;
        }
        return *this;
    }
    bool operator==(const ListenerEntry& other) const {
        return m_receiver == other.m_receiver && m_func == other.m_func;
    }

    void* m_receiver;
    void* m_func;
};

// Registered callbacks for one notification. m_cursor is a member so that
// callbacks may unregister entries while a notification is being delivered.
struct ListenerSlot20 {
    ListenerSlot20() : m_listeners(), m_cursor() {
        m_listeners.reserve(4);
        m_cursor = m_listeners.end();
    }

    ListenerSlot20& operator+=(const ListenerEntry& entry);  // 0x1406aad60
    ListenerSlot20& operator-=(const ListenerEntry& entry);  // 0x1406aae00

    template <typename... Args>
    void Notify(Args... args) {
        typedef void (*Func)(void* receiver, Args... args);
        for (m_cursor = m_listeners.begin(); m_listeners.end() != m_cursor;) {
            reinterpret_cast<Func>(m_cursor->m_func)(m_cursor->m_receiver, args...);
            if (m_listeners.end() == m_cursor) break;
            ++m_cursor;
        }
    }

    std::vector<ListenerEntry> m_listeners;            // +0x00..+0x17 (noexcept dtor sub_14006f480)
    std::vector<ListenerEntry>::iterator m_cursor;     // +0x18..+0x1f
};

class InformationListenerContainer : public IInformationListener {
public:
    InformationListenerContainer();
    virtual ~InformationListenerContainer();
    void vf09(const std::string& text) override;
    void vf17(const void* arg) override;
    void vf18(const void* arg) override;
    void vf19(const void* arg) override;
    void vf20(const void* arg) override;
    void vf21(const void* arg) override;
    void vf22(const void* arg) override;
    void vf23(const void* arg) override;
    void vf24(const void* arg) override;
    void vf25(const void* arg) override;
    void vf26(const void* arg) override;
    void vf27(const void* arg) override;
    void vf28(const void* arg) override;
    void vf29(const void* arg) override;
    void vf30(const void* arg) override;
    void vf31(const void* arg) override;
    void vf32(const void* arg) override;
    void vf33(const void* arg) override;
    void vf34(const void* arg) override;
    void vf35(const void* arg) override;
    void vf36(const void* arg) override;
    void vf37(const void* arg) override;
    void vf38(const void* arg) override;
    void vf39(const void* arg) override;
    void vf40(const void* arg) override;
    void vf41(const void* arg) override;
    void vf42(const void* arg) override;
    void vf43(const void* arg) override;
    void vf44(const void* arg) override;
    void vf45(const void* arg) override;
    void vf46(const void* arg, const std::string& text) override;
    void vf47(const void* arg) override;
    void vf48(const void* arg) override;
    void vf49(const void* arg) override;

private:
    ListenerSlot20 m_slot00;  // +0x008
    ListenerSlot20 m_slot01;  // +0x028
    ListenerSlot20 m_slot02;  // +0x048
    ListenerSlot20 m_slot03;  // +0x068
    ListenerSlot20 m_slot04;  // +0x088
    ListenerSlot20 m_slot05;  // +0x0a8
    ListenerSlot20 m_slot06;  // +0x0c8
    ListenerSlot20 m_slot07;  // +0x0e8
    ListenerSlot20 m_slot08;  // +0x108
    ListenerSlot20 m_slot09;  // +0x128
    ListenerSlot20 m_slot10;  // +0x148
    ListenerSlot20 m_slot11;  // +0x168
    ListenerSlot20 m_slot12;  // +0x188
    ListenerSlot20 m_slot13;  // +0x1a8
    ListenerSlot20 m_slot14;  // +0x1c8
    ListenerSlot20 m_slot15;  // +0x1e8
    ListenerSlot20 m_slot16;  // +0x208
    ListenerSlot20 m_slot17;  // +0x228
    ListenerSlot20 m_slot18;  // +0x248
    ListenerSlot20 m_slot19;  // +0x268
    ListenerSlot20 m_slot20;  // +0x288
    ListenerSlot20 m_slot21;  // +0x2a8
    ListenerSlot20 m_slot22;  // +0x2c8
    ListenerSlot20 m_slot23;  // +0x2e8
    ListenerSlot20 m_slot24;  // +0x308
    ListenerSlot20 m_slot25;  // +0x328
    ListenerSlot20 m_slot26;  // +0x348
    ListenerSlot20 m_slot27;  // +0x368
    ListenerSlot20 m_slot28;  // +0x388
    ListenerSlot20 m_slot29;  // +0x3a8
    ListenerSlot20 m_slot30;  // +0x3c8
    ListenerSlot20 m_slot31;  // +0x3e8
    ListenerSlot20 m_slot32;  // +0x408
    ListenerSlot20 m_slot33;  // +0x428
    ListenerSlot20 m_slot34;  // +0x448
    ListenerSlot20 m_slot35;  // +0x468
    ListenerSlot20 m_slot36;  // +0x488
    ListenerSlot20 m_slot37;  // +0x4a8
    ListenerSlot20 m_slot38;  // +0x4c8
    ListenerSlot20 m_slot39;  // +0x4e8
    ListenerSlot20 m_slot40;  // +0x508
    ListenerSlot20 m_slot41;  // +0x528
    ListenerSlot20 m_slot42;  // +0x548
    ListenerSlot20 m_slot43;  // +0x568
    ListenerSlot20 m_slot44;  // +0x588
    ListenerSlot20 m_slot45;  // +0x5a8
    ListenerSlot20 m_slot46;  // +0x5c8
    ListenerSlot20 m_slot47;  // +0x5e8
    ListenerSlot20 m_slot48;  // +0x608
    ListenerSlot20 m_slot49;  // +0x628
};

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG
