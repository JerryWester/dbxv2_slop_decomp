#pragma once
#include "Game/Common/FileRequestList.h"
#include "XG/Monitor.h"
#include <list>

namespace XG {
namespace Game {
namespace Common {

// Observed lifecycle layout; queue meanings and the SDK list payload are unknown.
class FileRequestManager {
public:
    FileRequestManager();
    virtual ~FileRequestManager() { Cleanup(); }

    void Cleanup();  // GUESS name, sub_1402dde80
    void InitializeRequests(unsigned int count);  // GUESS name, sub_1402de0e0
    void ConsolidateRequests();  // GUESS name, sub_1402dd330
    void ReconcileRequests(FileRequest* target);  // GUESS name, sub_1402dd460
    void RecycleIdleRequests();  // GUESS name, sub_1402dd650

    unsigned int unknown08;
    FileRequest* requests;
    unsigned int unknown18;
    FileRequestList list20;
    FileRequestList list40;
    FileRequestList list60;
    FileRequestList list80;
    FileRequestList listA0;
    FileRequestList listC0;
    FileRequestList listE0;
    FileRequestList list100;
    FileRequestList list120;
    Monitor monitor140;
    std::list<void*> pending;  // Working view of opaque eight-byte payload; only nodes owned here.
    Monitor monitor178;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
