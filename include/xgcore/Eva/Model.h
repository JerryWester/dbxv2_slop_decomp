#pragma once

#include "XG/Api.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

struct EMD_HEADER;
class EmMaterialContainer;
class EmTextureContainer;
class MaterialManager;
class Model;
class ModelCore;
class ModelGeometryGroup;
class Skeleton;

XGCORE_API Model* CreateModel(const EMD_HEADER* header, unsigned int flags);
XGCORE_API Model* DuplicateModel(Model* model);

class XGCORE_API Model : public NonCopyable<Model> {
public:
    ~Model();

    int FindGeometryGroupIndex(const char* name) const;
    EmMaterialContainer* GetMaterial();
    const EmMaterialContainer* GetMaterial() const;
    const EmTextureContainer* GetTexture() const;
    int GetId() const;
    unsigned int GetGeometryGroupNum() const;
    ModelGeometryGroup* GetGeometryGroup(unsigned int index);
    const ModelGeometryGroup* GetGeometryGroup(unsigned int index) const;
    void AssignMaterial(EmMaterialContainer* container, int owned);
    void UnassignMaterial();
    void AssignTexture(EmTextureContainer* container, int owned);
    void UnassignTexture();
#ifndef XGCORE_EXPORTS
    MaterialManager* GetMaterialManager();  // DBXV2 imports these two
    const MaterialManager* GetMaterialManager() const;
#endif

private:
    friend class Skeleton;
    friend struct SkeletonWalk;
    template <class Traits> friend class ModelRenderer;
    friend XGCORE_API Model* DuplicateModel(Model* model);
    friend Model* sub_1800a99b0(ModelCore* core);
    explicit Model(ModelCore* core);
    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    ModelCore* m_core;
    int m_unk08;
    unsigned int m_group_count;
    ModelGeometryGroup** m_groups;
    MaterialManager* m_materials;
    EmTextureContainer* m_textures;
    int m_owns_textures;
};

static_assert(sizeof(Model) == 0x30, "Model size");

}  // namespace Eva
}  // namespace XG
