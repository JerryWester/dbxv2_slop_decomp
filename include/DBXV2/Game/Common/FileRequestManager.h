#pragma once
#include "Game/Common/FileRequestList.h"
#include "XG/Monitor.h"
#include <list>

namespace XG {
namespace Game {
namespace Common {

// Observed lifecycle layout. Several intrusive-queue roles remain unnamed;
// the deferred-release list owns nodes, while requests owns the request objects.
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
    unsigned int unknown18;  // Lowest free-list count since initialization.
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
    std::list<FileRequest*> pending;  // Deferred-release queue, populated by sub_1402de770.
    Monitor monitor178;
};

// Observed receiver ABIs; original names and declaration scope are unknown.
void sub_1402dd760(FileRequestManager* manager);
void sub_1402ddc10(FileRequestManager* manager);
std::list<FileRequest*>* sub_1402de050(FileRequestManager* manager);
unsigned long long sub_1402de080(const FileRequest* request);
void sub_1402ddcd0(FileRequestManager* manager, FileRequest** output);
void sub_1402de570(FileRequestManager* manager);
void sub_1402de660(FileRequest* request, const void* data, unsigned int size);
FileRequest* sub_1402de090(FileRequestManager* manager);
void sub_1402ddd90(FileRequestManager* manager, FileRequest* request);
void sub_1402ddb20(FileRequestManager* manager, FileRequest* request);
void sub_1402deb50(FileRequestManager* manager, unsigned int count, FileRequest** input);
void sub_1402dede0(FileRequestManager* manager, FileRequest* request);
void sub_1402de580(FileRequestManager* manager);
int sub_1402de350(const FileRequest* request);
unsigned int sub_1402de360(const FileRequest* request);
void sub_1402de630(FileRequest* request);

}  // namespace Common
}  // namespace Game
}  // namespace XG
