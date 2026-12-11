#pragma once
#include "Game/Common/IFileHandle.h"

namespace XG {
namespace Game {
namespace Common {

// GUESS: name/parameter type. Releases owned data through sub_1402df480;
// the provider's implementation and complete allocation contract are external.
void ReleaseRequestData(const void* data);

// Class tag follows the original RTTI and the request-list declaration.
class FileRequest : public IFileHandle {
public:
    // Observed completion receiver ABI; original typedef/name is unknown.
    using CompletionCallback = void (*)(FileRequest*, const void*, unsigned int, void*);

    FileRequest();
    int IsLoading() const override;
    int IsReady() const override;
    int GetResult() const override;
    const void* GetDataAlias() const override; // External folded alias of GetData.
    const void* GetData() const override;
    const char* GetPathBuffer() const override;
    const char* GetPath() const override;
    unsigned int GetSize() const override;
    ~FileRequest() override {
        if (data) {
            ReleaseRequestData(data);
            data = nullptr;
        }
    }

    char pathBuffer[0x100];
    const char* path;
    unsigned int unknown110;
    unsigned int priority;
    const void* data;
    unsigned int size;
    unsigned int unknown124;  // Root reference count; transferred when delegating.
    FileRequest* delegate;
    CompletionCallback unknown130;  // Called before data publication by sub_1402de660.
    void* unknown138;  // Completion callback context.
    int result;
    unsigned int active;
    unsigned int unknown148;  // Deferred-release publication flag.
    unsigned long long unknown150;  // Release stamp; legacy producer transports its bits as void*.
    FileRequest* next;
    FileRequest* previous;
};

// Observed receiver ABIs; the original names and member/free-function scope
// are unknown. These operations require an acyclic delegate chain.
void sub_1402de6d0(FileRequest* request, FileRequest* target);
void sub_1402deaa0(FileRequest* request);

}  // namespace Common
}  // namespace Game
}  // namespace XG
