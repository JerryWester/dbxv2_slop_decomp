#include "Game/Event/FreezaAttackDemo.h"
#include "Eva/EmRandom.h"
#include "Game/Common/CmnDemoPlayer.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/CMap.h"
#include "XG/Heap.h"
#include "XG/TimeBase.h"
#include <string>

namespace std {
extern template void basic_string<char>::reserve(size_t);  // 0x1402aec60
}

namespace XG {
namespace Game {
namespace Common {
void sub_1402a8f00();
}
namespace Event {

enum { kNextPhase = 12, kDemoStage = 42 };

FreezaAttackDemo::FreezaAttackDemo(int mode)
    : m_state8(kStateNone), m_next_phase0c(-1), m_player10(nullptr) {
    switch (mode) {
    case kModePlay: {
        const char* names[] = {"D99_80", "D99_81"};
        const unsigned int seed = static_cast<unsigned int>(GetTimeBaseCount());
        Eva::EmRandom random(seed);
        std::string name = names[random.GetInt() % 2];
        std::string path = name + "/" + name;
        m_player10 = XG_NEW Common::CmnDemoPlayer();
        m_player10->sub_1402b06c0(path.c_str(), kDemoStage, Common::CmnDemoPlayer::LOAD_SCREEN_2);
        Common::sub_1402a8f00();
        m_state8 = kStateLoad;
        m_next_phase0c = -1;
        break;
    }
    case kModeSkip:
        m_next_phase0c = kNextPhase;
        break;
    }
}

FreezaAttackDemo::~FreezaAttackDemo() {
    if (m_player10) {
        m_player10->sub_1402b1180();
        if (m_player10) {
            delete m_player10;
            m_player10 = nullptr;
        }
    }
}

IPhase* FreezaAttackDemo::Create(int mode) { return XG_NEW FreezaAttackDemo(mode); }

int FreezaAttackDemo::IsFinished() { return 0 <= m_next_phase0c; }

void FreezaAttackDemo::Update() {
    switch (m_state8) {
    case kStateLoad:
        if (m_player10->sub_1401d0e60()) {
            Lobby::CMap::RequestUnk1588788();
            m_player10->sub_1402b0fd0();
            m_state8 = kStatePlay;
        }
        break;
    case kStatePlay:
        m_player10->sub_1402b1540(Common::GetFrameDelta());
        if (m_player10->sub_1402b0fb0()) m_state8 = kStateEnd;
        break;
    case kStateEnd:
        m_player10->sub_1402b1180();
        m_next_phase0c = kNextPhase;
        break;
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
