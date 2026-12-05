#pragma once
#include "XG/Api.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {

class EmMotion;
union EmLightTarget;

// A light. Field names follow the exported accessors; the two pointers at
// the end are unknown.
class XGCORE_API EmLight {
public:
    EmLight();

    static void* operator new[](unsigned __int64 size, void* where) { return where; }

    int AssignMotion(const EmMotion* motion);
    int CalcLuminance(const EmLightTarget& target, float& a, float& b) const;
    int IsEnable(unsigned int mask) const;

    int GetType() const;
    void SetType(int type);
    void SetFlag(unsigned int flag);
    void SetEnableMask(unsigned int mask);
    void SetDisableMask(unsigned int mask);

    void GetPosition(EmVector& position) const;
    void SetPosition(const EmVector& position);
    void GetDirection(EmVector& direction) const;
    void GetDiffuseColor(EmColor& color) const;
    void SetDiffuseColor(const EmColor& color);
    float GetDiffuseIntensity() const;
    void SetDiffuseIntensity(float intensity);
    void GetSpecularColor(EmColor& color) const;
    void SetSpecularColor(const EmColor& color);
    float GetSpecularIntensity() const;
    void SetSpecularIntensity(float intensity);

    float GetAttenuationC() const;
    void SetAttenuationC(float c);
    float GetAttenuationStart() const;
    void SetAttenuationStart(float start);
    float GetAttenuationQ() const;
    void SetAttenuationQ(float q);
    void GetAttenuationRange(float& start, float& end) const;
    void SetAttenuationRange(float start, float end);
    void GetAttenuationCLQ(float& c, float& l, float& q) const;
    void SetAttenuationCLQ(float c, float l, float q);

    float GetInnerConeAngle() const;
    void SetInnerConeAngle(float angle);
    float GetOuterConeAngle() const;
    void SetOuterConeAngle(float angle);
    void GetConeAngle(float& inner, float& outer) const;
    void SetConeAngle(float inner, float outer);

    EmVector m_position;           // 0x00
    EmVector m_direction;          // 0x10
    EmColor m_diffuse;             // 0x20  a = intensity
    EmColor m_specular;            // 0x30  a = intensity
    int m_type;                    // 0x40
    unsigned int m_flag;           // 0x44
    unsigned int m_enable_mask;    // 0x48  light groups the light belongs to
    unsigned int m_disable_mask;   // 0x4c  groups where it is switched off
    float m_attenuation_c;         // 0x50
    float m_attenuation_start;     // 0x54  also the linear term
    float m_attenuation_end;       // 0x58  also the quadratic term
    float m_inner_cone_angle;      // 0x5c
    float m_outer_cone_angle;      // 0x60
    void* m_unk68;
    void* m_unk70;
};

class XGCORE_API EmLightSystem {
public:
    static EmLightSystem* Instantiate(const char* name, int line, const char* file, void* work);
    virtual void Release() = 0;  // GUESS: slot 0, called by Finalize
};

}  // namespace Eva
}  // namespace XG
