#pragma once
#include "Eva/EmSprite.h"
#include "XG/Math.h"
#include <cstddef>

namespace XG { namespace Game { namespace Common { namespace Message {

// TextDraw's parameter member begins at +8 and ends before its +0x50 handle
// fields. Array entries compose this 0x48-byte polymorphic parameter prefix;
// their bookkeeping is outside this class. Remaining field names/API are opaque.
class TextParam {
public:
    TextParam()
        : m_unknown08(nullptr), m_width10(1280.0f), m_height14(720.0f),
          m_unknown18(0.0f), m_unknown1c(1.0f), m_unknown20(1.0f),
          m_unknown24(1.0f), m_unknown28(1), m_unknown2c(0), m_unknown30(0),
          m_color34(0u), m_unknown38(1), m_unknown3c(0), m_unknown40(0xff) {}
    virtual ~TextParam() {}

    void* m_unknown08;
    float m_width10;
    float m_height14;
    float m_unknown18;
    float m_unknown1c;
    float m_unknown20;
    float m_unknown24;
    unsigned int m_unknown28;
    unsigned int m_unknown2c;
    unsigned int m_unknown30;
    Eva::EmColor32 m_color34;
    unsigned int m_unknown38;
    unsigned int m_unknown3c;
    unsigned int m_unknown40;
    unsigned int m_unknown44;
};

static_assert(sizeof(TextParam) == 0x48, "TextDraw member +8 ends at +0x50");
static_assert(offsetof(TextParam, m_color34) == 0x34, "packed value offset");

}}}}  // namespace XG::Game::Common::Message
