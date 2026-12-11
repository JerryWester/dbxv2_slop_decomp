#pragma once
#include "Game/Battle/QTEActionBase.h"

namespace XG { namespace Game { namespace Battle {

// GUESS: name (no RTTI; the class is not polymorphic). Runs one QTE action
// for its owner (BattleEventKey_QTE and the battle event code at
// 0x140187975 / 0x14018a49e) and drives the QTE HUD. 0x28 bytes.
class QTEControl {
public:
    QTEControl();   // 0x140230800
    ~QTEControl();  // 0x140230820
    void End();     // 0x140230890
    int IsTimeOver();                  // 0x140230990: action slot 7
    int HasFlags(unsigned int flags);  // 0x1402309b0
    int GetState();                    // 0x1402309c0: action slot 6
    int vf08();                        // 0x1402309e0: action slot 8
    void Start(QTEActionParam& param);  // 0x140230a00
    void Update(float elapsed);        // 0x140230b70

    int m_id00;                          // reset to -1
    unsigned int m_flags04;              // param +0x08
    int m_active08;
    QTEActionBase* m_action10;
    QTETakeOverParamBase* m_takeover18;  // carried into the next action
    float m_time20;                      // remaining time
};

}}}  // namespace XG::Game::Battle
