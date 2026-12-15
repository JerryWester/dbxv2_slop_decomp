#pragma once
#include "XG/Heap.h"
#include "Game/Agent/Client/InformationListenerContainer.h"
#include "Game/Agent/Client/NonRealTimeObserver.h"

namespace XG { namespace Game { namespace Network {
// Uncalled declaration-only placeholders for observed slot order. Original
// names/signatures and event/result APIs are not recovered by this view.
class NetworkUniverseArtsFestival {
public:
    virtual ~NetworkUniverseArtsFestival() {}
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
    virtual void UncalledPrimary23() = 0;
    virtual void UncalledPrimary24() = 0;
    virtual void UncalledPrimary25() = 0;
    virtual void UncalledPrimary26() = 0;
    virtual void UncalledPrimary27() = 0;
    virtual void UncalledPrimary28() = 0;
    virtual void UncalledPrimary29() = 0;
    virtual void UncalledPrimary30() = 0;
    virtual void UncalledPrimary31() = 0;
    virtual void UncalledPrimary32() = 0;
    virtual void UncalledPrimary33() = 0;
    virtual void UncalledPrimary34() = 0;
    virtual void UncalledPrimary35() = 0;
    virtual void UncalledPrimary36() = 0;
    virtual void UncalledPrimary37() = 0;
    virtual void UncalledPrimary38() = 0;
    virtual void UncalledPrimary39() = 0;
    virtual void UncalledPrimary40() = 0;
    virtual void UncalledPrimary41() = 0;
    virtual void UncalledPrimary42() = 0;
    virtual void UncalledPrimary43() = 0;
    virtual void UncalledPrimary44() = 0;
    virtual void UncalledPrimary45() = 0;
    virtual void UncalledPrimary46() = 0;
    virtual void UncalledPrimary47() = 0;
    virtual void UncalledPrimary48() = 0;
    virtual void UncalledPrimary49() = 0;
    virtual void UncalledPrimary50() = 0;
    virtual void UncalledPrimary51() = 0;
    virtual void UncalledPrimary52() = 0;
    virtual void UncalledPrimary53() = 0;
    virtual void UncalledPrimary54() = 0;
};

// Caller ABI views only: raw zero spans and external cleanup boundaries.
// The existing NRT opaque views with different extents are not reused here.
// Original nominal/element types and ownership semantics remain unknown.
struct FestivalSequence577F0 {
    FestivalSequence577F0() : m_word00(0), m_word08(0), m_word10(0) {}
    ~FestivalSequence577F0() { Release(); }
    void Release();
    unsigned __int64 m_word00, m_word08, m_word10;
};
struct FestivalSequence51B140 {
    FestivalSequence51B140() : m_word00(0), m_word08(0), m_word10(0) {}
    ~FestivalSequence51B140() { Release(); }
    void Release();
    unsigned __int64 m_word00, m_word08, m_word10;
};
struct FestivalSequence390DA0 {
    FestivalSequence390DA0() : m_word00(0), m_word08(0), m_word10(0) {}
    ~FestivalSequence390DA0() { Release(); }
    void Release();
    unsigned __int64 m_word00, m_word08, m_word10;
};
struct FestivalSequence790260 {
    FestivalSequence790260() : m_word00(0), m_word08(0), m_word10(0) {}
    ~FestivalSequence790260() { Release(); }
    void Release();
    unsigned __int64 m_word00, m_word08, m_word10;
};
struct FestivalComponent60 {
    FestivalComponent60();  // external3a8550; implementation is unread
    unsigned __int64 m_opaque00[6];
    FestivalSequence577F0 m_sequence30;
    FestivalSequence51B140 m_sequence48;
};
// C128 owned action4 proves a containing boundary at owner+e8. Existing
// NRT child ABI is reused unchanged; prefix/tail and nominal type are opaque.
// No shared/external71baa0 constructor is called or defined by this view.
struct FestivalComponent38 {
    FestivalComponent38() : m_child08() {}
    unsigned __int64 m_opaque00;
    Agent::Client::NrtSub577F0 m_child08;
    unsigned char m_opaque20[0x18];
};
struct FestivalPrefix38 {
    FestivalPrefix38()
        : m_word00(0), m_word08(0), m_word10(0), m_word18(0),
          m_word1c(0xffffffff), m_word20(0), m_word28(0),
          m_word30(0xffffffff) {}
    ~FestivalPrefix38() { Release(); }
    void Release();  // external51ccb0
    unsigned __int64 m_word00, m_word08, m_word10;
    unsigned int m_word18, m_word1c;
    unsigned __int64 m_word20, m_word28;
    unsigned int m_word30, m_opaque34;
};

// C129/C130 receiver discovery proves a containing lifetime boundary at
// owner+180. This is a minimum working view, not an original nominal type.
struct FestivalState38 {
    FestivalState38() {
        m_state00 = 0;
        m_sequence08.m_word08 = m_sequence08.m_word00;
        m_word20 = 0;
        m_word28 = 0;
        m_word30 = 0;
    }
    unsigned int m_state00, m_opaque04;
    FestivalSequence390DA0 m_sequence08;
    unsigned __int64 m_word20, m_word28;
    unsigned int m_word30, m_opaque34;
};
// Another caller-proven containing boundary at owner+1c0; prefix semantics
// and original type/extent remain unrecovered. Cleanup is child+8 only in G.
struct FestivalComponent20 {
    unsigned __int64 m_opaque00;
    FestivalSequence790260 m_sequence08;
};

class CNetworkUniverseArtsFestival : public NetworkUniverseArtsFestival,
    private Agent::Client::IInformationListener {
public:
    CNetworkUniverseArtsFestival();
    ~CNetworkUniverseArtsFestival() override;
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
    void UncalledPrimary23() override;
    void UncalledPrimary24() override;
    void UncalledPrimary25() override;
    void UncalledPrimary26() override;
    void UncalledPrimary27() override;
    void UncalledPrimary28() override;
    void UncalledPrimary29() override;
    void UncalledPrimary30() override;
    void UncalledPrimary31() override;
    void UncalledPrimary32() override;
    void UncalledPrimary33() override;
    void UncalledPrimary34() override;
    void UncalledPrimary35() override;
    void UncalledPrimary36() override;
    void UncalledPrimary37() override;
    void UncalledPrimary38() override;
    void UncalledPrimary39() override;
    void UncalledPrimary40() override;
    void UncalledPrimary41() override;
    void UncalledPrimary42() override;
    void UncalledPrimary43() override;
    void UncalledPrimary44() override;
    void UncalledPrimary45() override;
    void UncalledPrimary46() override;
    void UncalledPrimary47() override;
    void UncalledPrimary48() override;
    void UncalledPrimary49() override;
    void UncalledPrimary50() override;
    void UncalledPrimary51() override;
    void UncalledPrimary52() override;
    void UncalledPrimary53() override;
    void UncalledPrimary54() override;
    virtual void UncalledPrimary55();
private:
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
    unsigned int m_state10, m_opaque14;
    FestivalComponent60 m_component18;
    unsigned __int64 m_word78;
    FestivalComponent60 m_component80;
    unsigned __int64 m_worde0;
    FestivalComponent38 m_componente8;
    unsigned int m_state120, m_opaque124;
    FestivalSequence390DA0 m_sequence128;
    unsigned __int64 m_word140;
    FestivalPrefix38 m_prefix148;
    FestivalState38 m_component180;
    unsigned __int64 m_word1b8;
    FestivalComponent20 m_component1c0;
    unsigned int m_state1e0, m_opaque1e4;
    Agent::Client::NrtVec6CE580 m_sequence1e8;
    unsigned int m_state200, m_opaque204;
    Agent::Client::NrtVec6CE720 m_sequence208;
    unsigned int m_state220, m_opaque224;
    FestivalPrefix38 m_prefix228;
    unsigned int m_state260, m_opaque264;
    Agent::Client::NrtSub5EAFC0 m_component268;
    unsigned int m_state2e0, m_opaque2e4;
    Agent::Client::NrtSub5EAFC0 m_component2e8;
    unsigned __int64 m_word360;
    unsigned char m_opaque368[0x34];
    unsigned int m_word39c, m_word3a0, m_word3a4, m_state3a8;
};
static_assert(sizeof(FestivalState38) == 0x38, "minimum component180 view");
static_assert(sizeof(FestivalComponent20) == 0x20, "minimum component1c0 view");
static_assert(sizeof(FestivalComponent60) == 0x60, "caller component span");
static_assert(sizeof(FestivalComponent38) == 0x38, "owned action4 composite span");
static_assert(sizeof(FestivalPrefix38) == 0x38, "caller initialized prefix");
static_assert(sizeof(CNetworkUniverseArtsFestival) == 0x3b0,
              "minimum caller view; original allocation extent is unrecovered");
}}}
