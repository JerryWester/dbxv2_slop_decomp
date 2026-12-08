#pragma once

namespace XG {
namespace Game {
namespace Common {

class IFileHandle;

struct FileRequest {
    int IsLoading() const;
    int IsReady() const;
    int GetResult() const;
    const void* GetData() const;
    const char* GetPathBuffer() const;
    const char* GetPath() const;
    unsigned int GetSize() const;

    const void* methods;
    char pathBuffer[0x100];
    const char* path;
    unsigned char unknown110[0x4];
    unsigned int priority;
    const void* data;
    unsigned int size;
    unsigned char unknown124[0x4];
    const IFileHandle* delegate;
    unsigned char unknown130[0x10];
    int result;
    unsigned int active;
    unsigned char unknown148[0x10];
    FileRequest* next;
    FileRequest* previous;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
