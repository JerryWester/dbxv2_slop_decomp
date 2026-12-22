#pragma once
// XG::DynToon::DynToonLightInterface: fixed pools of light sources handed out
// to the scene and the pixel shader constants they feed.
#include <deque>
#include <set>
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "DynToon/DynToonLightSource.h"

namespace XG {
namespace Eva { class EmDrawContext; class EmLight; }
namespace DynToon {

// Not exported; only its vtable and deleting destructor are in the binary.
// GUESS: an empty polymorphic base that keeps the derived layout stable.
class DynToonLightInterfaceLayoutFixer {
public:
    virtual ~DynToonLightInterfaceLayoutFixer() {}
};

class RENDERPASS_API DynToonLightInterface : public Singleton<DynToonLightInterface>,
                                             public DynToonLightInterfaceLayoutFixer {
public:
    enum LightSourceImplType { kBasic, kEmLight, kNumImplType };
    enum { kPoolSize = 32 };

    DynToonLightInterface();
    virtual ~DynToonLightInterface();

    void Initialize();
    void Finalize();
    int IsInitialized() const { return m_initialized; }

    DynToonLightSourceBasic* CreateLightSourceBasic();
    DynToonLightSourceEmLight* CreateLightSourceEmLight(Eva::EmLight* light);
    void ReleaseLightSource(IDynToonLightSource* source);

    void ApplyShaderConstants(Eva::EmDrawContext* context, const IDynToonLightSource* source,
                              const Eva::EmVector* position);

protected:
    void setupLightSrcManagement();
    void shutdownLightSrcManagement();
    IDynToonLightSource* getLightSrcPoolElement(LightSourceImplType type, unsigned int index) {
        switch (type) {
        case kBasic: return &m_basic[index];
        case kEmLight: return &m_emlight[index];
        }
        return nullptr;
    }
    void clearLightSrc(IDynToonLightSource* source) { source->Clear(); }

private:
    // Not copyable: the DLL exports neither of these two for this class.
    DynToonLightInterface(const DynToonLightInterface&) = delete;
    DynToonLightInterface& operator=(const DynToonLightInterface&) = delete;

    int m_initialized;                                           // 0x0010
    DynToonLightSourceBasic m_basic[kPoolSize];                  // 0x0020
    DynToonLightSourceEmLight m_emlight[kPoolSize];              // 0x0c20
    std::deque<IDynToonLightSource*> m_free[kNumImplType];       // 0x1420
    std::set<IDynToonLightSource*> m_used[kNumImplType];         // 0x1470
};

}  // namespace DynToon
}  // namespace XG
