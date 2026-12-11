#pragma once
#include "Game/Common/IFileHandle.h"

namespace XG {
namespace Game {
namespace Common {

// GUESS: name/parameter type. Releases owned data through sub_1402df480;
// the provider's implementation and complete allocation contract are external.
void ReleaseRequestData(const void* data);

// Keep the existing struct tag for declaration compatibility with list callers.
// Original RTTI spells this with a class tag; nominal recovery remains partial.
struct FileRequest : public IFileHandle {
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
    unsigned int unknown124;
    const IFileHandle* delegate;
    unsigned __int64 unknown130;
    unsigned __int64 unknown138;
    int result;
    unsigned int active;
    unsigned int unknown148;
    unsigned __int64 unknown150;
    FileRequest* next;
    FileRequest* previous;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
