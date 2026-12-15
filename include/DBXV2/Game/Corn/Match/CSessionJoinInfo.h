#pragma once
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Corn { namespace Match {

// Three-slot interface recovered from both RTTI tables. Method names describe
// the observed ABI; the original API and base/derived field ownership are unknown.
class SessionJoinInfo {
public:
    virtual ~SessionJoinInfo();
    virtual void Release() = 0;
    virtual const void* GetValue08() = 0;
};

class CSessionJoinInfo : public SessionJoinInfo {
public:
    CSessionJoinInfo();
    CSessionJoinInfo& operator=(const CSessionJoinInfo& other);
    void Release() override;                  // shared external fold 0x140326100
    const void* GetValue08() override;         // shared external fold 0x140098f00

    // External contracts observed in the searched-session factory only.
    void Func75B640(const void* value);
    void SetKind(unsigned int value);  // existing +0x20 setter fold 0x140043410

    static CSessionJoinInfo* CreateFromPayload(const void* payload);
    static CSessionJoinInfo* CreateFromValues(void* value08, unsigned int value10);

private:
    CSessionJoinInfo(void* value08, unsigned int value10);
    void* m_value08;
    unsigned int m_value10;
    unsigned int m_value14;
    unsigned __int64 m_value18;
    unsigned int m_kind20;
    unsigned char m_payload24[0xcc];
};

static_assert(sizeof(CSessionJoinInfo) == 0xf0, "observed factory allocation extent");

}}}}
