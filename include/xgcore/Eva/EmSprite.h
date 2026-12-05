#pragma once
#include "XG/Api.h"
#include "Eva/Sfix.h"

namespace XG {
namespace Eva {

// One key of a sprite animation. Names are GUESSES.
struct EMS_KEY {
    short frame;                  // 0x00
    unsigned short interpolation; // 0x02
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
