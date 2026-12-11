#pragma once
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Common {
// Reviewed nine-slot interface. Names/constness are inferred from callers;
// slot3 and slot4 share an entry in FileRequest, but their nominal distinction
// remains unknown. The destructor follows the eight query slots.
class IFileHandle {
public:
    virtual int IsLoading() const = 0;
    virtual int IsReady() const = 0;
    virtual int GetResult() const = 0;
    virtual const void* GetDataAlias() const = 0;
    virtual const void* GetData() const = 0;
    virtual const char* GetPathBuffer() const = 0;
    virtual const char* GetPath() const = 0;
    virtual unsigned int GetSize() const = 0;
    virtual ~IFileHandle() {}
};
static_assert(sizeof(IFileHandle) == 8, "observed interface prefix");
}}}
