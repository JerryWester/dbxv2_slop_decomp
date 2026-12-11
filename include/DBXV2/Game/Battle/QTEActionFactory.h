#pragma once
#include "Game/Battle/QTEActionBase.h"

namespace XG { namespace Game { namespace Battle {

// RTTI .?AVQTEActionFactory: vtable dat_140f95250 (only ??_G 0x140230d80).
// QTEControl::Start (another TU) builds one on the stack (constructor 0x140230d60,
// destructor 0x140230d70) and creates the action for param.m_type00 through
// a local table of the four create functions.
class QTEActionFactory {
public:
    QTEActionFactory();            // 0x140230d60
    virtual ~QTEActionFactory();   // 0x140230d70
    QTEActionBase* Create(const QTEActionParam& param);  // 0x140230dc0

    static QTEActionBase* CreateCommand(const QTEActionParam& param);   // 0x140230be0
    static QTEActionBase* CreateLongPush(const QTEActionParam& param);  // 0x140230c40
    static QTEActionBase* CreateRelease(const QTEActionParam& param);   // 0x140230ca0
    static QTEActionBase* CreateRepeated(const QTEActionParam& param);  // 0x140230d00
};

}}}  // namespace XG::Game::Battle
