#pragma once
#include <string>
#include "Eva/Skeleton.h"
#include "Game/Common/ModelResourceBase.h"

namespace XG {
namespace Game {
namespace Common {

// The functors ModelResourceBase::GetFunctor answers.
typedef DynToon::DynToonLightApplyingMCbFunctor<14> ToonLightFunctor;
typedef SceneMaterialParameterApplyingMCbFunctor SubBufferFunctor;

// The entry of a costume file that describes an attached model. The paths are
// offsets from the entry, 0 for none. GUESS: names.
struct AttachModelData {
    enum {
        FLAG_SHARE_TOON = 1 << 0,  // uses the toon texture and flags of the part it is attached to
        FLAG_TOON_OF_TEXTURE = 1 << 1,  // the toon textures lie beside the textures, not beside the model
        FLAG_SINGLE_LOD = 1 << 2,
    };

    const char* GetPath(unsigned int offset) const { return offset ? reinterpret_cast<const char*>(this) + offset : nullptr; }

    int m_unk00;
    short m_toon_cluster;        // +0x04
    short m_unk06;
    int m_unk08[4];
    unsigned int m_flags;        // +0x18
    int m_unk1c;                 // +0x1c
    int m_unk20;                 // +0x20
    char m_name[4];              // +0x24
    unsigned int m_model;        // +0x28
    unsigned int m_material;     // +0x2c
    unsigned int m_texture;      // +0x30
    unsigned int m_animation;    // +0x34
    unsigned int m_node_name;    // +0x38
    unsigned int m_physics;      // +0x3c
    int m_unk40[2];              // the entries of a ModelPartData lie 0x48 bytes apart
};

// The resource of an attached model. Keeps one skeleton per level of detail.
class AttachResource : public ModelResourceBase {
public:
    AttachResource();                                        // 0x14029ab70
    virtual ~AttachResource() { AttachResource::Release(); }  // deleting: 0x14029ad40
    virtual void Release() {                                 // [1] 0x14029b540
        ModelResourceBase::Release();
        for (int i = 0; i < 4; ++i) DeleteSkeleton(i);
        m_node_name.clear();
        m_flags = 0;
        m_controller = nullptr;
        m_unk218 = 0;
    }
    virtual void ReleaseLod(int lod);                        // [2] 0x14029b600
    virtual DynToon::DynToonRUController* GetController();   // [6] 0x14029ae90
    virtual void SetToonFlags(const ToonFlags& flags);       // [7] 0x14029ae20
    virtual void OnLoaded();                                 // [8] 0x14029b670

    unsigned int GetFlags();                // 0x14029ae70
    int GetUnknownAE80();                   // 0x14029ae80
    const char* GetNodeName();              // 0x14029aeb0
    const void* GetPhysicsData();           // 0x14029aed0
    Eva::Skeleton* GetSkeleton();           // 0x14029aee0
    // Requests the files of a model. With a controller the model shares the
    // toon texture of another one.
    void Load(const AttachModelData* data, int unk21c, int quality, DynToon::DynToonRUController* controller,
              const ToonFlags* flags, int request_flags);  // 0x14029aef0
    void ChangeQuality(const AttachModelData* data, int quality, const ToonFlags* flags,
                       int request_flags);  // 0x14029b480

private:
    enum FileIndex { FILE_SKELETON, FILE_MODEL, FILE_MATERIAL, FILE_ANIMATION, FILE_PHYSICS, FILE_NUM };

    int RequestModel(const AttachModelData* data, int lod, int toon, const ToonFlags* flags,
                     int request_flags);  // 0x14029b760
    void DeleteSkeleton(int lod) {
        if (m_skeletons[lod] != nullptr) {
            delete m_skeletons[lod];
            m_skeletons[lod] = nullptr;
        }
    }

    Eva::Skeleton* m_skeletons[4];                // +0x1c8
    std::string m_node_name;                      // +0x1e8 where the model is attached
    unsigned int m_flags;                         // +0x208 AttachModelData::m_flags
    DynToon::DynToonRUController* m_controller;   // +0x210 not owned
    int m_unk218;                                 // +0x218 not 0: ReleaseLod does nothing
    int m_unk21c;                                 // +0x21c
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
