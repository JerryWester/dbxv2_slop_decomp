#pragma once

namespace XG {
namespace Game {
namespace Battle {

// Partial lifetime layout; construction and photo-mode switching remain unreviewed.
class PhotoModeSwitcher {
public:
    virtual ~PhotoModeSwitcher();

private:
    int m_enabled;  // 0x08, nonzero enables the destructor's render-state update.
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
