#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Common/Procedure/Single.h"
#include "Game/Lobby/LobbyCharaTranslucence.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
// BaseSe0/Single<T>1f0 from RTTI. Required working prefix only; callback/base
// construction, complete allocation/alignment and opaque semantics remain open.
class CheFriendshipMain
    : public OggyBaseSe,
      public Common::Procedure::Single<CheFriendshipMain> {
public:
    CheFriendshipMain(); // Unimplemented: shared construction prerequisites.
    ~CheFriendshipMain() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;
private:
    Common::OggyBase* m_child238;
    Common::OggyBase* m_child240;
    Common::OggyBase* m_child248;
    int m_value250;
    int m_draw_guide254;
    // Only trivial four-byte element stride is recovered, not nominal types.
    std::vector<int> m_values258;
    std::vector<int> m_values270;
    std::vector<unsigned int> m_values288;
    std::vector<unsigned int> m_values2a0;
    std::vector<unsigned int> m_values2b8;
    int m_value2d0;
    Common::OggyBase* m_child2d8;
    Common::OggyBase* m_child2e0;
    void* m_borrowed2e8;
    void* m_resource2f0;
    int m_value2f8;
    Common::OggyBase* m_child300;
    int m_value308;
    int m_value30c;
    Lobby::LobbyCharaTranslucence m_translucence310;
};
}}}
