#include "Eva/IEmZip.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Eva {

namespace {
class EmZipImpl : public IEmZip {
public:
    EmZipImpl() : m_unk08(0), m_unk10(0), m_unk18(0), m_unk20(0), m_unk28(0), m_unk88(0), m_unk90(0) {
        memset(m_unk30, 0, sizeof(m_unk30));
    }
    virtual void vf10() override {}
    virtual void vf18() override {}
    virtual int GetStatus() const override { return 0; }
    virtual void vf28() override {}
    virtual void vf30() override {}
    virtual void vf38() override {}
    virtual void vf40() override {}
    virtual void vf48() override {}
    virtual void vf50() override {}

    unsigned __int64 m_unk08;
    unsigned __int64 m_unk10;
    unsigned __int64 m_unk18;
    unsigned __int64 m_unk20;
    unsigned __int64 m_unk28;
    unsigned char m_unk30[0x58];
    unsigned __int64 m_unk88;
    unsigned int m_unk90;
};
}  // namespace

IEmZip::IEmZip() {}

IEmZip::~IEmZip() {}

void IEmZip::Uninstantiate() {
    delete this;
}

int IEmZip::IsComplete() const {
    return GetStatus() == 3;
}

int IEmZip::IsError() const {
    return GetStatus() < 0;
}

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
IEmZip* IEmZip::Instantiate(const char* name, int line, const char* file, void* allocator) {
    (void)allocator;
    return new (name, line, file) EmZipImpl();
}

}  // namespace Eva
}  // namespace XG
