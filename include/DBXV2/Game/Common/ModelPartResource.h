#pragma once
#include <list>
#include "Game/Common/AttachResource.h"

namespace XG {
namespace Game {
namespace Common {

struct CharaResourceBase;

// The entry of a costume file that describes one body part and the models
// attached to it. The paths are offsets from the entry, 0 for none. Files
// without a path are found by their number. GUESS: names.
struct ModelPartData {
    enum {
        FLAG_TOON_OF_TEXTURE = 1 << 1,  // as in AttachModelData
    };

    const char* GetPath(unsigned int offset) const { return offset ? reinterpret_cast<const char*>(this) + offset : nullptr; }
    const AttachModelData* GetAttachment(unsigned int index) const {
        if (index >= m_attachment_num) return nullptr;
        const unsigned int offset = m_attachments + index * sizeof(AttachModelData);
        return offset ? reinterpret_cast<const AttachModelData*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    short m_model_number;             // +0x00
    short m_texture_number;           // +0x02
    short m_toon_cluster;             // +0x04
    short m_unk06;
    int m_unk08[2];
    short m_toon_color_method;        // +0x10 TRUColorCustomizeMethod
    short m_unk12;
    int m_unk14;
    unsigned int m_flags;             // +0x18
    int m_unk1c;                      // +0x1c
    int m_unk20;                      // +0x20
    float m_unk24[4];                 // +0x24
    char m_name[4];                   // +0x34
    unsigned int m_model;             // +0x38
    unsigned int m_material;          // +0x3c
    unsigned int m_texture;           // +0x40
    unsigned int m_animation;         // +0x44
    short m_unk48;
    unsigned short m_attachment_num;  // +0x4a
    unsigned int m_attachments;       // +0x4c offset of the AttachModelData
};

// The resource of one body part of a character: one model per level of detail
// and the resources of the attached models. Class name from the RTTI, the
// other names are guesses.
class ModelPartResource : public ModelResourceBase {
public:
    ModelPartResource();                                           // 0x14029ba20
    virtual ~ModelPartResource() { ModelPartResource::Release(); }  // deleting: 0x14029bc30
    virtual void Release() {                                       // [1] 0x14029cc50
        ModelResourceBase::Release();
        for (int i = 0; i < 4; ++i) DeleteModel(i);
        memset(m_unk204, 0, sizeof(m_unk204));
        for (AttachResource* attachment : m_attachments) {
            if (attachment != nullptr) {
                attachment->Release();
                delete attachment;
            }
        }
        m_attachments.clear();
        m_flags = 0;
        m_unk214 = 0;
    }
    virtual void ReleaseLod(int lod);                              // [2] 0x14029cd70
    virtual void AttachToon();                                     // [3] 0x14029bd80
    virtual void DetachToon();                                     // [4] 0x14029c0e0
    virtual void Update();                                         // [5] 0x14029bf70
    virtual void SetToonFlags(const ToonFlags& flags);             // [7] 0x14029bea0
    virtual void OnLoaded();                                       // [8] 0x14029ce70
    virtual int IsLoaded();                                        // [9] 0x14029ce10

    // Shows the model, materials and textures of another part until
    // RestoreModel.
    void ReplaceModel(const ModelPartResource* other);             // 0x14029bee0
    int CanReplaceModel(const ModelPartResource* other) const;     // 0x14029bf50
    void RestoreModel();                                           // 0x14029cbd0
    int GetAttachments(std::list<AttachResource*>* attachments);   // 0x14029c000
    float GetUnknownC0C0(int index);                               // 0x14029c0c0
    unsigned int GetFlags();                                       // 0x14029c0d0
    Eva::Model* GetModel();                                        // 0x14029aee0, folded with AttachResource::GetSkeleton
    void Load(int chara, const ModelPartData* data, int quality, int request_flags);           // 0x14029c130
    void ChangeQuality(int chara, const ModelPartData* data, int quality, int request_flags);  // 0x14029c8a0

private:
    friend struct CharaResourceBase;  // GUESS: it reads m_attachments directly

    enum FileIndex { FILE_MODEL, FILE_MATERIAL, FILE_ANIMATION, FILE_NUM };
    enum {
        QUALITY_NO_MODEL = 1 << 6,  // GUESS: the model file is not requested
    };

    void DeleteModel(int lod) {
        if (m_models[lod] != nullptr) {
            delete m_models[lod];
            m_models[lod] = nullptr;
        }
    }

    Eva::Model* m_models[4];                  // +0x1c8
    DynToon::TRUColorCustomizeMethod m_toon_color_method;  // +0x1e8
    std::list<AttachResource*> m_attachments;  // +0x1f0 owned
    unsigned int m_flags;                     // +0x200 ModelPartData::m_flags
    float m_unk204[4];                        // +0x204
    int m_unk214;                             // +0x214 not 0: ReleaseLod keeps the model
    int m_model_number;                       // +0x218
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
