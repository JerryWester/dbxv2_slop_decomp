#include "Eva/IEmFile.h"
#include "XG/Heap.h"
#include <algorithm>
#include <string>

namespace XG {
namespace Eva {

namespace {

struct EmFile : public IEmFile {
    EmFile();  // sub_18001ff50
    virtual void vf08() override;
    virtual void vf10() override;
    virtual void vf18() override;
    virtual void vf20() override;
    virtual void vf28() override;
    virtual int vf30() override;
    virtual const char* vf38() override;
    virtual int GetStatus() const override;
    virtual int GetError() const override;
    unsigned char m_data[0x148];
};

static_assert(sizeof(EmFile) == 0x150, "EmFile size");

struct ReplaceSlash {
    char operator()(char c) const {
        return c == '\\' ? '/' : c;
    }
};

}  // namespace

IEmFile::IEmFile() {}

IEmFile::~IEmFile() {}

void IEmFile::Uninstantiate() {
    delete this;
}

IEmFile* IEmFile::Instantiate(const char* file, int line, const char* name, void*) {
    return new (XG::g_heap.Alloc(sizeof(EmFile), 16, file, line, name)) EmFile();
}

int IEmFile::TryOpen(const char* path, unsigned int flags) {
    char out_path[256];
    return SearchFile(path, out_path, flags);
}

int IEmFile::SearchFile(const char* path, char* out_path, unsigned int flags) {
    std::string normalized;
    {
        std::string src(path);
        normalized = src;
        std::transform(src.begin(), src.end(), normalized.begin(), ReplaceSlash());
    }
    int found = 0;
    IEmFileHandle* handle = IEmFileHandle::Open(normalized.c_str(), IEmFileHandle::kMode_Read, flags, out_path);
    if (handle) {
        if (handle->GetError() == 0) {
            found = 1;
        }
        handle->Close();
        delete handle;
    }
    return found;
}

int IEmFile::IsError() const {
    if (GetStatus() == -1 || GetError() != 0) {
        return 1;
    }
    return 0;
}

int IEmFile::IsComplete() const {
    return GetStatus() == 6;
}

}  // namespace Eva
}  // namespace XG
