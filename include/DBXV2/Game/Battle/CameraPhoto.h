#pragma once
#include "Game/Battle/CameraBase.h"
#include "Game/Battle/PhotoModeSwitcher.h"
#include "PostFx/PostFxState.h"
#include <vector>

namespace XG { namespace Game {
namespace Lobby { class ILobbyChara; }
namespace Battle {
class Mob;

// The camera of the photo mode, in battle and in the lobby. The pad moves and
// turns it freely inside a sphere and a range of heights. The names of the
// members and of all functions but vfNN are GUESSES.
class CameraPhoto : public CameraBase {
public:
    CameraPhoto(Mob* mob, int lobby);                                // 0x14079d5a0
    virtual ~CameraPhoto() {}
    virtual void vf01() override;                                    // 0x14079dfe0
    virtual void vf02(float dt, unsigned __int64 pad, void* view) override;  // 0x14079ec40

    static void ShowLobbyCharas();                                   // 0x14079dd90
    // Takes over the view of a camera and sets the limits of the movement.
    void Setup(const Eva::EmCamera* camera, const Eva::EmVector* center, float radius, float maxHeight, float minHeight,
               float waterHeight, float minFov, float maxFov, float smallDistance, float largeDistance);  // 0x14079e1e0
    void Update(float dt, unsigned __int64 pad, int arg, const Eva::EmVector* move, const Eva::EmVector* turn);  // 0x14079e390
    void SetLocked(int locked);                                      // 0x14079f430
    // Starts the view that looks at a point, clear of the walls.
    void SetCenter(const Eva::EmVector& center);                     // 0x14079f440

private:
    void FindLargeLobbyCharas();                                     // 0x14079d990
    void HideMob(Mob* mob, int part);                                // 0x14079ecd0
    void LimitPitch(Eva::EmQuat* turn, const Eva::EmVector* direction, const Eva::EmVector& up);  // 0x14079ed10
    void MoveInBattle();                                             // inlined in Update
    void MoveInLobby(const Eva::EmQuat* turn);                       // 0x14079f0b0
    void HideNearMobs();                                             // 0x14079f760
    void HideNearLobbyCharas();                                      // 0x14079fe10
    void UpdateInput(unsigned __int64 pad, int arg, const Eva::EmVector* move, const Eva::EmVector* turn);  // 0x1407a0460

    Eva::EmVector m_move3a0;         // side, up and forward for this frame
    Eva::EmVector m_moveRate3b0;     // these grow from a small value to 1
    Eva::EmVector m_turnRate3c0;
    Eva::EmVector m_startPosition3d0;
    Eva::EmVector m_startInterest3e0;
    Eva::EmVector m_step3f0;
    Eva::EmVector m_position400;
    Eva::EmVector m_lastPosition410;
    Eva::EmVector m_safePosition420;
    PhotoModeSwitcher m_switcher430;
    float m_waitTime440;             // no input until this runs out
    float m_rollHoldTime444;         // both roll buttons for a second reset the roll
    float m_rollWaitTime448;
    PostFx::PostFxState_Yebis m_postFx450;  // before the photo mode
    int m_moved5c0;                  // whether there was any input yet
    std::vector<int> m_large5c8;     // for each mob: hidden from further away
    std::vector<Lobby::ILobbyChara*> m_largeCharas5e0;
    std::vector<unsigned int> m_largeCharaIds5f8;
    int m_lobby610;
    Eva::EmVector m_center620;
    float m_radius630;               // 0 for no limit
    float m_maxHeight634;
    float m_minHeight638;
    float m_waterHeight63c;
    float m_size640;                 // of the sphere tested against the walls
    float m_minFov644;
    float m_maxFov648;
    float m_smallDistance64c;        // lobby characters are hidden when nearer
    float m_largeDistance650;
    bool m_locked654;
};
static_assert(sizeof(CameraPhoto) == 0x660, "CameraPhoto size");
}}}
