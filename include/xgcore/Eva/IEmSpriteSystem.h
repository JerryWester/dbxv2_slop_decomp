#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmSpriteTransform3D;

class IEmSpriteAction;
class IEmSpriteFunction;
struct EmMatrix;

// Screen area sprites are laid out in.
struct EmSpriteScreen {
    float width;   // 0x00
    float height;  // 0x04
    float x;       // 0x08
    float y;       // 0x0c
};

// Rectangle of the screen the sprites were authored for; nodes can be placed
// from its edges instead (see EmSpriteWork::m_origins).
struct EmSpriteLayoutRect {
    float x;       // 0x00
    float y;       // 0x04
    float width;   // 0x08
    float height;  // 0x0c
};

// Depth state while sprites are drawn.
struct EmSpriteZBuffer {
    int enable;         // 0x00
    int write;          // 0x04
    unsigned int func;  // 0x08: EmCmpType
};

// Pool sizes of the system.
struct EmSpriteSystemDesc {
    unsigned int action_count;       // 0x00
    unsigned int node_count;         // 0x04
    unsigned int batch_entry_count;  // 0x08
    unsigned int draw_queue_count;   // 0x0c
    unsigned int accum_count;        // 0x10
    unsigned int function_count;     // 0x14
};

struct EmSpriteSystemInfo {
    EmSpriteSystemDesc capacity;    // 0x00
    unsigned int used_actions;      // 0x18
    unsigned int used_nodes;        // 0x1c
    unsigned int used_entries;      // 0x20
};

// Owns the pools and the shared state of the sprite code. The slot order is
// the exported table's (0x18034f618, 26 slots, then the destructor); names are
// GUESSES.
class XGCORE_API IEmSpriteSystem {
public:
    IEmSpriteSystem(const IEmSpriteSystem& other);
    static IEmSpriteSystem* GetInstance();
    static IEmSpriteSystem* Instantiate(const char* name, int line, const char* file);

    virtual void Uninstantiate() = 0;                                         // 0
    virtual int Initialize(const EmSpriteSystemDesc* desc) = 0;               // 1
    virtual void Finalize() = 0;                                              // 2
    virtual int IsInitialized() const = 0;                                    // 3
    virtual const EmMatrix& GetMatrix() const = 0;                            // 4
    virtual void GetScreen(EmSpriteScreen* screen) const = 0;                 // 5
    virtual void GetLayoutRect(EmSpriteLayoutRect* rect) const = 0;           // 6
    virtual float GetStepScale() const = 0;                                   // 7
    virtual int GetDefaultTechnique(int slot) = 0;                            // 8
    virtual void GetZBufferState(EmSpriteZBuffer* state) const = 0;           // 9
    virtual void GetInfo(EmSpriteSystemInfo* info) const = 0;                 // 10
    virtual IEmSpriteFunction* FindFunction(int id) = 0;                      // 11
    virtual const IEmSpriteFunction* FindFunctionConst(int id) const = 0;     // 12
    virtual int IsTransform3DEnable() = 0;                                    // 13
    virtual EmSpriteTransform3D* GetTransform3D() = 0;                        // 14
    virtual void SetMatrix(const EmMatrix& matrix) = 0;                       // 15
    virtual void SetScreen(const EmSpriteScreen* screen) = 0;                 // 16
    virtual void SetLayoutRect(const EmSpriteLayoutRect* rect) = 0;           // 17
    virtual void SetStepScale(float scale) = 0;                               // 18
    virtual void SetDefaultTechniqueByName(const char* name, int slot) = 0;   // 19
    virtual void SetDefaultTechnique(int technique, int slot) = 0;            // 20
    virtual void SetZBufferState(const EmSpriteZBuffer* state) = 0;           // 21
    virtual void SetFunction(int id, IEmSpriteFunction* function) = 0;        // 22
    virtual void SetTransform3DEnable(int enable) = 0;                        // 23
    virtual void SetTransform3D(const EmSpriteTransform3D& transform) = 0;    // 24
    virtual IEmSpriteAction* GetPooledAction(unsigned int index) = 0;         // 25

protected:
    IEmSpriteSystem() {}
    virtual ~IEmSpriteSystem();
};

}  // namespace Eva
}  // namespace XG
