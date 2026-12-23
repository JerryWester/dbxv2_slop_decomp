#pragma once
#include <list>
#include "Game/Common/ModelPartResource.h"

namespace XG {
namespace Eva {
class Skeleton;
}

namespace Game {
namespace Common {

// The entry of a costume file with the body parts of one costume. The offsets
// count from the entry, 0 for none. GUESS: names.
struct ModelPartSetData {
    const unsigned int* GetOffsets() const {
        return m_parts ? reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + m_parts) : nullptr;
    }
    const ModelPartData* GetPart(unsigned int index) const {
        if (index >= m_part_num) return nullptr;
        const unsigned int offset = GetOffsets()[index];
        return offset ? reinterpret_cast<const ModelPartData*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    unsigned char m_unk00[0x14];
    unsigned short m_part_num;  // +0x14
    unsigned short m_unk16;
    unsigned int m_parts;       // +0x18 offset of the offsets of the ModelPartData
};

// The resources of one costume: a model for each body part and the models
// attached to the character as a whole. GUESS: all names.
class ModelPartSet {
public:
    enum { PART_NUM = 10 };

    ModelPartSet();   // 0x14029cf00
    ~ModelPartSet();  // 0x14029cf50

    void RegisterModels(Eva::Skeleton* skeleton);  // 0x14029cfc0
    // `shown` is the array of the PART_NUM parts that the character shows now;
    // parts of this set take their place in it.
    void Show(ModelPartResource** shown);          // 0x14029d020
    // The same for one part, -1 for all, if it can take over the model of the
    // part that is shown. With `keep_own` it shows its own model.
    void ShowReplaced(ModelPartResource** shown, int part, int keep_own);  // 0x14029d0c0
    void Update();                                 // 0x14029d180
    // Adds the attached models of the set to the list.
    int GetAttachments(std::list<AttachResource*>* attachments);  // 0x14029d1f0
    ModelPartResource* GetPart(unsigned int part);  // 0x14029d2a0
    int IsReady();                                 // 0x14029d2b0
    void Load(const ModelPartSetData* data, int quality, int request_flags);           // 0x14029d350
    void AddAttachment(const AttachModelData* data, int unk21c, int quality, DynToon::DynToonRUController* controller,
                       const ToonFlags* flags, int request_flags);                    // 0x14029d470
    void ChangeQuality(const ModelPartSetData* data, int quality, int request_flags);  // 0x14029d580
    void LoadPart(int part, const ModelPartData* data, int quality, int request_flags);           // 0x14029d6e0
    void ChangePartQuality(int part, const ModelPartData* data, int quality, int request_flags);  // 0x14029d790
    void Clear();                                  // 0x14029d850
    void ReleaseLod(int lod);                      // 0x14029d910

private:
    friend struct CharaResourceBase;  // the materials of all parts, 0x14027abd0 and 0x14027ad60

    ModelPartResource* m_parts[PART_NUM];      // +0x00 owned
    std::list<AttachResource*> m_attachments;  // +0x50 owned
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
