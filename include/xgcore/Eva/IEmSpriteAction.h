#pragma once
#include "XG/Api.h"
#include "Eva/EmSprite.h"
#include "Eva/EmSpriteHeader.h"
#include "Eva/EmSpriteUserWork.h"

namespace XG {
namespace Eva {

class EmTextureContainer;

// Values the action's nine animation tracks produce. Every key value is 32
// bytes, except the collision track (48). Names are GUESSES from how the
// concrete action applies them. The trans, motion and material records are
// full views of the storage EMS_VALUE (EmSprite.h) overlays; their prefixes
// are EMS_TRANS, EMS_MOTION and EMS_MATERIAL.
struct EMS_ACTION_TRANS {
    EmTuple translate;   // 0x00 (w = 1)
    EmTuple reserved;    // 0x10
};

struct EMS_ACTION_MOTION {
    float trans_scale_x;  // 0x00
    float trans_scale_y;  // 0x04
    float scale_x;        // 0x08
    float scale_y;        // 0x0c
    float rotate;         // 0x10 (degrees)
    float reserved[3];    // 0x14
};

// Texture cell: which texture, its sampler flags and the UV rectangle.
struct EMS_ACTION_CELL {
    int texture;           // 0x00: index in the texture container, -1 for none
    unsigned int address;  // 0x04: 1 clamps v, 2 clamps u
    float unk08;           // 0x08
    unsigned int filter;   // 0x0c: 1 point mag, 2 point min
    EMS_RECT uv;           // 0x10: pixels, normalized by the texture size
};

struct EMS_ACTION_MATERIAL {
    EmColor color;     // 0x00
    EmColor32 fade;    // 0x10
    int blend;         // 0x14: EMS_BLEND
    float reserved[2]; // 0x18
};

// Corner colors 1 to 3 and the alpha test, stored after the material keys in
// newer files.
struct EMS_ACTION_MATERIAL_EX {
    EmColor color[3];         // 0x00
    int alpha_test_enable;    // 0x30
    int alpha_test_value;     // 0x34
    float reserved[2];        // 0x38
};

struct EMS_ACTION_FUNCTION {
    EMS_FUNCTION function;  // 0x00
    float reserved[4];      // 0x10
};

struct EMS_ACTION_COLLISION {
    unsigned int type;   // 0x00
    unsigned int unk04;  // 0x04
    float reserved[2];   // 0x08
    EmTuple rect;        // 0x10
    EmTuple circle;      // 0x20
};

// A sprite action: an animated quad driven by the action record of an EMS
// file. The game only sees this interface; the sprite system pools one
// concrete class (no RTTI). Method names are GUESSES; the slot order is the
// exported table's.
class XGCORE_API IEmSpriteAction {
public:
    typedef Sfix<SfixPolicy64> Fix;

    IEmSpriteAction(const IEmSpriteAction& other);

    static IEmSpriteAction* Instantiate(const char* name, int line, const char* file, const EMS_HEADER* header,
                                        int action_index, EmTextureContainer* textures);
    static IEmSpriteAction* Instantiate(const char* name, int line, const char* file, const EMS_HEADER* header,
                                        const char* action_name, EmTextureContainer* textures);

    virtual void Uninstantiate() = 0;                                   // 0
    virtual IEmSpriteAction* Clone() = 0;                               // 1
    virtual void Reset() = 0;                                           // 2
    virtual void Update() = 0;                                          // 3
    virtual void Draw(EmDrawContext* context) = 0;                      // 4
    virtual void SetUserData(int value, void* pointer) = 0;             // 5
    virtual int GetUserValue() const = 0;                               // 6
    virtual void* GetUserPointer() const = 0;                           // 7
    virtual EmSpriteControl* GetControl(int index) = 0;                 // 8
    virtual const EmSpriteControl* GetControlConst(int index) const = 0;  // 9
    virtual EmSpritePolygon* GetPolygon() = 0;                          // 10
    virtual const EmSpritePolygon* GetPolygonConst() const = 0;         // 11
    virtual EmSpriteContext* GetContext() = 0;                          // 12
    virtual const EmSpriteContext* GetContextConst() const = 0;         // 13
    virtual EmSpriteAccum* GetAccum() = 0;                              // 14
    virtual const EmSpriteAccum* GetAccumConst() const = 0;             // 15
    virtual EmSpriteUserWork* GetUserWork() = 0;                        // 16
    virtual const EmSpriteUserWork* GetUserWorkConst() const = 0;       // 17
    virtual EmSpriteCollision* GetCollision() = 0;                      // 18
    virtual const EmSpriteCollision* GetCollisionConst() const = 0;     // 19
    virtual const EMS_HEADER* GetHeader() const = 0;                    // 20
    virtual const void* GetRecord() const = 0;                          // 21
    virtual const char* GetName() const = 0;                            // 22
    virtual EmTextureContainer* GetTextureContainer() const = 0;        // 23
    virtual int InitializeByName(const char* name, const EMS_HEADER* header) = 0;  // 24
    virtual int Initialize(int index, const EMS_HEADER* header) = 0;    // 25
    virtual void SetTextureContainer(EmTextureContainer* textures) = 0;  // 26
    virtual void SetTechniqueByName(const char* name, int slot) = 0;    // 27
    virtual void SetTechnique(int technique, int slot) = 0;             // 28
    virtual void AddFrameFix(const Fix& frame) = 0;                     // 29
    virtual void AddFrameInt(int frame) = 0;                            // 30
    virtual void AddFramePer(float per) = 0;                            // 31
    virtual void AddFrameFloat(float frame) = 0;                        // 32
    virtual void SetFrameFix(const Fix& frame) = 0;                     // 33
    virtual void SetFrameInt(int frame) = 0;                            // 34
    virtual void SetFramePer(float per) = 0;                            // 35
    virtual void SetFrameFloat(float frame) = 0;                        // 36
    virtual void SetStepFix(const Fix& step) = 0;                       // 37
    virtual void SetStepInt(int step) = 0;                              // 38
    virtual void SetStepCount(int count) = 0;                           // 39
    virtual void SetStepFloat(float step) = 0;                          // 40
    virtual int IsVisible() const = 0;                                  // 41
    virtual int IsLoop() const = 0;                                     // 42
    virtual int IsFinished() const = 0;                                 // 43
    virtual int IsFunctionActive() const = 0;                           // 44
    virtual unsigned int GetFlag() const = 0;                           // 45
    virtual void SetFlag(unsigned int flag, int on) = 0;                // 46
    virtual void OnFlag(unsigned int flag) = 0;                         // 47
    virtual void OffFlag(unsigned int flag) = 0;                        // 48
    virtual void Accumulate() = 0;                                      // 49
    virtual void GetTrans(EMS_ACTION_TRANS* out) const = 0;             // 50
    virtual void GetMotion(EMS_ACTION_MOTION* out) const = 0;           // 51
    virtual void GetCell(EMS_ACTION_CELL* out) const = 0;               // 52
    virtual void GetMaterial(EMS_ACTION_MATERIAL* out, EMS_ACTION_MATERIAL_EX* ex) const = 0;  // 53
    virtual void GetLocalTrans(EMS_ACTION_TRANS* out) const = 0;        // 54
    virtual void GetLocalMotion(EMS_ACTION_MOTION* out) const = 0;      // 55
    virtual void GetLocalMaterial(EMS_ACTION_MATERIAL* out, EMS_ACTION_MATERIAL_EX* ex) const = 0;  // 56
    virtual void GetFunction(EMS_ACTION_FUNCTION* out) const = 0;       // 57
    virtual void GetCollisionValue(EMS_ACTION_COLLISION* out) const = 0;  // 58
    virtual void SetHide(int on) = 0;                                   // 59

protected:
    IEmSpriteAction();
    virtual ~IEmSpriteAction();  // 60
};

}  // namespace Eva
}  // namespace XG
