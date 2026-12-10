#define XG_GE_CMDUNIT_EXPORT_NAMES
#include "GE/Resource.h"
#include "GE/CmdPool.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

namespace {

class SharedCmdUnitImpl : public CmdUnit {
public:
    SharedCmdUnitImpl() : m_stats(), m_pool(CmdPool::GetInstancePtr()), m_unk28(0), m_unk30(0), m_unk38(0) {}
    virtual ~SharedCmdUnitImpl() {}
    virtual void Reset() override;
    virtual const Stats& GetStats() const override;
    virtual void AddNewTag(unsigned int priority) override;
    virtual unsigned long long* ReserveCommand(unsigned __int64 qwords, unsigned __int64 align) override;
    virtual unsigned long long* ReserveBuffer(unsigned __int64 size, unsigned __int64 align) override;

private:
    Stats m_stats;
    CmdPool* m_pool;
    unsigned __int64 m_unk28;
    unsigned __int64 m_unk30;
    unsigned __int64 m_unk38;
};

static_assert(sizeof(SharedCmdUnitImpl) == 0x40, "SharedCmdUnitImpl size");

}  // namespace

static_assert(sizeof(SharedCmdUnit) == 0x10, "SharedCmdUnit size");

SharedCmdUnit::SharedCmdUnit() {
    m_unit = nullptr;
}

SharedCmdUnit::~SharedCmdUnit() {
    delete m_unit;
}

ErrorCode SharedCmdUnit::Create() {
    CmdUnit* unit = XG_NEW_ALIGNED(16) SharedCmdUnitImpl();
    delete m_unit;
    m_unit = unit;
    return unit ? kErrorCode_Success : kErrorCode_Failed;
}

void SharedCmdUnit::Release() {
    delete m_unit;
    m_unit = nullptr;
}

void SharedCmdUnit::Reset() {
    m_unit->Reset();
}

const CmdUnit::Stats& SharedCmdUnit::GetStats() const {
    return m_unit->GetStats();
}

void SharedCmdUnit::AddNewTag(unsigned int priority) {
    m_unit->AddNewTag(priority);
}

unsigned long long* SharedCmdUnit::ReserveCommand(unsigned __int64 qwords, unsigned __int64 align) {
    return m_unit->ReserveCommand(qwords, align);
}

unsigned long long* SharedCmdUnit::ReserveBuffer(unsigned __int64 size, unsigned __int64 align) {
    return m_unit->ReserveBuffer(size, align);
}

}  // namespace GE
}  // namespace XG
