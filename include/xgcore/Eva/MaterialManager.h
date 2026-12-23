#pragma once

#include "Eva/EmMath.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

class Animation;
class EmMaterial;
class EmMaterialContainer;
class EmMotion;
class MaterialManager;
class NodeMapManager;

class Material {
public:
    EmMaterial* material;
    unsigned int animation_flags;
    EmVector animation_values[8];
};

static_assert(sizeof(Material) == 0x90, "Runtime material slot size");

MaterialManager* sub_1800a90f0(EmMaterialContainer* container, int owns_container);

class XGCORE_API MaterialManager : public NonCopyable<MaterialManager> {
    MaterialManager& operator=(const MaterialManager&) = delete;  // not exported

public:
    ~MaterialManager() throw();
    const Material* GetMaterial(unsigned int index) const;
    void ResetAnimation();
#ifndef XGCORE_EXPORTS
    const EmMaterialContainer* GetCore() const;  // DBXV2 imports it
#endif

    EmMaterialContainer* container;
    int owns_container;
    unsigned int material_count;
    Material* materials;
    NodeMapManager* material_data;

private:
    friend MaterialManager* sub_1800a90f0(EmMaterialContainer*, int);
    MaterialManager(EmMaterialContainer* container, int owns_container);
};

static_assert(sizeof(MaterialManager) == 0x20, "Runtime material manager size");

class XGCORE_API MaterialAnimator {
public:
    int Visit(MaterialManager* manager);

private:
    const Animation* m_animation;
};

class XGCORE_API MaterialMotioner {
public:
#ifndef XGCORE_EXPORTS
    explicit MaterialMotioner(const EmMotion* motion);  // DBXV2 imports these two
    int Visit(void* material);
#endif
    int Visit(MaterialManager* manager);

private:
    const EmMotion* m_motion;
};

}  // namespace Eva
}  // namespace XG
