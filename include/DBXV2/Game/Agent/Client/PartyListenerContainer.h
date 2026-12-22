#pragma once
#include "Game/Agent/Client/InformationListenerContainer.h"

namespace XG {
namespace Game {
namespace Agent {
namespace Client {

// Each container forwards slot k of its interface to one list of registered
// callbacks. The argument types show only the width that is passed on.

// GUESS: slot names. Interface vtable 0x14109b018, container vtable 0x1410eafe8.
class IChatListener {
public:
    virtual void vf00(const void* arg1, int arg2, int arg3, const void* arg4) = 0;
    virtual void vf01(const void* arg1, int arg2, int arg3) = 0;
    virtual void vf02(int arg1, const void* arg2) = 0;
    virtual void vf03(int arg) = 0;
    virtual ~IChatListener() {}
};

class ChatListenerContainer : public IChatListener {
public:
    ChatListenerContainer();
    virtual ~ChatListenerContainer();
    void vf00(const void* arg1, int arg2, int arg3, const void* arg4) override;
    void vf01(const void* arg1, int arg2, int arg3) override;
    void vf02(int arg1, const void* arg2) override;
    void vf03(int arg) override;

private:
    ListenerSlot20 m_slot00;  // +0x008
    ListenerSlot20 m_slot01;  // +0x028
    ListenerSlot20 m_slot02;  // +0x048
    ListenerSlot20 m_slot03;  // +0x068
};

// GUESS: slot names. Interface vtable 0x14109b900, container vtable 0x1410eb0c8.
class IMatchingListener {
public:
    virtual void vf00() = 0;
    virtual void vf01(int arg) = 0;
    virtual void vf02(int arg1, const void* arg2) = 0;
    virtual void vf03(int arg1, const void* arg2) = 0;
    virtual void vf04() = 0;
    virtual void vf05(const void* arg) = 0;
    virtual void vf06(const void* arg) = 0;
    virtual ~IMatchingListener() {}
};

class MatchingListenerContainer : public IMatchingListener {
public:
    MatchingListenerContainer();
    virtual ~MatchingListenerContainer();
    void vf00() override;
    void vf01(int arg) override;
    void vf02(int arg1, const void* arg2) override;
    void vf03(int arg1, const void* arg2) override;
    void vf04() override;
    void vf05(const void* arg) override;
    void vf06(const void* arg) override;

private:
    ListenerSlot20 m_slot00;  // +0x008
    ListenerSlot20 m_slot01;  // +0x028
    ListenerSlot20 m_slot02;  // +0x048
    ListenerSlot20 m_slot03;  // +0x068
    ListenerSlot20 m_slot04;  // +0x088
    ListenerSlot20 m_slot05;  // +0x0a8
    ListenerSlot20 m_slot06;  // +0x0c8
};

// GUESS: slot names. Interface vtable 0x14109c1c0, container vtable 0x1410eb018.
class IPartyListener {
public:
    virtual void vf00(int arg) = 0;
    virtual void vf01(int arg) = 0;
    virtual void vf02(const void* arg1, const void* arg2) = 0;
    virtual void vf03() = 0;
    virtual void vf04(int arg) = 0;
    virtual void vf05(const void* arg) = 0;
    virtual void vf06(const void* arg) = 0;
    virtual void vf07(const void* arg) = 0;
    virtual void vf08(const void* arg1, int arg2) = 0;
    virtual void vf09(int arg) = 0;
    virtual void vf10(const void* arg1, int arg2) = 0;
    virtual void vf11(const void* arg) = 0;
    virtual void vf12() = 0;
    virtual void vf13(const void* arg) = 0;
    virtual void vf14(int arg1, unsigned short arg2) = 0;
    virtual void vf15(int arg) = 0;
    virtual void vf16(const void* arg) = 0;
    virtual void vf17(const void* arg) = 0;
    virtual void vf18(const void* arg1, const void* arg2) = 0;
    virtual void vf19(const void* arg1, int arg2) = 0;
    virtual ~IPartyListener() {}
};

class PartyListenerContainer : public IPartyListener {
public:
    PartyListenerContainer();
    virtual ~PartyListenerContainer();
    void vf00(int arg) override;
    void vf01(int arg) override;
    void vf02(const void* arg1, const void* arg2) override;
    void vf03() override;
    void vf04(int arg) override;
    void vf05(const void* arg) override;
    void vf06(const void* arg) override;
    void vf07(const void* arg) override;
    void vf08(const void* arg1, int arg2) override;
    void vf09(int arg) override;
    void vf10(const void* arg1, int arg2) override;
    void vf11(const void* arg) override;
    void vf12() override;
    void vf13(const void* arg) override;
    void vf14(int arg1, unsigned short arg2) override;
    void vf15(int arg) override;
    void vf16(const void* arg) override;
    void vf17(const void* arg) override;
    void vf18(const void* arg1, const void* arg2) override;
    void vf19(const void* arg1, int arg2) override;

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
};

// GUESS: slot names. Interface vtable 0x14109c490, container vtable 0x1410eaf48.
class IPlayerListener {
public:
    virtual void vf00(const void* arg) = 0;
    virtual void vf01(const void* arg) = 0;
    virtual void vf02(const void* arg1, const void* arg2) = 0;
    virtual void vf03(const void* arg1, const void* arg2) = 0;
    virtual void vf04(const void* arg1, bool arg2) = 0;
    virtual void vf05(int arg1, const void* arg2) = 0;
    virtual void vf06(int arg) = 0;
    virtual void vf07() = 0;
    virtual void vf08(const void* arg) = 0;
    virtual void vf09() = 0;
    virtual ~IPlayerListener() {}
};

class PlayerListenerContainer : public IPlayerListener {
public:
    PlayerListenerContainer();
    virtual ~PlayerListenerContainer();
    void vf00(const void* arg) override;
    void vf01(const void* arg) override;
    void vf02(const void* arg1, const void* arg2) override;
    void vf03(const void* arg1, const void* arg2) override;
    void vf04(const void* arg1, bool arg2) override;
    void vf05(int arg1, const void* arg2) override;
    void vf06(int arg) override;
    void vf07() override;
    void vf08(const void* arg) override;
    void vf09() override;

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
};

// GUESS: slot names. Interface vtable 0x14109c5a8, container vtable 0x1410eafa8.
class IPresentListener {
public:
    virtual void vf00() = 0;
    virtual void vf01(unsigned short arg1, unsigned short arg2) = 0;
    virtual void vf02(const void* arg1, int arg2) = 0;
    virtual void vf03(int arg1, const void* arg2) = 0;
    virtual void vf04(int arg1, const void* arg2, const void* arg3) = 0;
    virtual void vf05(int arg1, const void* arg2, const void* arg3) = 0;
    virtual ~IPresentListener() {}
};

class PresentListenerContainer : public IPresentListener {
public:
    PresentListenerContainer();
    virtual ~PresentListenerContainer();
    void vf00() override;
    void vf01(unsigned short arg1, unsigned short arg2) override;
    void vf02(const void* arg1, int arg2) override;
    void vf03(int arg1, const void* arg2) override;
    void vf04(int arg1, const void* arg2, const void* arg3) override;
    void vf05(int arg1, const void* arg2, const void* arg3) override;

private:
    ListenerSlot20 m_slot00;  // +0x008
    ListenerSlot20 m_slot01;  // +0x028
    ListenerSlot20 m_slot02;  // +0x048
    ListenerSlot20 m_slot03;  // +0x068
    ListenerSlot20 m_slot04;  // +0x088
    ListenerSlot20 m_slot05;  // +0x0a8
};

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG
