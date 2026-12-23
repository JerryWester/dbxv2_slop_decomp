#pragma once
#include "XG/Api.h"
#include "Eva/EmArray.h"
#include "Eva/EmMaterial.h"

namespace XG {
namespace Eva {

enum EmResult : int;
struct EMM_HEADER;
struct EMM_TECHNIQUE_CONFIG_HEAD;
class IEmFile;

// Default priority is 0xfffff; a non-trivial constructor makes it return through memory.
union XGCORE_API EmMaterialPriority {
    EmMaterialPriority() : value(0xfffff) {}
    unsigned int value;
};

// A material slot whose technique can be swapped; m_variants[0] is the material as loaded.
class XGCORE_API EmEditMaterial {
public:
    EmEditMaterial(void* allocator);
    virtual void Uninstantiate();  // [0]
    virtual ~EmEditMaterial();     // [1]

    static EmEditMaterial* Instantiate(const char* file, int line, const char* name, void* allocator);

    EmResult Create(const char* name, const char* tech_name, int unk);
    EmResult Create(const char* name, unsigned int key_id, const void* key, unsigned int key_size, int unk);
    EmResult Create(const EMM_MATERIAL_INFO* info, int unk);
    EmResult Create(const EMM_MATERIAL_INFO* info, const EMM_TECHNIQUE_CONFIG_HEAD* tech_config, int unk);

    void EditTechnique(int technique);
    void EditTechniqueWithKey(unsigned int key_id, const void* key, unsigned int size);
    void ResetTechnique() { m_material = m_variants[0]; }
    void Release();
    void CopyMaterial(const EmMaterial* material);
    void ApplyMaterial(EmDrawContext* context, unsigned int flags);

    EmMaterial* m_material;              // 0x08
    EmPtrArray<EmMaterial> m_variants;   // 0x10
};

class XGCORE_API EmMaterialContainer {
    // The DLL exports no copy members.
    EmMaterialContainer(const EmMaterialContainer&) = delete;
    EmMaterialContainer& operator=(const EmMaterialContainer&) = delete;

public:
    class XGCORE_API IOnCreateCallback {
    public:
        virtual void vf00();
        virtual void OnCreate(EmMaterialContainer* container, const EMM_HEADER* header, const char* name);  // [1]
    };

    class XGCORE_API Impl {
        // The DLL exports no copy members.
        Impl(const Impl&) = delete;
        Impl& operator=(const Impl&) = delete;

    public:
        Impl();
        virtual ~Impl();

        static void Release(EmMaterialContainer* container);
        int AddRef();
        int SubRef();
        void ReleaseResource();

        static IOnCreateCallback* s_pCbOnCreate;

        EmMaterial* GetMaterial(int index) const {
            if (index < 0 || index >= (int)m_materials.m_count) return nullptr;
            return m_materials[index]->m_material;
        }

        long m_ref;                             // 0x08
        EmPtrArray<EmEditMaterial> m_materials; // 0x10
        void* m_unk20;
        void* m_unk28;
        void* m_unk30;
        unsigned int m_list_id;                 // 0x38
        void* m_file_info;                      // 0x40
    };

    EmMaterialContainer(void* data);
    virtual ~EmMaterialContainer();
    static EmMaterialContainer* Instantiate(const char* file, int line, const char* name, void* heap);
    void Uninstantiate();

    EmResult Create(const EMM_HEADER* header);
    EmResult Create(const EMM_HEADER* header, const char* name);
    EmResult Create(const IEmFile* file);
    EmResult CreateAddMaterial(const char* name, const char* technique_name);
    void Release();
    void Reserve(unsigned int capacity);

    int GetIndex(const char* name) const;
    const EmMaterial* GetMaterial(int index) const;
    EmMaterial* GetMaterial(int index);
    int GetSize() const;
    EmMaterialPriority GetPriorityUser(int index) const;
    int IsValidVertexFormat() const;
    void EditTechnique(int index, int technique);
    void EditTechniqueWithKey(int index, unsigned int key_id, const void* key, unsigned int size);
    void ResetTechnique(int index);
    void CopyMaterial(const EmMaterial* material);
    void ApplyMaterial(EmDrawContext* context, int index, unsigned int flags);

    Impl* m_impl;  // 0x08
};

#ifdef XGCORE_EXPORTS
// Expanded in other units (ColorFadeEngine::RegisterMaterialCallbacks, 0x180012250).
inline int EmMaterialContainer::GetSize() const { return m_impl->m_materials.m_count; }

inline const EmMaterial* EmMaterialContainer::GetMaterial(int index) const {
    if (index < 0 || index >= GetSize()) return nullptr;
    return m_impl->m_materials[index]->m_material;
}

inline EmMaterial* EmMaterialContainer::GetMaterial(int index) {
    if (index < 0 || index >= GetSize()) return nullptr;
    return m_impl->m_materials[index]->m_material;
}
#endif

class EmTechniqueContainer;

// The engine's shared material container (common materials by name).
class XGCORE_API EmCommonMaterial {
public:
    static EmMaterialContainer* GetInstance();
    static void Initialize();
    static EmResult Create(EmTechniqueContainer* techniques);
    static void Finalize();

private:
    friend class EmDrawContext;
    static EmMaterialContainer* s_pMC;
};

}  // namespace Eva
}  // namespace XG
