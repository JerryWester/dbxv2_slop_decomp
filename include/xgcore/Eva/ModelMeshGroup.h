#pragma once

namespace XG {
namespace Eva {

class ModelGeometry;
class ModelMeshGroupCore;

class ModelSamplerArray {
public:
    ~ModelSamplerArray();
};

class ModelMeshGroup {
public:
    char unk00[0x18];
    ModelSamplerArray* samplers;

private:
    friend class ModelGeometry;
    ModelMeshGroup(ModelMeshGroupCore* core);
};

static_assert(sizeof(ModelMeshGroup) == 0x20, "Runtime mesh group size");

unsigned long long sub_1800aa0b0(const ModelMeshGroupCore* core);

}  // namespace Eva
}  // namespace XG
