#pragma once
#include "Game/Lobby/CharaRide.h"

namespace XG {
namespace Game {
namespace Common {
struct AuraEffect;
struct AuraEntry;
}
namespace Lobby {

class ILobbyChara;

// The aura of a character in a lobby (ILobbyChara +0x5f8), with its sounds. It
// has no vtable, and no RTTI names it. GUESS: every name.
struct LobbyCharaUnk5f8 {
    enum { SOUND_KINDS = 2 };  // GUESS: the start and the end of a boost
    enum State {
        STATE_NONE = -1,
        STATE_BOOST = 0,
        STATE_TRANSFORMED = 1
    };

    explicit LobbyCharaUnk5f8(ILobbyChara* chara);  // 0x1404959c0
    ~LobbyCharaUnk5f8();   // 0x140495bb0
    void sub_140495c10();  // 0x140495c10 ends the aura of a boost
    void sub_140495d00();  // 0x140495d00 the look of the character has changed
    void sub_140495e80();  // 0x140495e80 starts the aura of a boost
    void sub_140495f20();  // 0x140495f20 update
    void sub_140102800();  // 0x140102800 (folded)
    void StopEffects();    // 0x140496220

    static const Common::AuraEffect* FindEffect(const Common::AuraEntry* aura, const char* type);  // 0x140496340
    static const Common::AuraEntry* GetAura(ILobbyChara* chara);                                   // 0x140496450
    static int GetAuraIndex(ILobbyChara* chara);  // 0x1404964b0, -1: none

    void PlaySound(int kind);              // 0x140496540
    void PlayMotion(int effect, int arg);  // 0x1404966b0, folded with CharaRide::PlayMotion
    inline int FindFreeSound() const;
    inline void StopSounds(int kind);
    inline void UpdateMute(LobbyRideSound* sound);  // as CharaRide::UpdateMute

    ILobbyChara* m_chara;                 // +0x00
    int m_state08;                        // +0x08 State
    int m_index0c;                        // +0x0c the aura that a transformed character keeps, -1: none
    int m_is_charging10;                  // +0x10
    int m_is_charge_wanted14;             // +0x14
    int m_is_shown18;                     // +0x18
    LobbyRideSound m_sounds20[LOBBY_RIDE_SOUND_COUNT];  // +0x20
};
static_assert(sizeof(LobbyCharaUnk5f8) == 0x2c0, "LobbyCharaUnk5f8 size, by its members");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
