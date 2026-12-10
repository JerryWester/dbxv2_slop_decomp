#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Common/Procedure/Single.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
// GUESS: nominal name. External game-side lifetime boundary; the constructor
// and following child bound this required storage, not its complete API.
struct FesReceptionState {
    ~FesReceptionState();
    // The external lifetime provider accesses pointer/list storage, including
    // an eight-byte-aligned list at +0x68. No nominal member types recovered.
    unsigned __int64 opaque00[0x14];
};

// RTTI identifies BaseSe primary and Single<T> secondary at +0x1f0.
// Required access prefix only; construction and original alignment unknown.
class FesGeneralReception
    : public OggyBaseSe,
      public Common::Procedure::Single<FesGeneralReception> {
public:
    ~FesGeneralReception() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;

private:
    Common::OggyBase* m_child238;
    Common::OggyBase* m_child240;
    Common::OggyBase* m_child248;
    int m_value250;
    int m_draw_guide254;
    // Trivial four-byte elements follow the observed cleanup stride. Their
    // semantic element types remain unknown; these vectors own no children.
    std::vector<int> m_values258;
    std::vector<int> m_values270;
    std::vector<unsigned int> m_values288;
    Common::OggyBase* m_child2a0;
    Common::OggyBase* m_child2a8;
    Common::OggyBase* m_child2b0;
    void* m_unknown2b8;
    int m_value2c0;
    FesReceptionState m_state2c8;
    Common::OggyBase* m_child368;
};
}}}  // namespace XG::Game::Menu
