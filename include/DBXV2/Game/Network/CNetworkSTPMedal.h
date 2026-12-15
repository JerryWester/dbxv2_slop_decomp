#pragma once
#include "XG/Heap.h"
#include "Game/Agent/Client/InformationListenerContainer.h"
#include <string>
#include <locale>
#include <codecvt>

namespace XG { namespace Game { namespace Network {

// Uncalled slot declarations preserve observed order; original signatures
// and medal APIs remain unrecovered. No result/reward handlers are implemented.
class NetworkSTPMedal {
public:
    virtual ~NetworkSTPMedal() {}
    virtual void UncalledPrimary01() = 0;
    virtual int UncalledPrimary02();
    virtual void UncalledPrimary03();
    virtual void UncalledPrimary04() = 0;
    virtual void UncalledPrimary05() = 0;
    virtual int UncalledPrimary06();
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
};

// Minimum three-word caller ABI views, not original container/element types.
struct StpSequence78A120 {
    StpSequence78A120() : m_word00(0), m_word08(0), m_word10(0) {}
    ~StpSequence78A120() { Release(); }
    void Release();
    unsigned __int64 m_word00, m_word08, m_word10;
};
struct StpSequence390DA0 {
    StpSequence390DA0() : m_word00(0), m_word08(0), m_word10(0) {}
    ~StpSequence390DA0() { Release(); }
    void Release();
    unsigned __int64 m_word00, m_word08, m_word10;
};

// Minimum containing-object boundaries established by this constructor's
// cleanup receivers. Original nominal types and ownership remain unrecovered.
struct StpComposite30 {
    unsigned __int64 m_word00;
    StpSequence78A120 m_sequence08;
    unsigned __int64 m_word20, m_word28, m_word30;
};
struct StpComposite68 {
    unsigned __int64 m_word00, m_word08;
    StpSequence390DA0 m_sequence10;
};
struct StpTextPair {
    StpTextPair() : m_narrow(""), m_wide(L"") {}
    std::string m_narrow;
    std::wstring m_wide;
};

// Use the actual toolset SDK type; no std/CRT routine is reproduced.
typedef std::wstring_convert<std::codecvt_utf8<wchar_t> > StpUtf8Converter;

class CNetworkSTPMedal : public NetworkSTPMedal,
    private Agent::Client::IInformationListener {
public:
    CNetworkSTPMedal();
    ~CNetworkSTPMedal() override;
    void UncalledPrimary01() override;
    int UncalledPrimary02() override;
    void UncalledPrimary03() override;
    void UncalledPrimary04() override;
    void UncalledPrimary05() override;
    int UncalledPrimary06() override;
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
    virtual void UncalledPrimary29();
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
    unsigned __int64 m_word18, m_word20;
    unsigned int m_word28, m_opaque2c;
    StpComposite30 m_composite30;
    StpComposite68 m_composite68;
    StpTextPair m_texts90;
    unsigned __int64 m_wordd0, m_wordd8, m_worde0, m_worde8, m_wordf0;
    unsigned int m_statef8, m_opaquefc;
    StpUtf8Converter m_converter100;
};

static_assert(sizeof(StpSequence78A120) == 0x18, "minimum zero-span ABI");
static_assert(sizeof(StpSequence390DA0) == 0x18, "minimum zero-span ABI");
static_assert(sizeof(StpComposite30) == 0x38, "minimum containing span");
static_assert(sizeof(StpComposite68) == 0x28, "minimum containing span");
static_assert(sizeof(StpTextPair) == 0x40, "narrow/wide text span");
static_assert(sizeof(StpUtf8Converter) == 0x78, "SDK converter working size");
static_assert(sizeof(CNetworkSTPMedal) == 0x178,
              "minimum caller view; original allocation extent unrecovered");

}}}
