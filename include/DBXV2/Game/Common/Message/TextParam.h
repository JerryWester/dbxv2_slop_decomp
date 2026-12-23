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
    TextParam();
    virtual ~TextParam();
    // Marks only the groups that differ as changed. The rows of the subtitles
    // are moved with it (deque::erase, 0x140690a40), so it is the assignment.
    TextParam& operator=(const TextParam& other);  // 0x1402ca6a0

    // Declarations only; the linker folded these getters with those of other classes.
    float GetFloat08() const;  // 0x14017aa80
    float GetFloat0c() const;  // 0x14017aa90
    float GetWidth() const;    // 0x14017aad0
    float GetHeight() const;   // 0x1402cc1c0
    float GetFloat18() const;  // 0x1402cc3b0
    float GetFloat1c() const;  // 0x14017c470
    void SetFloat08(float value);
    void SetFloat0c(float value);
    void SetWidth(float value);
    void SetHeight(float value);
    void SetFloat18(float value);
    void SetFloat1c(float value);
    void SetFloat20(float value);
    void SetFloat24(float value);
    unsigned int GetWord28() const;  // 0x140046ee0, folded getter
    unsigned int GetWord2c() const;  // 0x1402a4550, folded getter
    void SetWord28(unsigned int value);
    void SetWord2c(unsigned int value);
    void SetWord30(unsigned int value);
    void SetPackedColor(unsigned int value);
    void SetWord38(unsigned int value);

    // Independent floating-point setters identify this pair, not a pointer.
    float m_unknown08;
    float m_unknown0c;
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
    float m_unknown3c;
    // Inferred: 0xff marks all parameter groups changed.
    unsigned int m_changeMask40;
    // Four bytes of tail padding: copies of the class leave them out.
};

static_assert(sizeof(TextParam) == 0x48, "TextDraw member +8 ends at +0x50");
static_assert(offsetof(TextParam, m_unknown0c) == 0x0c, "second float setter");
static_assert(offsetof(TextParam, m_color34) == 0x34, "packed value offset");
static_assert(offsetof(TextParam, m_unknown3c) == 0x3c, "copied float offset");
static_assert(offsetof(TextParam, m_changeMask40) == 0x40, "setter change mask");

}}}}  // namespace XG::Game::Common::Message
