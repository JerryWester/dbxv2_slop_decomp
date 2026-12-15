#pragma once

namespace XG { namespace Game { namespace Agent { namespace Client {

// C-0092: RTTI namespace and 16-slot order only. Uncalled callback signatures
// are placeholders, not a recovered login/handshake API. No provider bodies.
// Present.h's separate PresentListener2 view remains a follow-up contract gap.
class ILoginListener {
public:
    virtual void UncalledLogin00() = 0;
    virtual void UncalledLogin01() = 0;
    virtual void UncalledLogin02() = 0;
    virtual void UncalledLogin03() = 0;
    virtual void UncalledLogin04() = 0;
    virtual void UncalledLogin05() = 0;
    virtual void UncalledLogin06() = 0;
    virtual void UncalledLogin07();
    virtual void UncalledLogin08() = 0;
    virtual void UncalledLogin09() = 0;
    virtual void UncalledLogin10() = 0;
    virtual void UncalledLogin11() = 0;
    virtual void UncalledLogin12() = 0;
    virtual void UncalledLogin13() = 0;
    virtual void UncalledLogin14() = 0;
    virtual ~ILoginListener();  // external provider; no definition here
};

}}}}
