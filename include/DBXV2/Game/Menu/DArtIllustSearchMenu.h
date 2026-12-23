#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
class DArtOptionUI;
class DArtSearchSystem;

// Search panel for the pictures of the digital art book, the counterpart of
// DArtMovieSearchMenu. Only what the viewer needs: the functions and the own
// members are not recovered yet. RTTI names Single<DArtIllustSearchMenu> and
// OggyBaseSe (+0x50) as the parents.
class DArtIllustSearchMenu : public Common::Procedure::Single<DArtIllustSearchMenu>, public OggyBaseSe {
public:
    // Both belong to the caller.
    DArtIllustSearchMenu(DArtSearchSystem* search, DArtOptionUI* option);  // 0x1404c7e60
    ~DArtIllustSearchMenu() override;
    void vf09(float elapsed) override;
    void vf12() override;

private:
    unsigned char m_unknown240[0x60];
};
static_assert(sizeof(DArtIllustSearchMenu) == 0x2a0, "allocation in the viewer");
} } }
