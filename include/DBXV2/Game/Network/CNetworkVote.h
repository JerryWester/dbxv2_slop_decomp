#pragma once
#include "XG/Heap.h"
#include "Game/Agent/Client/InformationListenerContainer.h"

namespace XG { namespace Game { namespace Network {

// Uncalled, declaration-only placeholders for observed slot order; signatures
// are not recovered API. No code may invoke them through this declaration.
class NetworkVote {
public:
    virtual ~NetworkVote() {}
    virtual void UncalledPrimary01() = 0;
    virtual void UncalledPrimary02();
    virtual void UncalledPrimary03() = 0;
    virtual void UncalledPrimary04() = 0;
    virtual void UncalledPrimary05();
    virtual void UncalledPrimary06() = 0;
    virtual void UncalledPrimary07() = 0;
    virtual void UncalledPrimary08() = 0;
    virtual void UncalledPrimary09() = 0;
    virtual void UncalledPrimary10() = 0;
    virtual void UncalledPrimary11() = 0;
    virtual void UncalledPrimary12() = 0;
    virtual void UncalledPrimary13() = 0;
    virtual void UncalledPrimary14() = 0;
    virtual void UncalledPrimary15() = 0;
    virtual void UncalledPrimary16() = 0;
    virtual void UncalledPrimary17() = 0;
    virtual void UncalledPrimary18() = 0;
    virtual void UncalledPrimary19() = 0;
    virtual void UncalledPrimary20() = 0;
    virtual void UncalledPrimary21() = 0;
    virtual void UncalledPrimary22() = 0;
};

// Opaque 24-byte owned storage. Three zero-initialized words and an external
// cleanup/initialization boundary are established by the claimed lifetime
// callers; nominal type, element type and provider implementation are unknown.
struct NetworkVoteStorage24 {
    NetworkVoteStorage24() : m_word00(0), m_word08(0), m_word10(0) {}
    ~NetworkVoteStorage24();
    void Initialize();
    unsigned __int64 m_word00;
    unsigned __int64 m_word08;
    unsigned __int64 m_word10;
};

class CNetworkVote : public NetworkVote,
                     private Agent::Client::IInformationListener {
public:
    CNetworkVote();  // defined inline in the TU; no separate native root claimed
    ~CNetworkVote() override;  // likewise inlined in the owned deleting wrapper
    static void Create();  // guessed name: singleton replace/allocate/register
    void UncalledPrimary01() override;
    void UncalledPrimary02() override;
    void UncalledPrimary03() override;
    void UncalledPrimary04() override;
    void UncalledPrimary05() override;
    void UncalledPrimary06() override;
    void UncalledPrimary07() override;
    void UncalledPrimary08() override;
    void UncalledPrimary09() override;
    void UncalledPrimary10() override;
    void UncalledPrimary11() override;
    void UncalledPrimary12() override;
    void UncalledPrimary13() override;
    void UncalledPrimary14() override;
    void UncalledPrimary15() override;
    void UncalledPrimary16() override;
    void UncalledPrimary17() override;
    void UncalledPrimary18() override;
    void UncalledPrimary19() override;
    void UncalledPrimary20() override;
    void UncalledPrimary21() override;
    void UncalledPrimary22() override;
    virtual void UncalledPrimary23();

private:
    // Existing shared listener contract, reused without editing its owner.
    void vf00(const void* arg) override;
    void vf01(const void* arg) override;
    void vf02(const void* arg) override;
    void vf03(const void* arg) override;
    void vf04(const void* arg) override;
    void vf05(const void* arg) override;
    void vf06(const void* arg) override;
    void vf07(const void* arg) override;
    void vf08(const void* arg) override;
    void vf09(const std::string& text) override;
    void vf10(const void* arg) override;
    void vf11(const void* arg) override;
    void vf12(const void* arg) override;
    void vf13(const void* arg) override;
    void vf14(const void* arg) override;
    void vf15(const void* arg) override;
    void vf16(const void* arg) override;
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

    unsigned int m_state10;
    unsigned int m_opaque14;
    NetworkVoteStorage24 m_storage18;
    NetworkVoteStorage24 m_storage30;
    unsigned __int64 m_opaque48;
    unsigned __int64 m_opaque50;
    unsigned __int64 m_opaque58;
    unsigned __int64 m_opaque60;
    unsigned int m_state68;
};
static_assert(sizeof(NetworkVote) == 8, "observed primary prefix");
static_assert(sizeof(NetworkVoteStorage24) == 0x18, "observed storage extent");
static_assert(sizeof(CNetworkVote) == 0x70, "observed allocation size");

}}}
