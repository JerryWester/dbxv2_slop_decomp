#pragma once

namespace XG {
namespace Eva { class EmCamera; }
namespace Game {
namespace Vfx {

// Only this query is reviewed; no Manager layout or lifetime is declared.
class Manager {
public:
    const Eva::EmCamera* GetCamera();
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
