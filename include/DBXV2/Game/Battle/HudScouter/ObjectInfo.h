#pragma once
#include <cstddef>
#include <string>
#include "Game/Battle/HudCockpit.h"

namespace XG {
namespace Game {
namespace Sprite { class Sprite; }
namespace Battle {
namespace HudScouter {

// Minimum observed ABI view. RTTI proves this public base at +0; its original
// nominal data ownership and allocation size are not recovered.
class ObjectInfoLayoutFixer {
public:
    virtual ~ObjectInfoLayoutFixer() {}
};

class ObjectInfo : public ObjectInfoLayoutFixer {
public:
    ObjectInfo();
    ~ObjectInfo() override {}

    // Uncalled, declaration-only placeholders for the observed slot order.
    // These signatures and names are not recovered behavioral API.
    virtual void vf01();
    virtual void vf02(const XG::Game::Sprite::Sprite*);
    virtual void vf03(void*, void*);
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();

    // Raw word views preserve observed initialization widths and bit patterns;
    // original types, signedness and base/member ownership remain unknown.
    unsigned __int64 m_opaque08[6];        // +0x008
    unsigned __int64 m_opaque38;           // +0x038
    unsigned __int64 m_opaque40;           // +0x040
    unsigned char m_opaque48[8];           // +0x048, untouched by this constructor
    Eva::EmVector m_vector50;              // +0x050
    Eva::EmVector m_vectors60[3];          // +0x060
    Eva::EmVector m_vector90;              // +0x090
    Eva::EmVector m_vectorA0;              // +0x0a0
    HudSub_33 m_memberB0;                  // +0x0b0, existing opaque lifetime ABI
    unsigned int m_word120;                // +0x120
    std::wstring m_text128;                // +0x128, observed empty wchar SSO layout
    unsigned int m_word148;                // +0x148
};

static_assert(offsetof(ObjectInfo, m_opaque08) == 0x08, "observed word prefix");
static_assert(offsetof(ObjectInfo, m_vector50) == 0x50, "observed vector receiver");
static_assert(offsetof(ObjectInfo, m_vectors60) == 0x60, "observed vector array");
static_assert(offsetof(ObjectInfo, m_vector90) == 0x90, "observed vector receiver");
static_assert(offsetof(ObjectInfo, m_vectorA0) == 0xa0, "observed vector receiver");
static_assert(offsetof(ObjectInfo, m_memberB0) == 0xb0, "observed external member");
static_assert(offsetof(ObjectInfo, m_word120) == 0x120, "observed state word");
static_assert(offsetof(ObjectInfo, m_text128) == 0x128, "observed cleanup receiver");
static_assert(offsetof(ObjectInfo, m_word148) == 0x148, "last observed state word");
// This bounds the source view; no native allocation-size proof is asserted.
static_assert(sizeof(ObjectInfo) >= 0x14c, "minimum touched prefix");

}  // namespace HudScouter
}  // namespace Battle
}  // namespace Game
}  // namespace XG
