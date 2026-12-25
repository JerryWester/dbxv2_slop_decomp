#pragma once
#include "Game/Pe/EffectData.h"
#include "Game/Pe/Shape.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Pe {

class Actor;

// Plays the tracks of one effect. Its functions are in front of those of
// Actor. GUESS: names.
class Player {
public:
    Player();                                                         // 0x140797c00
    ~Player();                                                        // 0x140797c70
    void Reset();                                                     // 0x140797ca0
    int GetScreens();                                                 // 0x140797d70, a bit for every track type
    void Start(const EffectData* data, unsigned int sampler, unsigned int screen);  // 0x140797dc0
    void Apply();                                                     // 0x140797e70
    void Draw(Eva::EmDrawContext* context);                           // 0x140797f00
    void SetActor(Actor* actor);                                      // 0x140797f40
    void Update(unsigned short frame, unsigned int types);            // 0x140797f50
    unsigned short GetPriority() const { return m_data != nullptr ? m_data->priority : 0; }

private:
    typedef void (Player::*TrackFunction)(const Track* track, unsigned short frame);

    void UpdateFill(const Track* track, unsigned short frame);           // 0x140798110
    void UpdateGradient(const Track* track, unsigned short frame);       // 0x140798570
    void UpdateColorFilter(const Track* track, unsigned short frame);    // 0x140798840
    void UpdateShape(const Track* track, unsigned short frame);          // 0x140798c60
    void UpdateEdge(const Track* track, unsigned short frame);           // 0x140798c80
    void UpdateColorFilter40(const Track* track, unsigned short frame);  // 0x140798f60
    void UpdateFeedback(const Track* track, unsigned short frame);       // 0x140799220
    void UpdateStateC0(const Track* track, unsigned short frame);        // 0x140799430
    void UpdateEmitter(const Track* track, unsigned short frame);        // 0x1407996d0
    void UpdateState60(const Track* track, unsigned short frame);        // 0x140799720
    void UpdateState64(const Track* track, unsigned short frame);        // 0x140799a00

    const EffectData* m_data;  // 0x00
    unsigned int m_sampler;    // 0x08
    Emitter m_emitter;         // 0x10
    Shape m_shape;             // 0x40
    Actor* m_actor;            // 0x90
    unsigned int m_screen;     // 0x98
    Monitor m_monitor;         // 0xa0
};
static_assert(sizeof(Player) == 0xd0, "Pe::Player size");

}  // namespace Pe
}  // namespace Game
}  // namespace XG
