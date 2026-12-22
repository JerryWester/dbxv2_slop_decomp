#include "Game/Event/Boot.h"
#include "Game/Common/System/ResetManager.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Event {

// GUESS: names. The initialization that this phase runs, behind 0x14004b310.
class BootInitializer {
public:
    virtual ~BootInitializer();
    virtual void Start(int kind);
    virtual void Update();
    virtual int IsFinished();
};
BootInitializer* sub_14004b310();
int sub_1408282e0();

IPhase* Boot::Create(int mode) {
    return XG_NEW Boot();
}

void Boot::Finish() {
    Common::System::ResetManager::GetInstance()->SetFinished();
}

int Boot::IsFinished() {
    return sub_14004b310()->IsFinished();
}

// Picks the next phase and the kind of initialization from the reset mode.
void Boot::Start() {
    m_next_phase = 1;
    if (sub_1408282e0()) {
        m_next_phase = 0x22;
    }
    Common::System::ResetManager* reset = Common::System::ResetManager::GetInstance();
    if (reset->GetMode() < 4) {
        switch (reset->GetMode()) {
        case 0:
            m_next_phase = 0x1a;
            break;
        case 1:
            m_next_phase = 0x1b;
            break;
        }
    }
    int kind = 3;
    switch (reset->GetMode()) {
    case 0:
        kind = 2;
        break;
    case 1:
        kind = 1;
        break;
    }
    sub_14004b310()->Start(kind);
}

void Boot::Update() {
    sub_14004b310()->Update();
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
