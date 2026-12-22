#pragma once

namespace XG {
namespace Game {
namespace Pe {

// Layout of the file the screen effects are read from. GUESS: all names.

// The values of a shape or a particle at one frame.
struct KeyFrame {
    unsigned short frame;   // 0x00
    unsigned short unk02;
    float values[11];       // 0x04
};
static_assert(sizeof(KeyFrame) == 0x30, "Pe::KeyFrame size");

struct ShapeData {
    enum { TYPE_RING = 0, TYPE_WAVE = 1 };

    const KeyFrame* GetKeys() const {
        if (key_offset == 0) {
            return nullptr;
        }
        return reinterpret_cast<const KeyFrame*>(reinterpret_cast<const char*>(this) + key_offset);
    }

    int unk00;
    unsigned short start;       // 0x04
    unsigned short end;         // 0x06
    short length;               // 0x08 in frames
    signed char type;           // 0x0a
    signed char blend;          // 0x0b
    float unk0c[3];
    float depth;                // 0x18 towards the camera
    float unk1c[3];
    unsigned short unk28;
    unsigned short key_count;   // 0x2a
    unsigned int key_offset;    // 0x2c
};
static_assert(sizeof(ShapeData) == 0x30, "Pe::ShapeData size");

struct EmitterData {
    const KeyFrame* GetKeys() const {
        if (key_offset == 0) {
            return nullptr;
        }
        return reinterpret_cast<const KeyFrame*>(reinterpret_cast<const char*>(this) + key_offset);
    }

    int unk00;
    unsigned short start;       // 0x04
    unsigned short end;         // 0x06
    short length;               // 0x08 life of a particle in frames
    unsigned short rate;        // 0x0a particles in every frame
    float height;               // 0x0c
    float height_range;         // 0x10
    float speed;                // 0x14
    float speed_range;          // 0x18
    float radius;               // 0x1c
    float depth;                // 0x20 towards the camera
    unsigned int unk24;
    unsigned short unk28;
    unsigned short key_count;   // 0x2a
    unsigned int key_offset;    // 0x2c
};
static_assert(sizeof(EmitterData) == 0x30, "Pe::EmitterData size");

struct EffectData {
    enum { FLAG_LOOP = 1, FLAG_FOLLOW = 2 };

    unsigned int flags;         // 0x00
    short length;               // 0x04 in frames
    unsigned short unk06;
    unsigned short priority;    // 0x08
};

struct EffectFile {
    const EffectData* GetEffect(unsigned int id) const {
        if (offset_table != 0 && id < count) {
            const unsigned int offset =
                reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + offset_table)[id];
            if (offset != 0) {
                return reinterpret_cast<const EffectData*>(reinterpret_cast<const char*>(this) + offset);
            }
        }
        return nullptr;
    }

    unsigned char unk00[0x12];
    unsigned short count;       // 0x12
    unsigned int offset_table;  // 0x14
};

}  // namespace Pe
}  // namespace Game
}  // namespace XG
