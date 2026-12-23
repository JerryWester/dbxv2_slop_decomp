#pragma once
#include <stddef.h>
#include "Eva/EmMath.h"
#include "Game/Battle/CharacterFileTable.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmMaterialContainer;
class EmObject;
class EmTextureContainer;
}  // namespace Eva

namespace Game {
namespace Battle {

// A model made from three files: the object, its textures and its materials.
// GUESS: names; no RTTI.
class ModelFiles {
public:
    enum { FILE_OBJECT = 0, FILE_TEXTURES = 1, FILE_MATERIALS = 2 };

    ~ModelFiles();                            // 0x1401dae20
    void Create();                            // 0x1401dae90
    void Draw(Eva::EmDrawContext* context);   // 0x1401dafc0
    int IsReady() const;                      // 0x1401db030, folded with others
    Eva::EmObject* GetModel() const;          // 0x140022660, folded with others

private:
    CharacterFileTable m_files;               // +0x00
    Eva::EmObject* m_object;                  // +0x20
    Eva::EmMaterialContainer* m_materials;    // +0x28
    Eva::EmTextureContainer* m_textures;      // +0x30
};
static_assert(sizeof(ModelFiles) == 0x38, "ModelFiles size");

// The model with a place in the world. GUESS: names; no RTTI. Its functions lie
// between HudSub_13 and HudOverLimit and are called by functions of the battle
// display only; which object holds it is not known.
class HudModel : public ModelFiles {
public:
    enum { FLAG_VISIBLE = 1 };

    ~HudModel();                                    // 0x1401daa60
    void Create();                                  // 0x1401daa70
    void Draw(Eva::EmDrawContext* context);         // 0x1401daa80
    int IsReady() const;                            // 0x1401dadc0
    void SetFlags(unsigned int flags, int enable);  // 0x1401dadd0
    void SetRotation(const Eva::EmVector& rotation);  // 0x1401dadf0
    void SetScale(const Eva::EmVector& scale);        // 0x1401dae00, folded with others
    void Update(float frame);                         // 0x1401dae10, empty, folded with others

private:
    unsigned int m_flags;      // +0x38
    Eva::EmVector m_position;  // +0x40
    Eva::EmVector m_rotation;  // +0x50 a quaternion
    Eva::EmVector m_scale;     // +0x60
};
static_assert(sizeof(HudModel) == 0x70, "HudModel size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
