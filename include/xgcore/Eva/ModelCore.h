#pragma once

#include "XG/Api.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

struct EMD_HEADER {
    unsigned char unk00[8];
    unsigned short version_major;
    unsigned short version_minor;
    unsigned char unk0c[6];
    unsigned short group_count;
    unsigned int group_table_offset;
    unsigned int group_name_table_offset;
};

class ModelCoreStore;
class ModelGeometryGroupCore;

class XGCORE_API ModelCore : public NonCopyable<ModelCore> {
    ModelCore& operator=(const ModelCore&) = delete;  // not exported

public:
    // The target has no termination handler around child cleanup.
    ~ModelCore() noexcept(false);
    const char* GetGeometryGroupName(unsigned int index) const;
    int FindGeometryGroupIndex(const char* name) const;

    unsigned int flags;
    long ref_count;
    unsigned int group_count;
    ModelGeometryGroupCore** groups;
    char** group_names;

private:
    friend class ModelCoreStore;
    ModelCore(const EMD_HEADER* header, unsigned int flags);
};

static_assert(sizeof(ModelCore) == 0x20, "Model core size");

}  // namespace Eva
}  // namespace XG
