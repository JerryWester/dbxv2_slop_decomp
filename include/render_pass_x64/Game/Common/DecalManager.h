#pragma once
#include <algorithm>
#include <bitset>
#include <cstring>
#include <vector>
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "XG/Monitor.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva { class EmDrawContext; class EmMaterialContainer; class EmObject; class EmTask; struct EmObjectCompiled; }
namespace Game {
namespace Common {

struct DecalRenderPassDesc {
    int arg;  // passed to the "Update Decal Management" task
};

// Sets the Z test of a decal material unless the material masks Z.
class DecalZTestFuncSettingMCbFunctor : public Eva::IEmMaterialCallbackFunctor {
public:
    DecalZTestFuncSettingMCbFunctor(Eva::EmCmpType func, int always_greater_equal)
        : m_func(func), m_force(always_greater_equal) {}
    virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
    virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id) {
        if (!material->GetContextParameter()->IsZMask()) {
            Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
            if (m_force) {
                gdc->SetZTestFunc((Eva::EmCmpType)4);
            } else {
                gdc->SetZTestFunc(m_func);
            }
        }
    }

    Eva::EmCmpType m_func;  // 0x08
    int m_force;            // 0x0c
};

// Only a virtual destructor; keeps DecalManager's members at fixed offsets. GUESS.
class DecalManagerLayoutFixer {
public:
    virtual ~DecalManagerLayoutFixer() {}
};

class RENDERPASS_API DecalManager : public Singleton<DecalManager>, public DecalManagerLayoutFixer {
public:
    static const int DCU_POOL_SIZE = 128;
    static const int DECAL_RENDER_NUM_MAX = 32;
    static const int DECAL_RENDER_STENCIL_WRITE_MASK = 0x7f;
    static const int DCU_HANDLE_INVALID = -1;

    enum DecalType {
        DecalType_Carving = 0,  // GUESS
        DecalType_Num = 1,
    };

    struct InitConfig {
        int sub_scene;  // priority sub scene of the carving pass
    };

    // One decal as the game describes it. Field names are GUESSES. The
    // constructor sets only the first lane of `extent`, and copies use movaps.
    struct DCUParam {
        DCUParam() : id(-1), priority(0), frustum_check(0) {
            std::memset(&user0, 0, sizeof(user0) * 2);
            extent.x = 0.0f;
        }
        int id;                // 0x00
        int priority;          // 0x04  lower ones are dropped first when the draw list is full
        int frustum_check;     // 0x08  nonzero: draw only inside the view frustum
        int unk0c;             // 0x0c  never initialized
void* user0;           // 0x10
        void* user1;           // 0x18
        Eva::EmVector extent;  // 0x20
    };

    struct DecalControlUnit {
        DecalControlUnit() {}
        DCUParam param;
    };

    class DecalMaterialRevertInfo {
    public:
        DecalMaterialRevertInfo() : m_type(static_cast<DecalType>(-1)) {}

        // Swaps one empty vector through all four lists, so each list takes
        // the previous one's contents and only the last is freed.
        void Reset() {
            std::vector<Eva::EmMaterial*> empty;
            for (int i = 0; i < 4; i++) m_lists[i].swap(empty);
        }

        DecalType m_type;                            // 0x00
        std::vector<Eva::EmMaterial*> m_lists[4];    // 0x08
    };

    DecalManager();
    virtual ~DecalManager();

    void Initialize(const InitConfig& config);
    void Finalize();
    int IsInitialized() const { return m_initialized; }
    void MakeDecalRenderPassTaskState(const DecalRenderPassDesc& desc);

    int CreateAddDecalControlUnit(const DCUParam& param);
    void ReleaseDecalControlUnit(int handle);
    void ReleaseAllDecalControlUnit();
    int GetDecalControlUnitParam(DCUParam& param, int handle) const;
    int UpdateDecalControlUnitParam(int handle, const DCUParam& param);

    int SetupDecalMaterial(Eva::EmMaterialContainer* container, DecalType type, DecalMaterialRevertInfo& info);
    int RevertDecalMaterial(Eva::EmMaterialContainer* container, DecalMaterialRevertInfo& info);

    void BeginDrawCarvingDecal(Eva::EmDrawContext* context, int handle);
    void DrawCarvingDecal(Eva::EmDrawContext* context, Eva::EmObject* object, int handle);
    void DrawCarvingDecal(Eva::EmDrawContext* context, Eva::EmObject* object, const Eva::EmObjectCompiled* compiled, int handle);
    void EndDrawCarvingDecal(Eva::EmDrawContext* context, int handle);

private:
    // Not copyable: the DLL exports neither of these two for this class.
    DecalManager(const DecalManager&) = delete;
    DecalManager& operator=(const DecalManager&) = delete;

    void setupDecalMcbfTable();
    void shutdownDecalMcbfTable();
    void setupDCUManagement();
    void shutdownDCUManagement();

    int allocDCU();
    void freeDCU(int handle);
    DecalControlUnit* getDCU(int handle);
    int isDCUUsed(int handle) const;
    int appendToDCURegisteredList(int handle);
    void removeFromDCURegisteredList(int handle);

    void buildDrawableDCUList(const Eva::EmDrawContext* context);
    void discardDrawableDCUList() { m_drawable.clear(); }
    int isDCUInsideViewFrustum(int handle, const Eva::EmDrawContext* context);
    int isAllowedToDraw(int handle) const {
        std::vector<int>::const_iterator it = std::find(m_drawable.begin(), m_drawable.end(), handle);
        if (it != m_drawable.end()) return 1;
        return 0;
    }
    void update(const Eva::EmDrawContext* context) {
        discardDrawableDCUList();
        buildDrawableDCUList(context);
    }
    static void updateDecalManagement(Eva::EmTask& task);

    mutable Monitor m_monitor;                                        // 0x10
    int m_initialized;                                                // 0x38
    int m_sub_scene;                                                  // 0x3c
    Eva::IEmMaterialCallbackFunctor* m_mcbf_table[DecalType_Num][4];  // 0x40  by EmMaterialCallbackId
    std::bitset<DCU_POOL_SIZE> m_dcu_used;                            // 0x60
    DecalControlUnit m_dcu[DCU_POOL_SIZE];                            // 0x70
    std::vector<int> m_registered;                                    // 0x1870  handles in creation order
    std::vector<int> m_drawable;                                      // 0x1888  handles drawn this frame
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
