#pragma once
// XG::MassPtcl::ParticlePresetBase and the presets MassiveParticlesInterface
// offers. A preset is a list of phases: each phase is a callback that drives
// the ParticleManager every frame and returns nonzero when it is done, so
// Update moves on to the next phase. An optional start callback sets the
// emitters up; Start and Restart run it.
// GUESS: method and member names, from how the interface and the presets'
// Initialize overrides use them.

#include <xmmintrin.h>
#include <functional>
#include <string>
#include <vector>
#include "XG/Math.h"

namespace XG {
namespace MassPtcl {

class ParticleManager;

struct PresetControlParam {
    // SetControlParam copies the four floats without the alignment of the member.
    PresetControlParam& operator=(const PresetControlParam& rhs) {
        *reinterpret_cast<Vector4*>(this) = *reinterpret_cast<const Vector4*>(&rhs);
        return *this;
    }
    union {
        __m128 v;
        struct {
            float x;
            float y;
            float z;
            float w;
        };
    };
};

class ParticlePresetBaseLayoutFixer {
public:
    virtual ~ParticlePresetBaseLayoutFixer() {}
};

// The phase list a preset runs, at ParticlePresetBase+0x08. The presets'
// Initialize overrides call AddPhase and SetStartFunc on it directly.
// GUESS: the class name; it is not exported.
class ParticlePresetSequence {
public:
    // Returns nonzero once the phase is finished.
    typedef std::function<int(ParticleManager*, float)> PhaseFunc;
    typedef std::function<void(ParticleManager*)> StartFunc;

    // Phase flags.
    enum {
        PHASE_CONTINUE = 1,  // run the next phase in the same frame
        PHASE_RESTART = 2,   // run the start callback when the phase ends
    };

    struct Phase {
        Phase(const PhaseFunc& func, int flags) : m_func(func), m_flags(flags) {}

        PhaseFunc m_func;  // 0x00
        int m_flags;       // 0x40
    };

    ParticlePresetSequence() : m_index(0) {}

    void AddPhase(PhaseFunc func, int flags);
    void SetStartFunc(StartFunc func);

    int IsEnd() const { return m_index >= m_phases.size(); }

    void Start(ParticleManager* manager) {
        if (m_start_func) {
            m_start_func(manager);
        }
    }

    void Restart(ParticleManager* manager) {
        Start(manager);
        m_index = 0;
    }

    void Update(ParticleManager* manager, float elapsed, int repeat) {
        if (repeat && IsEnd()) {
            m_index = 0;
        }
        while (m_index < m_phases.size()) {
            Phase& phase = m_phases[m_index];
            if (!phase.m_func(manager, elapsed)) {
                return;
            }
            ++m_index;
            if ((phase.m_flags & PHASE_RESTART) && m_start_func) {
                m_start_func(manager);
            }
            if (!(phase.m_flags & PHASE_CONTINUE)) {
                return;
            }
        }
    }

    std::vector<Phase> m_phases;  // 0x00
    unsigned int m_index;         // 0x18
    StartFunc m_start_func;       // 0x20
};

class ParticlePresetBase : public ParticlePresetBaseLayoutFixer {
public:
    ParticlePresetBase();
    virtual ~ParticlePresetBase() {}
    virtual void Initialize();  // [1]
    virtual void Finalize();    // [2]

    const PresetControlParam& GetControlParam();
    void SetControlParam(const PresetControlParam& param);
    const char* GetEmissionTypeName();
    const char* GetRenderTypeName();
    int IsEnd() const;
    int IsRepeat() const;
    void Start(ParticleManager* manager);
    void Restart(ParticleManager* manager);
    void Update(ParticleManager* manager, float elapsed);

protected:
    ParticlePresetSequence m_sequence;        // 0x08
    PresetControlParam m_control_param;       // 0x70
    std::string m_emission_type_name;         // 0x80
    std::string m_render_type_name;           // 0xa0
    int m_repeat;                             // 0xc0
};

// The presets keep the handle of the emitter they deployed (-1 until then).
// GUESS: the State structs. Retail stores these members after the vtable
// pointer, which v141 does only for a member with its own constructor.
class PresetEmberParticles : public ParticlePresetBase {
public:
    PresetEmberParticles();
    virtual ~PresetEmberParticles() {}
    virtual void Initialize();

private:
    struct State {
        State() : emitter(~0ull) {}
        unsigned __int64 emitter;  // 0xd0
    };

    State m_state;
};

class PresetWelding : public ParticlePresetBase {
public:
    PresetWelding();
    virtual ~PresetWelding() {}
    virtual void Initialize();

private:
    struct State {
        State() : timer(0.0f), emitter(~0ull) {}
        float timer;               // 0xd0
        unsigned __int64 emitter;  // 0xd8
    };

    State m_state;
};

class PresetFriction : public ParticlePresetBase {
public:
    PresetFriction();
    virtual ~PresetFriction() {}
    virtual void Initialize();

private:
    struct State {
        State() : angle(0.0f), emitter(~0ull) {}
        float angle;               // 0xd0
        unsigned __int64 emitter;  // 0xd8
    };

    State m_state;
};

class PresetSnowfall : public ParticlePresetBase {
public:
    PresetSnowfall();
    virtual ~PresetSnowfall() {}
    virtual void Initialize();

private:
    struct State {
        State() : emitter(~0ull) {}
        unsigned __int64 emitter;  // 0xd0
    };

    State m_state;
};

class PresetConfettiFall : public ParticlePresetBase {
public:
    PresetConfettiFall();
    virtual ~PresetConfettiFall() {}
    virtual void Initialize();

private:
    struct State {
        State() : emitter(~0ull) {}
        unsigned __int64 emitter;  // 0xd0
    };

    State m_state;
};

class PresetGrassFlow : public ParticlePresetBase {
public:
    struct LorenzAttractor {
        void Update(float elapsed);  // 0x180066b90

        double m_sigma;  // 0x00
        double m_rho;    // 0x08
        double m_beta;   // 0x10
        double m_x;      // 0x18
        double m_y;      // 0x20
        double m_z;      // 0x28
    };

    PresetGrassFlow();
    virtual ~PresetGrassFlow() {}
    virtual void Initialize();

private:
    struct State {
        State() : emitter(~0ull) {}
        unsigned __int64 emitter;  // 0xd0
    };

    State m_state;
    LorenzAttractor m_lorenz;    // 0xd8 (size 0x30, + 8 bytes tail pad = 0x110)
};

class PresetExplosion : public ParticlePresetBase {
public:
    PresetExplosion();
    virtual ~PresetExplosion() {}
    virtual void Initialize();

private:
    struct State {
        State() : timer(0.0f), emitter(~0ull) {}
        float timer;               // 0xd0
        unsigned __int64 emitter;  // 0xd8
    };

    State m_state;
};

class PresetEnergyEmission : public ParticlePresetBase {
public:
    PresetEnergyEmission();
    virtual ~PresetEnergyEmission() {}
    virtual void Initialize();

private:
    struct State {
        State() : angle(0.0f), emitter(~0ull) {}
        float angle;               // 0xd0
        unsigned __int64 emitter;  // 0xd8
    };

    State m_state;
};

class PresetFireball : public ParticlePresetBase {
public:
    PresetFireball();
    virtual ~PresetFireball() {}
    virtual void Initialize();

private:
    struct State {
        State() : angle(0.0f), emitter(~0ull) {}
        float angle;               // 0xd0
        unsigned __int64 emitter;  // 0xd8
    };

    State m_state;
};

}  // namespace MassPtcl
}  // namespace XG
