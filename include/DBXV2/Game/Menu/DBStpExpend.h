#pragma once
#include "Game/Common/Procedure/Single.h"

namespace XG {
namespace Game {
namespace Menu {

class StpDialog;

// RTTI 0x1410ad358: DBStpExpend : Procedure::Single<DBStpExpend> : SingleBase.
// The vtable has the deleting destructor 0x1404f3ee0 and the shared Single
// slot 1 (0x1402fa670). It runs one store-consumption request with a
// StpDialog and records the outcome in m_result50. Created by 0x1404f2e40 and
// 0x1404f3790; Update is called from 0x1404ee72c. Size 0x58 (GUESS).
class DBStpExpend : public Common::Procedure::Single<DBStpExpend> {
public:
    DBStpExpend();
    ~DBStpExpend() override;  // inline in the .cpp (needs complete StpDialog)

    int Start(int item);       // 0x1404f3f50
    void Update(float delta);  // 0x1404f4120

private:
    void StateResult();  // 0x1404f4160
    void StateWait();    // 0x1404f42a0

    StpDialog* m_dialog48;  // +0x48
    int m_result50;         // +0x50: 1 started, 2 request finished, 3 dialog closed
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
