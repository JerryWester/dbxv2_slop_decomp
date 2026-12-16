#include "Game/Battle/GBBMsPointRallyObject.h"

namespace XG { namespace Game { namespace Battle {

GBBMsPointRallyObject::GBBMsPointRallyObject(void* context)
    : m_context30(context),
      m_word58(-1), m_byte5a(-1), m_word5c(0), m_word60(-1),
      m_word64(0), m_word68(-1), m_byte6c(-1), m_word70(0),
      m_owned78(nullptr) {
    m_opaque38[0] = 0;
    m_opaque38[1] = 0;
    m_opaque38[2] = 0;
    m_opaque38[3] = 0;
}

inline GBBMsPointRallyObject::~GBBMsPointRallyObject() {
    if (m_owned78) {
        delete m_owned78;
        m_owned78 = nullptr;
    }
}

}}}
