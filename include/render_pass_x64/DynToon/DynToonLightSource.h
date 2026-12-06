#pragma once
// Light sources the DynToon (dynamic toon) shading reads: a free-standing one
// (Basic) and one that forwards to an Eva::EmLight (EmLight).
#include "XG/Api.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva { class EmLight; }
namespace DynToon {
class DynToonRUController;

class RENDERPASS_API IDynToonLightSource {
public:
    IDynToonLightSource() {}
    virtual ~IDynToonLightSource() {}

    // GUESS: the const overload (slot 1) is not exported under its own name.
    // MSVC puts overloads in one vtable run in reverse declaration order.
    virtual DynToonRUController* GetDynToonRUController() = 0;
    virtual const DynToonRUController* GetDynToonRUController() const = 0;
    virtual void SetDynToonRUController(DynToonRUController* controller) = 0;  // GUESS name

    virtual void GetPosition(Eva::EmVector& position) const = 0;
    virtual void SetPosition(const Eva::EmVector& position) = 0;
    virtual void GetDiffuseColor(Eva::EmColor& color) const = 0;
    virtual void SetDiffuseColor(const Eva::EmColor& color) = 0;
    virtual void GetRimColor(Eva::EmColor& color) const = 0;
    virtual void SetRimColor(const Eva::EmColor& color) = 0;
    virtual void GetSpecularColor(Eva::EmColor& color) const = 0;
    virtual void SetSpecularColor(const Eva::EmColor& color) = 0;
    virtual float GetBaseAlpha() const = 0;
    virtual void SetBaseAlpha(float alpha) = 0;
    virtual float GetBlendAlpha() const = 0;
    virtual void SetBlendAlpha(float alpha) = 0;
    virtual float GetAttenuationStart() const = 0;
    virtual void SetAttenuationStart(float start) = 0;
    virtual float GetAttenuationEnd() const = 0;
    virtual void SetAttenuationEnd(float end) = 0;
    virtual int IsApplicable() const = 0;
    virtual void Clear() = 0;
};

class RENDERPASS_API DynToonLightSourceBasic : public IDynToonLightSource {
public:
    DynToonLightSourceBasic();
    virtual ~DynToonLightSourceBasic();

    virtual DynToonRUController* GetDynToonRUController() {
        return const_cast<DynToonRUController*>(static_cast<const IDynToonLightSource*>(this)->GetDynToonRUController());
    }
    virtual const DynToonRUController* GetDynToonRUController() const { return m_controller; }
    virtual void SetDynToonRUController(DynToonRUController* controller) { m_controller = controller; }

    virtual void GetPosition(Eva::EmVector& position) const { position = m_position; }
    virtual void SetPosition(const Eva::EmVector& position) { m_position = position; }
    virtual void GetDiffuseColor(Eva::EmColor& color) const { color = m_diffuse; }
    virtual void SetDiffuseColor(const Eva::EmColor& color) { m_diffuse = color; }
    virtual void GetRimColor(Eva::EmColor& color) const { color = m_rim; }
    virtual void SetRimColor(const Eva::EmColor& color) { m_rim = color; }
    virtual void GetSpecularColor(Eva::EmColor& color) const { color = m_specular; }
    virtual void SetSpecularColor(const Eva::EmColor& color) { m_specular = color; }
    virtual float GetBaseAlpha() const { return m_base_alpha; }
    virtual void SetBaseAlpha(float alpha) { m_base_alpha = alpha; }
    virtual float GetBlendAlpha() const { return m_blend_alpha; }
    virtual void SetBlendAlpha(float alpha) { m_blend_alpha = alpha; }
    virtual float GetAttenuationStart() const { return m_attenuation_start; }
    virtual void SetAttenuationStart(float start) { m_attenuation_start = start; }
    virtual float GetAttenuationEnd() const { return m_attenuation_end; }
    virtual void SetAttenuationEnd(float end) { m_attenuation_end = end; }
    virtual int IsApplicable() const { return 1; }
    virtual void Clear() {
        DynToonLightSourceBasic initial;
        *this = initial;
    }

private:
    DynToonRUController* m_controller;  // 0x08
    Eva::EmVector m_position;           // 0x10
    Eva::EmColor m_diffuse;             // 0x20
    Eva::EmColor m_rim;                 // 0x30
    Eva::EmColor m_specular;            // 0x40
    float m_base_alpha;                 // 0x50
    float m_blend_alpha;                // 0x54
    float m_attenuation_start;          // 0x58
    float m_attenuation_end;            // 0x5c
};

class RENDERPASS_API DynToonLightSourceEmLight : public IDynToonLightSource {
    friend class DynToonLightInterface;

public:
    DynToonLightSourceEmLight();
    virtual ~DynToonLightSourceEmLight();

    virtual DynToonRUController* GetDynToonRUController() {
        return const_cast<DynToonRUController*>(static_cast<const IDynToonLightSource*>(this)->GetDynToonRUController());
    }
    virtual const DynToonRUController* GetDynToonRUController() const { return m_controller; }
    virtual void SetDynToonRUController(DynToonRUController* controller) { m_controller = controller; }

    virtual void GetPosition(Eva::EmVector& position) const;
    virtual void SetPosition(const Eva::EmVector& position);
    virtual void GetDiffuseColor(Eva::EmColor& color) const;
    virtual void SetDiffuseColor(const Eva::EmColor& color);
    virtual void GetRimColor(Eva::EmColor& color) const { color = m_rim; }
    virtual void SetRimColor(const Eva::EmColor& color) { m_rim = color; }
    virtual void GetSpecularColor(Eva::EmColor& color) const;
    virtual void SetSpecularColor(const Eva::EmColor& color);
    virtual float GetBaseAlpha() const { return m_base_alpha; }
    virtual void SetBaseAlpha(float alpha) { m_base_alpha = alpha; }
    virtual float GetBlendAlpha() const { return m_blend_alpha; }
    virtual void SetBlendAlpha(float alpha) { m_blend_alpha = alpha; }
    virtual float GetAttenuationStart() const;
    virtual void SetAttenuationStart(float start);
    virtual float GetAttenuationEnd() const;
    virtual void SetAttenuationEnd(float end);
    virtual int IsApplicable() const { return m_light != nullptr; }
    virtual void Clear() {
        DynToonLightSourceEmLight initial;
        *this = initial;
    }

protected:
    void setEmLight(Eva::EmLight* light) { m_light = light; }

private:
    DynToonRUController* m_controller;  // 0x08
    Eva::EmLight* m_light;              // 0x10
    Eva::EmColor m_rim;                 // 0x20
    float m_base_alpha;                 // 0x30
    float m_blend_alpha;                // 0x34
};

}  // namespace DynToon
}  // namespace XG
