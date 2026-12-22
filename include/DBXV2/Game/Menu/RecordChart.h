#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// Chart that RecordTop owns and draws. Only the calls of RecordTop are known.
class RecordChart : public OggyBaseSe {
public:
    ~RecordChart() override;
    void vf09(float elapsed) override;               // 0x1405b2e70
    void vf11(Eva::EmDrawContext* context) override;  // 0x1405b2930

    void sub_1405b2a10();  // closes it
    void sub_1405b2a70();  // opens it
};
}}}  // namespace XG::Game::Menu
