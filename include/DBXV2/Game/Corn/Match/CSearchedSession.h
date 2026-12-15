#pragma once
#include "Game/Corn/Match/SessionCreateInfo.h"
#include "Game/Corn/Match/CSessionJoinInfo.h"

namespace XG { namespace Game { namespace Corn { namespace Match {

// Unknown shared-slot signatures remain bounded declaration-only placeholders.
// Named methods below describe the observed member/call ABI, not original names.
class SearchedSession {
public:
    virtual ~SearchedSession();
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void SetInfo(const SessionCreateInfo& info) = 0;
    virtual SessionCreateInfo* GetInfo() = 0;
    virtual CSessionJoinInfo* CreateJoinInfo() = 0;
    virtual void* vf08() = 0;
};

class CSearchedSession : public SearchedSession {
public:
    CSearchedSession();
    ~CSearchedSession() override;
    void vf01() override;   // external shared fold 0x14004b9b0
    void vf02() override;   // external shared fold 0x140494870
    void vf03() override;   // external shared fold 0x1402ecdc0
    void vf04() override;   // external shared fold 0x14075a240
    void SetInfo(const SessionCreateInfo& info) override;
    SessionCreateInfo* GetInfo() override;
    CSessionJoinInfo* CreateJoinInfo() override;
    void* vf08() override;   // external shared fold 0x14063d0b0

    // #1202 / C-0084: external declarations from observed caller ABI only.
    // Original names, pointee schema and nominal parameter/reference types
    // remain unrecovered; these declarations add no provider implementation.
    unsigned __int64* Func75A230();
    void Func75A280(const void* value);
    void Func75A270(unsigned int value);
    void Func75A260(unsigned int value);
    void Func75A330(const void* value);
    void Func75A2B0(const void* value);

private:
    unsigned char m_data08[0x81];
    unsigned int m_words8c[3];
    unsigned __int64 m_value98;
    SessionCreateInfo m_infoA0;
    unsigned char m_dataE8[0x92];
};

static_assert(sizeof(CSearchedSession) == 0x180, "native array-destruction stride");

}}}}
