#pragma once
#include <bitset>
#include <list>
#include <string>
#include <vector>
#include "DynToon/DynToonMCbFunctors.h"
#include "DynToon/DynToonRUController.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMath.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/TextureResource.h"

namespace XG {
namespace Eva {
class AnimationSequencer;
class EmMaterialContainer;
class Model;
}  // namespace Eva

namespace Game {
namespace Common {

class CharaMaterialController;

// Level of detail of the models. GUESS: names, from the callers.
const char* GetLodSuffix(int lod);          // 0x14029f000 "", "_LOD01", ...
int GetLodOfQuality(int quality);           // 0x14029f020
int GetToonOfQuality(int quality, int lod);  // 0x14029f050, bit 0: simplified toon rendering

// How the toon shader draws a model. GUESS: names.
struct ToonFlags {
    ToonFlags() : bits(), m_unk04(0), m_unk08(0) {}
    void Set(int bit) { bits.set(bit); }

    std::bitset<14> bits;
    int m_unk04;
    int m_unk08;
};

// Hands the draw parameters of a character sub buffer to the scene while a
// material is applied. Name from the RTTI.
class SceneMaterialParameterApplyingMCbFunctor : public Eva::IEmMaterialCallbackFunctor {
public:
    SceneMaterialParameterApplyingMCbFunctor() : m_value(-1), m_index(-1) {}
    virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
    virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id);

    int m_value;  // +0x08
    int m_index;  // +0x0c index of the sub buffer, -1: none
};

// Registered with a material as one callback, calls a list of functors.
// Name from the RTTI.
class MaterialCallbackCaller : public Eva::IEmMaterialCallbackFunctor {
public:
    MaterialCallbackCaller() {}                      // 0x14029d990
    virtual ~MaterialCallbackCaller() {}            // 0x14029dad0 leaves owned functors alone
    virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
    virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id);

    void Add(Eva::IEmMaterialCallbackFunctor* functor, int owned) {  // 0x14029e090
        if (functor != nullptr) {
            Entry entry = {functor, owned};
            m_entries.push_back(entry);
        }
    }
    void Remove(Eva::IEmMaterialCallbackFunctor* functor) {
        for (std::vector<Entry>::iterator it = m_entries.begin(); it != m_entries.end(); ++it) {
            if (functor == it->functor) {
                it->Release();
                m_entries.erase(it);
                return;
            }
        }
    }
    void Clear() {
        for (std::vector<Entry>::iterator it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
            it->Release();
        }
        m_entries.clear();
    }
    Eva::IEmMaterialCallbackFunctor* Get(unsigned int index) const {
        return index < m_entries.size() ? m_entries[index].functor : nullptr;
    }

private:
    struct Entry {
        void Release() {
            if (owned && functor != nullptr) delete functor;
        }

        Eva::IEmMaterialCallbackFunctor* functor;
        int owned;  // +0x08 the caller deletes the functor
    };

    std::vector<Entry> m_entries;  // +0x08
};

// The files, textures, materials and animations of one model, plus the
// callbacks that feed the toon shader while its materials are applied. Base
// of AttachResource and ModelPartResource. The name comes from the RTTI,
// the member names are guesses.
class ModelResourceBase {
public:
    enum FunctorIndex { FUNCTOR_LIGHT, FUNCTOR_SUB_BUFFER };
    enum LoadState { STATE_NONE, STATE_LOADING, STATE_READY };

    explicit ModelResourceBase(int file_count);              // 0x14029d9b0
    virtual ~ModelResourceBase() = 0;                        // 0x14029db00
    virtual void Release();                                  // [1] 0x14029e420
    virtual void ReleaseLod(int lod) {}                      // [2] empty (folded)
    virtual void AttachToon();                               // [3] 0x14029dd90
    virtual void DetachToon();                               // [4] 0x14029e020
    virtual void Update();                                   // [5] 0x14029df10
    virtual DynToon::DynToonRUController* GetController();   // [6] 0x14029df80
    virtual void SetToonFlags(const ToonFlags& flags);       // [7] 0x14029de70
    virtual void OnLoaded() = 0;                             // [8]
    virtual int IsLoaded();                                  // [9] 0x14029e5e0

    Eva::AnimationSequencer* GetSequencer();                 // 0x14029df60
    const ToonFlags* GetToonFlags();                         // 0x14029df70
    int GetUnknownDF90();                                    // 0x14029df90
    int GetUnknownDFA0();                                    // 0x14029dfa0 the level of detail
    Eva::IEmMaterialCallbackFunctor* GetFunctor(int index);  // 0x14029dfb0 FunctorIndex
    int GetUnknownE000();                                    // 0x14029e000
    int GetDefaultCluster();                                 // 0x14029e010
    int IsReady();                                           // 0x14029e060
    int HasExtraData();                                      // 0x14029e080
    void ReplaceToonController(Eva::Model* model, DynToon::DynToonRUController* controller);  // 0x14029e0e0
    void ResetToonFlags();                                   // 0x14029e370
    void SetExtraData(int enable, void* a, void* b, void* c);  // 0x14029e3d0
    void SetupModel(Eva::Model* model, unsigned int material_file, unsigned int animation_file);  // 0x14029e630

protected:
    // GUESS: names, from the callers.
    void SetDefaultToonFlags(int toon, int unk);             // 0x14029ea30
    int BuildFilePath(std::string* path, const char* name, const char* file);  // 0x14029ea80, 0: no file
    // Builds the path of a numbered file from the name and a body part. 0: no file
    int BuildNumberedFilePath(std::string* path, const char* name, int number, int part);  // 0x14029ede0
    void ClearCustomProfile();

    Battle::CharacterFileTable m_files;            // +0x008
    TextureResource m_texture;                     // +0x028 the textures of the materials
    Eva::EmMaterialContainer* m_materials;         // +0x070
    Eva::AnimationSequencer* m_sequencer;          // +0x078
    CharaMaterialController* m_material_controller;  // +0x080
    TextureResource m_toon_texture;                // +0x088
    DynToon::DynToonRUController m_toon_controller;  // +0x0d0
    int m_lod;                                     // +0x0e8 level of detail, 0 to 3
    int m_toon_simplified;                         // +0x0ec PrepareToonRenderingUnit's option
    ToonFlags m_toon_flags;                        // +0x0f0
    int m_default_profile;                         // +0x0fc of m_toon_flags, -1: none
    int m_custom_profile;                          // +0x100 of SetToonFlags, -1: none
    int m_default_cluster;                         // +0x104
    int m_unk108;                                  // +0x108
    int m_unk10c;                                  // +0x10c
    int m_state;                                   // +0x110 LoadState
    MaterialCallbackCaller m_callers[4];           // +0x118 by EmMaterialCallbackId; only [1] is used here
    int m_has_extra_data;                          // +0x198
    void* m_extra_data0;                           // +0x1a0 GUESS: pointers, not owned
    void* m_extra_data1;                           // +0x1a8
    void* m_extra_data2;                           // +0x1b0
    std::list<Eva::IEmMaterialCallbackFunctor*> m_functors;  // +0x1b8 owned; toon texture, light, sub buffer
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
