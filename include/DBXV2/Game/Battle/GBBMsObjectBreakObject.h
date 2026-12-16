#pragma once
#include "Game/Battle/GBBMsObject.h"
#include <vector>

namespace XG { namespace Game { namespace Battle {

// Minimum lifetime view. The vector's element type is unrecovered; a byte
// vector represents only the observed three-pointer/trivial-element cleanup
// ABI. No element values or provider layouts are accessed here.
class GBBMsObjectBreakObject : public GBBMsObject {
public:
    explicit GBBMsObjectBreakObject(void* context);
    ~GBBMsObjectBreakObject() override;
private:
    void* m_context30;
    signed char m_byte38;
    unsigned char m_padding39[7];
    unsigned __int64 m_word40;
    unsigned __int64 m_opaque48[4];
    short m_word68;
    unsigned char m_padding6a[2];
    unsigned int m_word6c;
    unsigned int m_word70;
    int m_word74;
    std::vector<unsigned char> m_bytes78;
    unsigned __int64 m_word90;
    unsigned __int64 m_word98;
    unsigned int m_worda0;
    unsigned int m_paddinga4;
    unsigned __int64 m_worda8;
    unsigned __int64 m_wordb0;
    unsigned int m_wordb8;
};

static_assert(sizeof(std::vector<unsigned char>) == 0x18, "observed container ABI view");
static_assert(sizeof(GBBMsObjectBreakObject) == 0xc0, "minimum observed lifetime view");

}}}
