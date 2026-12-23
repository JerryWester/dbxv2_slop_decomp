#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
class ButtonGuide;
class CmnList;

// List with two entries in the private room. RTTI names OggyBaseSe and
// Single<Kame> (+0x1f0) as the parents. GUESS: method and member names.
class Kame : public OggyBaseSe, public Common::Procedure::Single<Kame> {
public:
    enum Result { kResultNone, kResultFirst, kResultSecond };

    Kame();                                           // 0x140549990
    ~Kame() override;                                 // ??_G 0x140549b20
    void vf09(float elapsed) override;                // folded with IfChallenge: 0x140536980
    void vf11(Eva::EmDrawContext* context) override;  // folded with IfChallenge: 0x140536240

    int GetResult() const;   // 0x140549c60
    int IsFinished() const;  // 0x140549c70

private:
    void Finish();       // 0x140549bb0
    void StateClose();   // 0x140549c80
    void StateLoad();    // 0x140549d00
    void StateSelect();  // 0x140549dc0

    CmnList* m_list238;
    ButtonGuide* m_guide240;
    int m_is_finished248;
    int m_result24c;
};
static_assert(sizeof(Kame) == 0x250, "end of the result");
} } }
