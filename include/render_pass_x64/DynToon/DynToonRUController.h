#pragma once
// XG::DynToon::DynToonRUController and the rendering unit it drives.
// Minimal declarations: only what other units call so far.
#include "XG/Api.h"
#include "DynToon/DynToonContainer.h"

namespace XG {
namespace DynToon {
class RENDERPASS_API IDynToonRenderingUnit {
public:
    virtual ~IDynToonRenderingUnit();
    virtual int IsPrepared() const;
    virtual int GetTRUType() const;  // returns TRUType
    virtual void vf03();             // GUESS: unknown, empty in every subclass
    virtual void SetMainCluster(int cluster) = 0;
    virtual void SetBlendCluster(int cluster) = 0;
};

class RENDERPASS_API DynToonRUController {
public:
    DynToonRUController() : m_tru(nullptr), m_color_customizer(nullptr) {}
    virtual ~DynToonRUController() { DetachTRU(); }

    int IsTRUAttached() const;
    void DetachTRU();

    void SetMainCluster(int cluster) {
        if (IsTRUAttached()) m_tru->SetMainCluster(cluster);
    }
    void SetBlendCluster(int cluster) {
        if (IsTRUAttached()) m_tru->SetBlendCluster(cluster);
    }

private:
    IDynToonRenderingUnit* m_tru;  // 0x08
    void* m_color_customizer;      // 0x10 GUESS: TRUColorCustomizer*
};


}  // namespace DynToon
}  // namespace XG
