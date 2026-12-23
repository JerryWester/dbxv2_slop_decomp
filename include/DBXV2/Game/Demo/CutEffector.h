#pragma once
#include "Eva/EmMath.h"
#include "Eva/EmDrawUtil.h"

namespace XG { namespace Game { namespace Demo {
class CutTexture;

class CutEffector {
public:
    virtual ~CutEffector() {}  // shared deleting destructor 0x140387d00
    virtual int Update(float seconds, CutTexture* target) = 0;
};

class CutEffectColor : public CutEffector {
public:
    CutEffectColor(unsigned int from, unsigned int to, int frames)
        : m_from(from), m_to(to), m_ratio(0.0f), m_elapsed(0.0f), m_frames(frames) {}
    int Update(float seconds, CutTexture* target) override;  // 0x140388ad0
private:
    unsigned int m_from;
    unsigned int m_to;
    float m_ratio;
    float m_elapsed;
    int m_frames;
};

class CutEffectMove : public CutEffector {
public:
    CutEffectMove(const Eva::EmVector& from, const Eva::EmVector& to, int frames)
        : m_from(from), m_to(to), m_ratio(0.0f), m_elapsed(0.0f), m_frames(frames) {}
    int Update(float seconds, CutTexture* target) override;  // 0x140388b50
private:
    Eva::EmVector m_from;
    Eva::EmVector m_to;
    float m_ratio;
    float m_elapsed;
    int m_frames;
};

class CutEffectScale : public CutEffector {
public:
    CutEffectScale(float from_x, float from_y, float to_x, float to_y, int frames)
        : m_from_x(from_x), m_from_y(from_y), m_to_x(to_x), m_to_y(to_y),
          m_ratio(0.0f), m_elapsed(0.0f), m_frames(frames) {}
    int Update(float seconds, CutTexture* target) override;  // 0x140388bc0
private:
    float m_from_x;
    float m_from_y;
    float m_to_x;
    float m_to_y;
    float m_ratio;
    float m_elapsed;
    int m_frames;
};

class CutEffectUV : public CutEffector {
public:
    CutEffectUV(const Eva::EmRectFloat& from, const Eva::EmRectFloat& to, int frames)
        : m_from(from), m_to(to), m_ratio(0.0f), m_elapsed(0.0f), m_frames(frames) {}
    int Update(float seconds, CutTexture* target) override;  // 0x140388c50
private:
    Eva::EmRectFloat m_from;
    Eva::EmRectFloat m_to;
    float m_ratio;
    float m_elapsed;
    int m_frames;
};

// Receiver identity is not yet proved. Its named-target list is observed at +0x20.
void sub_140387e40(void* owner, const char* name, const unsigned int& from, const unsigned int& to, int frames);
void sub_140388600(void* owner, const char* name, const Eva::EmVector& from, const Eva::EmVector& to, int frames);
void sub_1403887c0(void* owner, const char* name, float from_x, float from_y, float to_x, float to_y, int frames);
void sub_140388970(void* owner, const char* name, const Eva::EmRectFloat& from, const Eva::EmRectFloat& to, int frames);

static_assert(sizeof(CutEffector) == 0x08, "CutEffector interface");
static_assert(sizeof(CutEffectColor) == 0x20, "color allocation");
static_assert(sizeof(CutEffectMove) == 0x40, "position allocation");
static_assert(sizeof(CutEffectScale) == 0x28, "scale allocation");
static_assert(sizeof(CutEffectUV) == 0x38, "UV allocation");
}}}
