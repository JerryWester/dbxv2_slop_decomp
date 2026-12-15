#pragma once
#include "XG/Heap.h"
#include "Game/Agent/Client/ILoginListener.h"
#include <string>

namespace XG { namespace Game { namespace Network {

// Uncalled declaration-only slot placeholders. Original API is unrecovered.
class NetworkBNIDLink {
public:
    virtual ~NetworkBNIDLink() {}
    virtual void UncalledPrimary01() = 0;
    virtual void UncalledPrimary02() = 0;
    virtual void UncalledPrimary03() = 0;
    virtual void UncalledPrimary04() = 0;
    virtual void UncalledPrimary05() = 0;
    virtual void UncalledPrimary06() = 0;
    virtual void UncalledPrimary07() = 0;
    virtual void UncalledPrimary08() = 0;
    virtual void UncalledPrimary09() = 0;
    virtual void UncalledPrimary10() = 0;
    virtual void UncalledPrimary11() = 0;
    virtual void UncalledPrimary12() = 0;
};

// Caller-proven component ABI only: external initialization at native600ba0,
// then narrow/wide cleanup at component+8/+28. Prefix semantics and original
// nominal type are unknown. Real SDK strings reuse established cleanup types.
struct BNIDLinkData72 {
    BNIDLinkData72();  // external lifetime boundary, body remains unread
    unsigned __int64 m_opaque00;
    std::string m_narrow08;
    std::wstring m_wide28;
};

class CNetworkBNIDLink : public NetworkBNIDLink,
                         public Agent::Client::ILoginListener {
public:
    CNetworkBNIDLink();
    ~CNetworkBNIDLink() override;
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

    // Uncalled listener declarations; handshake bodies stay external.
    void UncalledLogin00() override;
    void UncalledLogin01() override;
    void UncalledLogin02() override;
    void UncalledLogin03() override;
    void UncalledLogin04() override;
    void UncalledLogin05() override;
    void UncalledLogin06() override;
    void UncalledLogin08() override;
    void UncalledLogin09() override;
    void UncalledLogin10() override;
    void UncalledLogin11() override;
    void UncalledLogin12() override;
    void UncalledLogin13() override;
    void UncalledLogin14() override;

private:
    unsigned int m_state10;
    unsigned int m_opaque14;
    unsigned __int64 m_opaque18;
    unsigned __int64 m_opaque20;
    unsigned int m_opaque28;
    BNIDLinkData72 m_data30;
};
static_assert(sizeof(BNIDLinkData72) == 0x48, "observed component extent");
static_assert(sizeof(CNetworkBNIDLink) == 0x78, "observed allocation size");

}}}
