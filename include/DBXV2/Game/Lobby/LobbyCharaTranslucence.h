#pragma once

namespace XG { namespace Game { namespace Lobby {
// RTTI identifies the class. Required 0x40-byte working prefix: vptr, an
// owned pointer buffer and scalar state through +0x3b. Providers stay external;
// buffer element ownership, full interface and exact allocation are unreviewed.
class LobbyCharaTranslucence {
public:
    LobbyCharaTranslucence();
    virtual ~LobbyCharaTranslucence();
    void Reset(); // GUESS: name; restores translucence state, if active.
    void Update(float elapsed); // GUESS: name.
private:
    unsigned char m_unknown08[0x38];
};
}}}
