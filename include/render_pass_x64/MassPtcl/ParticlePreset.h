#pragma once
// XG::MassPtcl::ParticlePresetBase and the presets MassiveParticlesInterface
// offers. GUESS: method names, from how the interface uses them. Only the
// sizes of the presets are known here.

namespace XG {
namespace MassPtcl {

class ParticleManager;

// GUESS: contents.
struct PresetControlParam {
    unsigned __int64 unk00;
    unsigned __int64 unk08;
};

class ParticlePresetBase {
public:
    ParticlePresetBase();
    virtual ~ParticlePresetBase();
    virtual void Initialize();  // [1]

    const PresetControlParam& GetControlParam() const;
    void SetControlParam(const PresetControlParam& param);
    const char* GetEmissionTypeName() const;
    const char* GetRenderTypeName() const;
    int IsEnd() const;
    int IsRepeat() const;
    void Start(ParticleManager* manager);
    void Restart(ParticleManager* manager);
    void Update(ParticleManager* manager, float elapsed);

protected:
    unsigned char m_unk08[0xc0];
};

#define XG_MASSPTCL_PRESET(name, size)                       \
    class name : public ParticlePresetBase {                 \
    public:                                                  \
        name();                                              \
                                                             \
    private:                                                 \
        unsigned char m_unkc8[(size) - 0xc8];                \
    };

XG_MASSPTCL_PRESET(PresetEmberParticles, 0xe0)
XG_MASSPTCL_PRESET(PresetWelding, 0xe0)
XG_MASSPTCL_PRESET(PresetFriction, 0xe0)
XG_MASSPTCL_PRESET(PresetSnowfall, 0xe0)
XG_MASSPTCL_PRESET(PresetConfettiFall, 0xe0)
XG_MASSPTCL_PRESET(PresetGrassFlow, 0x110)
XG_MASSPTCL_PRESET(PresetExplosion, 0xe0)
XG_MASSPTCL_PRESET(PresetEnergyEmission, 0xe0)
XG_MASSPTCL_PRESET(PresetFireball, 0xe0)

#undef XG_MASSPTCL_PRESET

}  // namespace MassPtcl
}  // namespace XG
