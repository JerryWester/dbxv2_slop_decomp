#include "Game/Battle/GBBMsObjectBreakObject.h"
#include <cstring>

namespace XG { namespace Game { namespace Battle {

// Caller-only declarations: explicit receiver and full-width result test.
// Conservative C++ linkage retains the observed caller EH protection.
// Original provider signatures and behavior remain unknown.
void sub_1401a9060(GBBMsObjectBreakObject* self);
void* sub_1401a8f50(GBBMsObjectBreakObject* self);
void sub_1401a8db0(GBBMsObjectBreakObject* self);
void sub_1401a8d40(GBBMsObjectBreakObject* self);
extern "C" unsigned __int64 dat_1415827e8;

GBBMsObjectBreakObject::GBBMsObjectBreakObject(void* context)
    : m_context30(context), m_byte38(-1), m_word40(0),
      m_word68(-1), m_word6c(0), m_word70(0), m_word74(-1),
      m_word90(5), m_word98(0), m_worda0(0), m_worda8(0),
      m_wordb0(0), m_wordb8(0) {
    std::memset(m_opaque48, 0, sizeof(m_opaque48));
    m_vector10 = Eva::EmMathConst::vW;
    m_vector20 = Eva::EmMathConst::vW;
}

inline GBBMsObjectBreakObject::~GBBMsObjectBreakObject() {
    sub_1401a9060(this);
    if (dat_1415827e8 && sub_1401a8f50(this)) {
        sub_1401a8db0(this);
        sub_1401a8d40(this);
    }
    sub_1401a8db0(this);
    sub_1401a8d40(this);
}

}}}
