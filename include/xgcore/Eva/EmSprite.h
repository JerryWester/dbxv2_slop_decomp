#pragma once
#include <math.h>
#include "XG/Api.h"
#include "Eva/Sfix.h"
#include "Eva/EmMath.h"
#include "Eva/EmDrawContext.h"

namespace XG {
namespace Eva {

// GUESS: name. The sprite code takes both values from one helper.
inline void EmSinCos(float& s, float& c, float radian) {
    s = sinf(radian);
    c = cosf(radian);
}

// One key of a sprite animation. Names are GUESSES.
struct EMS_KEY {
    short frame;                  // 0x00
    unsigned short interpolation; // 0x02
};

// A packed 8-bit color (D3DCOLOR order).
struct XGCORE_API EmColor32 {
    EmColor32() {}
    explicit EmColor32(unsigned int v) : value(v) {}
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
    // Float channel setters and Set saturate to [0, 1] before packing.
    void SetR(float v) { value = (value & 0xff00ffff) | (ToByte(v) << 16); }
    void SetG(float v) { value = (value & 0xffff00ff) | (ToByte(v) << 8); }
    void SetB(float v) { value = (value & 0xffffff00) | ToByte(v); }
    void SetA(float v) { value = (value & 0x00ffffff) | (ToByte(v) << 24); }
    void Set(float r, float g, float b, float a) {
        SetR(r);
        SetG(g);
        SetB(b);
        SetA(a);
    }
    static unsigned int ToByte(float f) {
        float v = f * 255.0f;
        if (v < 0.0f) v = 0.0f;
        unsigned int u = static_cast<unsigned int>(v);
        return u < 255 ? u : 255;
    }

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

// Inferred name for the common primary query record. Action translation and
// motion keys use this 32-byte storage and copy both vector-sized pieces
// for step/default values. Interpolation only updates the relevant prefix.
// The typed prefixes above do not describe the remaining bytes' semantics.
// Pass the complete record to an unmodeled query, then read its typed view;
// a standalone EMS_TRANS or EmVector is too small for a 32-byte result copy.
union EMS_VALUE {
    EMS_TRANS trans;
    EMS_MOTION motion;
    EMS_MATERIAL material;
    EmVector vectors[2];

    // EmVector's empty default constructor starts the vector-array lifetime
    // without initializing its values before an external query writes them.
    EMS_VALUE() : vectors() {}
};
static_assert(sizeof(EMS_VALUE) == 0x20, "animation value/key stride");
static_assert(alignof(EMS_VALUE) == 0x10, "aligned translation query output");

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
    ~EmSpriteAccum();  // exported; ICF to the shared empty body 0x180010730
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

class EmTexture;

enum EMS_BLEND { };
enum EMS_FILTER { };
enum EMS_CLAMP { };
enum EmTextureAddress { };
enum EmTextureFilter { };
enum EmTexCmpType { };

// Render state of a sprite: texture, blend, technique, sampler, alpha test
// and a matrix. 0x80 bytes.
class XGCORE_API EmSpriteContext {
public:
    EmSpriteContext();
    ~EmSpriteContext();
    void SetDefaultValue();
    void SetInvalidValue();
    int IsEqual(const EmSpriteContext* other) const;

    void SetTexture(EmTexture* texture);
    const EmTexture* GetTexture() const;
    void SetBlend(EMS_BLEND blend);
    GE::Blend GetBlend() const;
    void SetTechnique(unsigned int technique);
    unsigned int GetTechnique() const;
    void SetFilter(EMS_FILTER filter);
    void SetFilter(EmTextureFilter min, EmTextureFilter mag, EmTextureFilter mip);
    EmTextureFilter GetFilterMin() const;
    EmTextureFilter GetFilterMag() const;
    EmTextureFilter GetFilterMip() const;
    void SetAddress(EMS_CLAMP clamp);
    void SetAddress(EmTextureAddress u, EmTextureAddress v);
    EmTextureAddress GetAddressU() const;
    EmTextureAddress GetAddressV() const;
    void SetAlphaTest(int enable, int value);
    int IsAlphaTestEnable() const;
    EmCmpType GetAlphaTestFunc() const;
    int GetAlphaTestValue() const;
    void SetMatrix(const EmMatrix& matrix);

    void Apply(EmDrawContext* context) const;
    void Apply(EmDrawContext* context, const EmSpriteContext* prev) const;

    static void Begin(EmDrawContext* context);
    static void End(EmDrawContext* context);
    static void DebugBegin(EmDrawContext* context);
    static void DebugEnd(EmDrawContext* context);

private:
    void applySampler(EmDrawContext* context, const unsigned int& unused) const;
    void createSampler();

public:
    EmTexture* m_texture;            // 0x00
    GE::Blend m_blend;               // 0x08
    GE::Blend m_blend_presets[4];    // 0x0c (indexed by EMS_BLEND)
    union {
        unsigned int m_state;        // 0x1c (compared as one)
        struct {
            unsigned short m_technique;  // 0x1c
            union {
                unsigned short m_address;  // 0x1e
                struct {
                    unsigned char m_address_u;  // 0x1e
                    unsigned char m_address_v;  // 0x1f
                };
            };
        };
    };
    union {
        unsigned int m_filter;       // 0x20
        struct {
            unsigned char m_filter_min;  // 0x20
            unsigned char m_filter_mag;  // 0x21
            unsigned char m_filter_mip;  // 0x22
            unsigned char m_unk23;
        };
    };
    unsigned int m_alpha_test;       // 0x24 (0-255, or above 255 when off)
    int m_matrix_enable;             // 0x28
    EmMatrix m_matrix;               // 0x30
    unsigned int m_sampler_id;       // 0x70
};

class XGCORE_API EmSpriteControl {
public:
    // Only the copies are exported, no moves.
    EmSpriteControl(const EmSpriteControl&) = default;
    EmSpriteControl& operator=(const EmSpriteControl&) = default;

    typedef Sfix<SfixPolicy64> Fix;

    EmSpriteControl();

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
    float GetFramePer() const;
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
    void Next(Fix scale);
    void Prev(Fix scale);
    void Update();

    short GetKeyId(int offset) const;
    const EMS_KEY* GetKey(int offset) const;
    unsigned short GetInterpolationType() const;
    float GetInterpolationRate() const;

    static bool s_lock_step_size;

protected:
    void calcCurrentFrame();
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
    int m_loop_count;       // 0x2c: times the frame wrapped, -1 while inactive
    int m_loop;             // 0x30
};


// Rectangle given as edges. GUESS: field names.
struct EMS_RECT {
    float left, top, right, bottom;
};

// One vertex as the sprite shaders read it (0x1c bytes).
struct EmSpriteVertex {
    EmSpriteVertex() {}
    EmSpriteVertex(float x_, float y_, float z_, unsigned int color_, unsigned int fade_, float u_, float v_)
        : x(x_), y(y_), z(z_), u(u_), v(v_) {
        color.value = color_;
        fade.value = fade_;
    }
    float x, y, z;     // 0x00
    EmColor32 color;   // 0x0c
    EmColor32 fade;    // 0x10
    float u, v;        // 0x14
};

// A free quad: four vertices (0 top left, 1 top right, 2 bottom left,
// 3 bottom right), a pivot and a sort depth. 0x80 bytes.
class XGCORE_API EmSpritePolygon {
public:
    typedef Sfix<SfixPolicy64> Fix;

    EmSpritePolygon();
    EmSpritePolygon(const EmSpritePolygon& other);
    EmSpritePolygon& operator=(const EmSpritePolygon& other);

    void SetDefaultValue();
    void SetPosition(const EMS_RECT& rect);
    void SetZ(float z);
    void SetUV(const EMS_RECT& rect);
    void SetColor(const EmColor& color);
    void SetColor(const EmColor& c0, const EmColor& c1, const EmColor& c2, const EmColor& c3);
    void SetColor(const EmColor32& color);
    void SetColor(const EmColor32& c0, const EmColor32& c1, const EmColor32& c2, const EmColor32& c3);
    void SetFade(const EmColor& fade);
    void SetFade(const EmColor32& fade);
    void SetCenter();
    void SetCenter(float x, float y);
    float GetCenterX() const;
    float GetCenterY() const;
    void SetSortZ();
    void SetSortZ(float z);
    Fix GetSortZ() const;
    int IsBackFace() const;

    void TranslateX(float x);
    void TranslateY(float y);
    void TranslateZ(float z);
    void Translate(float x, float y, float z);
    void ScaleX(float x);
    void ScaleY(float y);
    void Scale(float x, float y);
    void Rotate(float angle);
    void SkewX(float angle);
    void SkewY(float angle);

    const EmSpriteVertex* GetVertices() const;  // exported, folded getter
    void Write(EmSpriteVertex* dst) const;
    void Draw(EmDrawContext* context) const;
    void DrawFrame(EmDrawContext* context) const;
    void DrawCenter(EmDrawContext* context) const;

    EmSpriteVertex m_vertex[4];  // 0x00
    float m_center_x;            // 0x70
    float m_center_y;            // 0x74
    Fix m_sort_z;                // 0x78
    unsigned char m_unk80[4];    // 0x80
};


// Perspective transform for 2D sprites: translation, a rotation about an
// arbitrary axis through a centre, and an eye position and field of view.
// Field names are GUESSES from the setters.
class __declspec(align(16)) XGCORE_API EmSpriteTransform3D {
public:
    EmSpriteTransform3D();
    EmSpriteTransform3D(const EmSpriteTransform3D& other);
    EmSpriteTransform3D& operator=(const EmSpriteTransform3D& other);
    virtual ~EmSpriteTransform3D();

    void SetTranslate(float x, float y);
    void SetTranslate(const EmVector& translate);
    float GetTranslateX() const;
    float GetTranslateY() const;
    void SetRotateCenter(const EmVector& center);
    void SetRotateAxis(float x, float y, float z);
    void SetRotateAxis(const EmVector& axis);
    const EmVector& GetRotateAxisNormalize() const;
    void SetRotate(float rotate);
    float GetRotate() const;
    void SetEyePosition(float x, float y);
    void SetEyePosition(const EmVector& eye);
    float GetEyePositionY() const;
    void SetFovy(float fovy);
    float GetFovy() const;
    void Calc();

    float m_translate_x;        // 0x10
    float m_translate_y;        // 0x14
    float m_center_x;           // 0x18
    float m_center_y;           // 0x1c
    EmVector m_axis;            // 0x20
    EmVector m_axis_normalize;  // 0x30
    float m_rotate;             // 0x40
    float m_eye_x;              // 0x44
    float m_eye_y;              // 0x48
    float m_fovy;               // 0x4c
    EmMatrix m_matrix;          // 0x50
};

class XGCORE_API EmSpriteCollision {
public:
    enum Type : unsigned int { NONE = 0, RECT = 1, CIRCLE = 2 };

    EmSpriteCollision();
    EmSpriteCollision(const EmSpriteCollision& other);
    EmSpriteCollision& operator=(const EmSpriteCollision& other);

    void SetDefaultValue();
    void SetType(unsigned int type);
    void SetRect(const EmVector& rect);
    void SetCircle(float x, float y);
    void SetRadius(float radius);
    void SetTranslate(float x, float y);
    void SetScale(float x, float y);
    void SetColor(EmColor32& color);
    int HitTest(float x, float y) const;
    void Draw(EmDrawContext* context) const;

protected:
    void drawRect(EmGeDeviceContext* context) const;
    void drawCircle(EmGeDeviceContext* context) const;

public:
    EmColor32 m_color;       // 0x00
    unsigned int m_type;     // 0x04
    unsigned int m_unk08;    // 0x08
    EmVector m_rect;         // 0x10, left, top, right, bottom
    EmVector m_circle;       // 0x20, center x, center y, radius
    float m_translate_x;     // 0x30
    float m_translate_y;     // 0x34
    float m_scale_x;         // 0x38
    float m_scale_y;         // 0x3c
    float m_rotate;          // 0x40, degrees
};

}  // namespace Eva
}  // namespace XG
