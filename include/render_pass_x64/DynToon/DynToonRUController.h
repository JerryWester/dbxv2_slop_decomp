#pragma once
// XG::DynToon::DynToonRUController and the rendering unit it drives.
// Minimal declarations: only what other units call so far.
#include "XG/Api.h"

namespace XG {
namespace DynToon {
class DynToonContainer;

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

class RENDERPASS_API DynToonContainer {
public:
    ~DynToonContainer();
    static DynToonContainer* Instantiate(const char* name, int line, const char* file);
    // GUESS: name. Called right after Instantiate with the dyt image; the
    // shipped body is empty (folded with other empty functions).
    void SetupFromDyt(const void* dyt, int size);

private:
    void* m_data[4];  // 0x00-0x20
};


}  // namespace DynToon
}  // namespace XG
