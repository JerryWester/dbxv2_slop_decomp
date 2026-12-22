#pragma once
#include "XG/Api.h"
#include "Eva/EmMath.h"
#include <cstddef>

namespace XG {
namespace Eva {

class EmMotion;
class EmDrawContext;

union EmLightTarget {
    EmVector sphere;  // xyz center, w radius
};

// A light. Field names follow the exported accessors.
class XGCORE_API EmLight {
public:
    EmLight();

    static void* operator new[](std::size_t, void* where) { return where; }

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
    union {
        float m_attenuation_start;   // 0x54
        float m_attenuation_linear;  // 0x54
    };
    union {
        float m_attenuation_end;        // 0x58
        float m_attenuation_quadratic;  // 0x58
    };
    float m_inner_cone_angle;      // 0x5c
    float m_outer_cone_angle;      // 0x60
    EmLight* m_previous;           // 0x68
    EmLight* m_next;               // 0x70
};

// Retain canonical exports while allowing ordinary pair-setter inlining in xgcore.
#ifdef XGCORE_EXPORTS
inline EmLight::EmLight() : m_position(0.0f, 0.0f, 0.0f, 1.0f), m_direction(0.0f, -1.0f, 0.0f, 0.0f) {
    m_diffuse.Set(1.0f, 1.0f, 1.0f, 1.0f);
    m_specular.Set(0.0f, 0.0f, 0.0f, 0.0f);
    m_type = 0;
    m_flag = 0;
    m_enable_mask = 0xffffffff;
    m_disable_mask = 0;
    m_attenuation_c = 1.0f;
    m_attenuation_start = 0.0f;
    m_attenuation_end = 0.0f;
    m_inner_cone_angle = 0.0f;
    m_outer_cone_angle = 0.0f;
    m_previous = nullptr;
    m_next = nullptr;
}

inline void EmLight::SetAttenuationRange(float start, float end) {
    m_attenuation_start = start;
    m_attenuation_end = end;
}

inline void EmLight::SetConeAngle(float inner, float outer) {
    m_inner_cone_angle = inner;
    m_outer_cone_angle = outer;
}
#endif

struct EmLightSystemDesc {
    int assigned_lights;
    int virtual_lights;
};

class XGCORE_API EmLightSystem {
public:
    static EmLightSystem* Instantiate(const char* name, int line, const char* file, void* work);
    explicit EmLightSystem(void* work);
    virtual void Release();
    virtual ~EmLightSystem();

    EmLight* CreateLight();
    void ReleaseLight(EmLight* light);
    int GetVirtualLightMax() const;
    const EmLight* GetVirtualLight(int index) const;

    void AssignLight(const EmLightTarget& target, unsigned int mask);
    void AssignLight(EmDrawContext* context, const EmLightTarget& target, unsigned int mask);
    void AssignMergeLight(const EmLightTarget& target, unsigned int mask);
    void AssignMergeLight(EmDrawContext* context, const EmLightTarget& target, unsigned int mask);

private:
    static const EmLightSystemDesc s_DefaultDesc;

    void* m_storage;          // 0x08
    union {
        int m_active_count;   // 0x10  lights in use
        int m_free_index;     // 0x10  next entry of m_free_lights (GUESS: the implicit copies store this word twice)
    };
    int m_capacity;           // 0x14
    int m_assigned_count;     // 0x18
    EmLight* m_lights;        // 0x20
    EmLight** m_free_lights;  // 0x28
    EmLight* m_first;         // 0x30
    EmLight* m_last;          // 0x38
};

}  // namespace Eva
}  // namespace XG
