#pragma once
#include <string>
#include "Eva/EmMath.h"

namespace XG {

// What a map says about one of its sounds. GUESS: names of the members, from
// their use in MapSoundSource.
struct MapSoundParam {
    enum Shape { kShape_Sphere = 0, kShape_Plane = 1 };

    MapSoundParam() {
        position = Eva::EmMathConst::vZero;
        direction = Eva::EmMathConst::vZero;
        volume = 1.0f;
        unknown24 = 0.0f;
        near_distance = 30.0f;
        far_distance = 50.0f;
        inner_angle = 3.141592f;
        outer_angle = 3.141592f;
        unknown38 = 0.0f;
        unknown3c = 0;
        unknown40 = 0;
        name.erase();
        type = 0;
        shape = 0;
        unknown70 = 0;
    }

    Eva::EmVector position;   // +0x00
    Eva::EmVector direction;  // +0x10
    float volume;             // +0x20
    float unknown24;          // +0x24
    float near_distance;      // +0x28, full volume up to here
    float far_distance;       // +0x2c, 0: heard everywhere
    float inner_angle;        // +0x30
    float outer_angle;        // +0x34
    float unknown38;          // +0x38
    int unknown3c;            // +0x3c
    long long unknown40;      // +0x40
    std::string name;         // +0x48
    int type;                 // +0x68, 1 sets kFlag_Type1
    unsigned int shape;       // +0x6c, only the lowest bit is used
    int unknown70;            // +0x70
};
static_assert(sizeof(MapSoundParam) == 0x80, "MapSoundParam");

// The two things a sound can follow. Only the position in their world matrix is
// used. GUESS: names.
struct MapSoundOwner {
    unsigned char unknown00[0xd0];
    Eva::EmVector position;  // +0xd0
};

struct MapSoundNode {
    const MapSoundOwner* owner;  // +0x00
    unsigned char unknown08[0x178];
    Eva::EmVector position;  // +0x180
};

class MapSoundSourceLayoutFixer {
public:
    virtual ~MapSoundSourceLayoutFixer() {}  // 0x140341250
};

// A sound placed in a map. GUESS: names of the members and virtual functions.
class MapSoundSource : public MapSoundSourceLayoutFixer {
public:
    enum Flag {
        kFlag_Active = 0x1,
        kFlag_PositionSet = 0x2,
        kFlag_Moved = 0x4,
        kFlag_Unknown8 = 0x8,
        kFlag_Type1 = 0x10,
    };

    MapSoundSource();            // 0x140341100
    ~MapSoundSource() override;  // 0x1403411f0; the deleting destructor 0x140266d60 is in the battle stage file

    virtual void Clear();  // 0x140341290
    virtual void SetSound(void* sound, const MapSoundParam& param, const MapSoundOwner* owner,
                          const MapSoundNode* node);  // 0x1403413f0
    virtual void SetName(const std::string& name, const MapSoundParam& param, const MapSoundOwner* owner,
                         const MapSoundNode* node);  // 0x140341390
    virtual void SetParam(const MapSoundParam& param, const MapSoundOwner* owner, const MapSoundNode* node);  // 0x140341430
    virtual int UpdatePosition();                                // 0x1403415b0, always 1
    virtual float GetVolume(const Eva::EmVector& listener) const;  // 0x1403412b0
    virtual void UpdateVolume(const Eva::EmVector& listener);      // 0x140341570

private:
    std::string m_name;            // +0x08
    void* m_sound;                 // +0x28
    unsigned int m_flags;          // +0x30
    int m_handle;                  // +0x34
    float m_volume;                // +0x38
    MapSoundParam m_param;         // +0x40
    const MapSoundOwner* m_owner;  // +0xc0
    const MapSoundNode* m_node;    // +0xc8
};
static_assert(sizeof(MapSoundSource) == 0xd0, "MapSoundSource");

}  // namespace XG
