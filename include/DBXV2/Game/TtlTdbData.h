#pragma once

namespace XG {
namespace Game {

// Access to the six table files of the figure battles, which the system
// resources hold (vtable 0x14112ac50). The object itself has no data.
// GUESS: the names of the methods; what each file holds is open.
class TtlTdbData {
public:
    TtlTdbData();             // 0x14090ccb0
    virtual ~TtlTdbData() {}  // 0x14090ccc0

    static const void* GetTable5();  // 0x14090cd10
    static const void* GetTable1();  // 0x14090cd30
    static const void* GetTable0();  // 0x14090cd50
    static const void* GetTable3();  // 0x14090cd60
    static const void* GetTable4();  // 0x14090cd80
    static const void* GetTable2();  // 0x14090cda0
};

}  // namespace Game
}  // namespace XG
