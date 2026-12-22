#pragma once

namespace XG {
namespace Game {
namespace Battle {

// Keeps the state of the render pass from before the photo mode.
class PhotoModeSwitcher {
public:
    PhotoModeSwitcher();  // inlined in CameraPhoto's constructor
    virtual ~PhotoModeSwitcher();

    void UpdateState();   // GUESS: name; inlined in CameraPhoto::Update
    int IsEnabled() const { return m_enabled; }

private:
    int m_enabled;  // 0x08, nonzero enables the destructor's render-state update.
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
