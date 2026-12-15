#pragma once
#include "ao/CProcBase.h"

namespace XG { namespace Game { namespace Network {
// Uncalled declaration-only placeholders encode observed slot order.
// Their signatures/names are not recovered score/rank API.
class TtlRankManager {
public:
    virtual void UncalledPrimary00() = 0;
    virtual void Cleanup() = 0;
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
    virtual ~TtlRankManager() {}
};
class CTtlRankManager : public TtlRankManager, public ao::CProc<CTtlRankManager> {
public:
    CTtlRankManager();
    ~CTtlRankManager() override;
    static void Create();  // guessed singleton replace/allocate name
    void UncalledPrimary00() override;
    void Cleanup() override;  // C109/C115 shared779b10: external, no body/owner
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
    virtual void UncalledExtra14();
    virtual void UncalledExtra15();
private:
    // Opaque byte ABI only; original data schema/ownership is unrecovered.
    unsigned char m_opaque68[0x20];
    unsigned char m_zeroed88[0xb8];
    unsigned char m_opaque140[8];
};
static_assert(sizeof(CTtlRankManager) == 0x148, "observed allocation extent");
}}}
