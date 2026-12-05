#pragma once
#include "XG/Api.h"
#include "Eva/Sfix.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {

// One key of a sprite animation. Names are GUESSES.
struct EMS_KEY {
    short frame;                  // 0x00
    unsigned short interpolation; // 0x02
};

// A packed 8-bit color (D3DCOLOR order).
struct XGCORE_API EmColor32 {
    EmColor32() {}
    EmColor32(const EmColor32& other) : value(other.value) {}
    EmColor32& operator=(const EmColor32& other) { value = other.value; return *this; }

    // Saturating per-channel adds. GUESS: names; both are out of line in the
    // original (one returns *this, one does not).
    EmColor32& operator+=(const EmColor32& other);
    void Add(const EmColor32& other);

    unsigned int GetR() const { return (value >> 16) & 0xff; }
    unsigned int GetG() const { return (value >> 8) & 0xff; }
    unsigned int GetB() const { return value & 0xff; }
    unsigned int GetA() const { return value >> 24; }
    void SetR(unsigned int v) { value &= 0xff00ffff; value |= v << 16; }
    void SetG(unsigned int v) { value &= 0xffff00ff; value |= v << 8; }
    void SetB(unsigned int v) { value &= 0xffffff00; value |= v; }
    void SetA(unsigned int v) { value &= 0x00ffffff; value |= v << 24; }

    unsigned int value;  // 0xAARRGGBB
};

// Sprite transform pieces. Field names are GUESSES from the setters.
struct EMS_TRANS {
    float x, y, z;
};

struct EMS_MOTION {
    float trans_scale_x;  // 0x00
    float trans_scale_y;  // 0x04
    float scale_x;        // 0x08
    float scale_y;        // 0x0c
    float rotate;         // 0x10
};

struct EMS_MATERIAL {
    EmColor color;    // 0x00
    EmColor32 fade;   // 0x10
};

// Colors 1 to 3 of a four-corner material; color 0 comes from EMS_MATERIAL.
struct EMS_MATERIAL_EX {
    EmColor color[3];
};

// Accumulated sprite state: translation, motion (scale and rotation) and
// material (four corner colors and an additive fade).
class XGCORE_API EmSpriteAccum {
public:
    enum {
        FLAG_NO_ACCUM_TRANS = 0x1,
        FLAG_NO_ACCUM_MATERIAL = 0x2,
        FLAG_NO_ACCUM_MOTION = 0x4,
        FLAG_OFFSET_ONLY = 0x8,
        FLAG_NO_APPLY_MATERIAL = 0x10,
        FLAG_NO_APPLY_MOTION = 0x20,
        FLAG_REPLACE_TRANS = 0x40,
        FLAG_REPLACE_MATERIAL = 0x80,
        FLAG_REPLACE_MOTION = 0x100,
    };

    EmSpriteAccum();
    void SetDefaultValue();

    void SetFlag(unsigned int flag, int on);
    void OnFlag(unsigned int flag);
    void OffFlag(unsigned int flag);

    void SetTranslate(float x, float y, float z);
    void SetTrans(const EMS_TRANS* trans);
    void SetTransScale(float x, float y);
    void SetRotate(float rotate);
    void SetScale(float x, float y);
    void SetMotion(const EMS_MOTION* motion);
    void SetColor(const EmColor& color);
    void SetColor(const EmColor& c0, const EmColor& c1, const EmColor& c2, const EmColor& c3);
    void SetColor(float r, float g, float b, float a);
    void SetColor(float r0, float g0, float b0, float a0, float r1, float g1, float b1, float a1,
                  float r2, float g2, float b2, float a2, float r3, float g3, float b3, float a3);
    void SetFade(const EmColor32& fade);
    void SetFade(float r, float g, float b, float a);
    void SetMaterial(const EMS_MATERIAL* material, const EMS_MATERIAL_EX* ex);

    float GetTranslateX() const;
    float GetTranslateY() const;
    float GetTranslateZ() const;
    float GetTransScaleX() const;
    float GetTransScaleY() const;
    float GetScaleX() const;
    float GetScaleY() const;
    const EmColor& GetColor(int index) const;
    const EmColor32& GetFade() const;

    void Accumulate(const EmSpriteAccum* other);
    void AccumulateTrans(float x, float y, float z);
    void AccumulateTrans(const EMS_TRANS* trans);
    void AccumulateMotion(float scale_x, float scale_y, float rotate, float trans_scale_x, float trans_scale_y);
    void AccumulateMotion(const EMS_MOTION* motion);
    void AccumulateMaterial(const EmColor& color, const EmColor32& fade);
    void AccumulateMaterial(const EmColor& c0, const EmColor& c1, const EmColor& c2, const EmColor& c3,
                            const EmColor32& fade);
    void AccumulateMaterial(const EMS_MATERIAL* material, const EMS_MATERIAL_EX* ex);

    void ApplyTrans(float& x, float& y, float& z) const;
    void ApplyTrans(EMS_TRANS* trans) const;
    void ApplyMotion(float& scale_x, float& scale_y, float& rotate) const;
    void ApplyMotion(EMS_MOTION* motion) const;
    void ApplyMaterial(EmColor& color, EmColor32& fade) const;
    void ApplyMaterial(EmColor& c0, EmColor& c1, EmColor& c2, EmColor& c3, EmColor32& fade) const;
    void ApplyMaterial(EMS_MATERIAL* material, EMS_MATERIAL_EX* ex) const;

    static EmSpriteAccum* GetTop();
    static void Push(const EmSpriteAccum* accum);
    static void Pop();

    unsigned int m_flags;     // 0x00
    float m_translate_x;      // 0x04
    float m_translate_y;      // 0x08
    float m_translate_z;      // 0x0c
    float m_offset_x;         // 0x10
    float m_offset_y;         // 0x14
    float m_trans_scale_x;    // 0x18
    float m_trans_scale_y;    // 0x1c
    float m_rotate;           // 0x20 (degrees)
    float m_scale_x;          // 0x24
    float m_scale_y;          // 0x28
    EmColor32 m_fade;         // 0x2c
    EmColor m_color[4];       // 0x30
};

class XGCORE_API EmSpriteControl {
public:
    typedef Sfix<SfixPolicy64> Fix;

    void Initialize(const EMS_KEY* keys, int key_count, int frame_count, int loop);
    void Invalidate();
    int IsActive() const;
    int IsFinished() const;
    int IsLoop() const;
    void SetLoop(int loop);

    Fix GetFrameFix() const;
    void SetFrameFix(Fix frame);
    int GetFrameInt() const;
    void SetFrameInt(int frame);
    float GetFrameFloat() const;
    void SetFrameFloat(float frame);
    void SetFramePer(float per);
    Fix GetFrameCountFix() const;
    int GetFrameCountInt() const;
    float GetFrameCountFloat() const;
    Fix GetStepFix() const;
    void SetStepFix(Fix step);
    int GetStepInt() const;
    void SetStepInt(int step);
    float GetStepFloat() const;
    void SetStepFloat(float step);
    void SetStepCount(int count);
    void Prev(Fix scale);

    short GetKeyId(int offset) const;
    const EMS_KEY* GetKey(int offset) const;
    unsigned short GetInterpolationType() const;
    float GetInterpolationRate() const;

protected:
    void calcCurrentKeyId();
    int wrapKeyId(int id) const {
        int n = m_key_count;
        if (id >= n) id -= id / n * n;
        else if (id < 0) id += (1 - id / n) * n;
        return id;
    }

public:
    const EMS_KEY* m_keys;  // 0x00
    int m_key_count;        // 0x08
    Fix m_frame;            // 0x10
    Fix m_frame_count;      // 0x18
    Fix m_step;             // 0x20
    int m_key_id;           // 0x28
    int m_finished;         // 0x2c
    int m_loop;             // 0x30
};

}  // namespace Eva
}  // namespace XG
