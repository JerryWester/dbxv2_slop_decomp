#pragma once

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyChara;

// Observed seven-slot state interface. Names are inferred from slot positions;
// the states of XG::Game::Battle (IMobState) have the same shape.
class ICharaState {
public:
    ICharaState(ILobbyChara* chara, int stateId)
        : m_chara(chara), m_active(0), m_unknown14(0), m_state_id(stateId) {}
    virtual ~ICharaState() {}
    virtual void vf01();
    virtual void vf02();
    virtual int vf03(float elapsed) = 0;
    virtual void vf04(float elapsed);
    virtual float vf05();
    virtual float vf06();

protected:
    ILobbyChara* m_chara;      // 0x08
    unsigned int m_active;     // 0x10, set/cleared by vf01/vf02.
    unsigned int m_unknown14;  // 0x14, cleared by vf01; meaning/type unreviewed.
    int m_state_id;            // 0x18 LobbyCharaStateId
};

// The fallback for an unknown state id: a state that never changes (32 bytes).
class CharaStateNull : public ICharaState {
public:
    explicit CharaStateNull(ILobbyChara* chara) : ICharaState(chara, 0) {}
    int vf03(float elapsed) override;
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
