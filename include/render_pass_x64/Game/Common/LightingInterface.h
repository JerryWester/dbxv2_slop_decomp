#pragma once
#include <list>
#include <vector>
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "XG/Monitor.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva { class EmLight; class EmLightSystem; class EmDrawContext; }
namespace DynToon { class DynToonPropertyBundle; }
namespace Game {
namespace Common {

// Holds the lighting resource file. The class is not exported, so all names
// here are GUESSES (sub_18005d260..sub_18005d340).
class LightingResource {
public:
    LightingResource();
    ~LightingResource();
    const void* Get(unsigned int index) const;
    int IsValid() const;
    void Release();
    int Set(const void* data, unsigned int size, unsigned int index);

private:
    enum { kNum = 1 };
    struct Entry {
        unsigned char* data;
        unsigned int size;
    } m_entries[kNum];
};

class RENDERPASS_API LightingInterface : public Singleton<LightingInterface> {
public:
    struct InitConfig { int value; };

    // Upper/middle/lower ambient colours of one light group.
    struct HemiSphere {
        HemiSphere()
            : upper(0.8f, 0.8f, 0.8f, 1.0f),
              middle(0.5f, 0.5f, 0.5f, 1.0f),
              lower(0.2f, 0.2f, 0.2f, 1.0f) {}
        Eva::EmVector upper;
        Eva::EmVector middle;
        Eva::EmVector lower;
    };

    // One screen-space point light registered for an EmLight.
    struct SSPLEntry {
        Eva::EmLight* light;  // 0x00
        int unk08;
        int sspl_id;          // 0x0c  <0: not registered
        int enabled;          // 0x10
    };

    static const unsigned int DEFAULT_LIGHT_GROUP;

    LightingInterface();
    virtual ~LightingInterface();

    void Initialize(const InitConfig& config);
    void Finalize();
    int IsInitCompleted() const;
    void Start();
    void End();
    void Update();
    void ReleaseResource();
    int SetLightingResource(const void* resource, unsigned int size);

    Eva::EmLight* AddLight(int group, unsigned int enable_mask, unsigned int param);
    void RemoveLight(Eva::EmLight* light);
    void Apply(Eva::EmDrawContext* context, int group, const Eva::EmVector& target,
               unsigned int id, unsigned int filter);

    void EnableLight(Eva::EmLight* light, int group);
    void DisableLight(Eva::EmLight* light, int group);
    int IsLightEnable(Eva::EmLight* light, int group);
    void EnableSSPL(Eva::EmLight* light);
    void DisableSSPL(Eva::EmLight* light);
    int IsSSPLEnable(Eva::EmLight* light);
    int GetCharaLightSourceID(unsigned int index) const;

    void SetHemiSphere(int group, const Eva::EmVector& upper, const Eva::EmVector& middle,
                       const Eva::EmVector& lower);
    const Eva::EmVector& GetHemiSphereUpper(int group) const { return m_hemispheres[group].upper; }
    const Eva::EmVector& GetHemiSphereMiddle(int group) const { return m_hemispheres[group].middle; }
    const Eva::EmVector& GetHemiSphereLower(int group) const { return m_hemispheres[group].lower; }
    void SetHemiSphereUpper(int group, float value, int component) {
        reinterpret_cast<float*>(&m_hemispheres[group].upper)[component] = value;
    }
    void SetHemiSphereMiddle(int group, float value, int component) {
        reinterpret_cast<float*>(&m_hemispheres[group].middle)[component] = value;
    }
    void SetHemiSphereLower(int group, float value, int component) {
        reinterpret_cast<float*>(&m_hemispheres[group].lower)[component] = value;
    }

    void SetRimColor(const Eva::EmVector& color, float front, float back);
    const Eva::EmVector& GetRimColor() const { return m_rim_color; }
    void SetRimColor(float value, int component) { reinterpret_cast<float*>(&m_rim_color)[component] = value; }
    float GetRimColorFront() const { return m_rim_front; }
    void SetRimColorFront(float value) { m_rim_front = value; }
    float GetRimColorBack() const { return m_rim_back; }
    void SetRimColorBack(float value) { m_rim_back = value; }

    Eva::EmLight* GetMainCharaLight() const { return m_main_chara_light; }
    void SetMainCharaLight(Eva::EmLight* light) { m_main_chara_light = light; }

private:
    // Not copyable: the DLL exports neither of these two for this class.
    LightingInterface(const LightingInterface&) = delete;
    LightingInterface& operator=(const LightingInterface&) = delete;

    unsigned int getLightAttribute(int group);
    void assignLightChara(Eva::EmDrawContext* context, const Eva::EmVector& target,
                          unsigned int id, unsigned int filter);
    void assignLightCharaForVFX(Eva::EmDrawContext* context);
    int calcLuminance(float& lum, float& atten, const Eva::EmLight* light, const Eva::EmVector& target);

    int m_config;                                   // 0x008
    Eva::EmLightSystem* m_light_system;             // 0x010
    Eva::EmLight* m_main_chara_light;               // 0x018
    std::list<SSPLEntry> m_sspl_list;               // 0x020
    HemiSphere m_hemispheres[4];                    // 0x030
    Eva::EmVector m_rim_color;                      // 0x0f0
    float m_rim_front;                              // 0x100
    float m_rim_back;                               // 0x104
    LightingResource* m_resource;                   // 0x108
    DynToon::DynToonPropertyBundle* m_chara_bundle; // 0x110
    std::vector<int> m_chara_light_ids;             // 0x118
    DynToon::DynToonPropertyBundle* m_unlit_bundle; // 0x130
    Monitor m_monitor;                              // 0x138
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
