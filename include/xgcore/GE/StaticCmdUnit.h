#pragma once
#define XG_GE_CMDUNIT_EXPORT_NAMES
#include "XG/Api.h"
#include "GE/Resource.h"

namespace XG {
namespace GE {

struct CmdTag {
    unsigned long long* cmd;
    unsigned int priority;
    unsigned int pad;
};

struct CommandContext {
    CmdTag* tag_begin;
    CmdTag* tag_end;
    void* unk10;
    void* unk18;
};

class XGCORE_API StaticCmdUnit : public CmdUnit {
public:
    StaticCmdUnit();
    virtual ~StaticCmdUnit();

    ErrorCode Create(unsigned __int64 cmd_qwords, unsigned __int64 tag_count);
    void Release();

    virtual void Reset() override;
    virtual const Stats& GetStats() const override;
    virtual void AddNewTag(unsigned int priority) override;
    virtual unsigned long long* ReserveCommand(unsigned __int64 qwords, unsigned __int64 align) override;
    virtual unsigned long long* ReserveBuffer(unsigned __int64 size, unsigned __int64 align) override;

    void GetContext(CommandContext& ctx) const;
    void CopyTag(const CmdTag* tags, unsigned __int64 count);

private:
    Stats m_stats;                  // +0x08..+0x1f
    unsigned long long* m_cmd_buf;  // +0x20
    CmdTag* m_tag_buf;              // +0x28
    unsigned long long* m_cmd_cur;  // +0x30
    CmdTag* m_tag_cur;              // +0x38
};

}  // namespace GE
}  // namespace XG
