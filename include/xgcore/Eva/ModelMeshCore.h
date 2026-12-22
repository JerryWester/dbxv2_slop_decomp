#pragma once

#include "XG/Api.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

struct EMD_MESH {
    template <class Count>
    struct Layout {
        Count index_count;
        Count node_count;
        unsigned int index_offset;
        unsigned int node_name_table_offset;
    };

    union {
        Layout<unsigned short> legacy;
        Layout<unsigned int> extended;
    };
};

class ModelMeshGroupCore;

class XGCORE_API ModelMeshCore : public NonCopyable<ModelMeshCore> {
    ModelMeshCore& operator=(const ModelMeshCore&) = delete;  // not exported

public:
    ~ModelMeshCore() noexcept(false);
    unsigned int GetVertexIndexBufferHandle() const;
    const char* GetNodeName(unsigned int index) const;

    unsigned int index_count;
    unsigned int node_count;
    unsigned int index_buffer;
    char** node_names;

private:
    friend class ModelMeshGroupCore;
    ModelMeshCore(const EMD_MESH* mesh, const void* base);
};

static_assert(sizeof(ModelMeshCore) == 0x18, "Mesh core size");

// Size of the mesh header, its pointer table and copied node names.
unsigned long long sub_1800aba70(const EMD_MESH* mesh, const void* base);

}  // namespace Eva
}  // namespace XG
