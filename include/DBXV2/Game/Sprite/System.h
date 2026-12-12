#pragma once
#include "XG/Singleton.h"
#include "Eva/Sfix.h"
#include "Eva/EmMath.h"
#include <vector>

namespace XG { namespace Eva {
class IEmSpriteNode;
class IEmSpriteBatch;
class EmDrawContext;
}}
namespace XG { namespace Game { namespace Sprite {
// RTTI and the startup allocation establish the Singleton base and 0x28 extent.
class System : public Singleton<System> {
public:
    System();
    ~System() override;
    void Clear();
    static void DrawQueued(Eva::EmDrawContext* context);
    static void QueueNode(Eva::IEmSpriteNode* node);
private:
    std::vector<Eva::IEmSpriteNode*> m_nodes; // +0x08; released by Clear
    Eva::IEmSpriteBatch* m_batch;            // +0x20; Uninstantiate on destruction
};
static_assert(sizeof(System) == 0x28, "native allocation extent");

class Sprite;
typedef Eva::Sfix<Eva::SfixPolicy64> Fix;
// Names remain address based until the original query API is identified.
Fix sub_140366050(Fix current, float minimum, float delta, Fix maximum, int wrap, float rate);
void sub_140365b30(Eva::EmVector* position, Eva::EmColor* color, float* scale, float* origin,
                  const Sprite* sprite, int index, float positionFrame, float colorFrame, float scaleFrame);
void sub_140366110(Eva::EmVector* position, Eva::EmColor* color, float* scale, unsigned char* tint,
                  void* node, Fix positionFrame, Fix colorFrame, Fix scaleFrame, int recursive);
void sub_140365d00(Eva::EmVector* position, Eva::EmColor* color, Eva::EmVector* scale, unsigned char* tint,
                  const Sprite* sprite, int index, float positionFrame, float colorFrame, float scaleFrame, int recursive);
void sub_140365f40(Eva::EmVector* position, Eva::EmColor* color, Eva::EmVector* scale, unsigned char* tint,
                  const Sprite* sprite, int index, int recursive);
void sub_140365e20(Eva::EmVector* rectangle, const Sprite* sprite, int index, float frame, int child);
Eva::EmVector* sub_140365900(Eva::EmVector* output, const Eva::EmVector* point,
                            const Eva::EmMatrix* right, const Eva::EmMatrix* left);
}}}
