// XG::Game::Common::DecalManager: a pool of decal control units (DCUs) and
// the stencil passes that carve decals into the scene.
#include "Game/Common/DecalManager.h"
#include "Game/Common/SceneMaskStencilMCbFunctor.h"
#include "RenderPass/RenderPass.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterialContainer.h"
#include "XG/Heap.h"

// Eva/EmObject.h carries its own stub of EmMaterialContainer, so declare the
// two EmObject draw calls used here instead of including it.
namespace XG {
namespace Eva {
struct EmObjectCompiled;
struct EmObjectConfig {
    enum DrawMode { };
};
class XGCORE_API EmObject {
public:
    void Draw(EmDrawContext* context, EmObjectConfig::DrawMode mode);
    void DrawCompiled(EmDrawContext* context, const EmObjectCompiled* compiled, EmObjectConfig::DrawMode mode) const;
};
}  // namespace Eva
}  // namespace XG

namespace XG {
namespace Game {
namespace Common {

using namespace Eva;

const int DecalManager::DCU_POOL_SIZE;
const int DecalManager::DECAL_RENDER_NUM_MAX;
const int DecalManager::DECAL_RENDER_STENCIL_WRITE_MASK;
const int DecalManager::DCU_HANDLE_INVALID;

// The unit behind a handle, or null when the handle is out of range or free.
template <class Used, class Unit>
inline Unit* getUsedDCU(Used& used, Unit* units, int handle) {
    if (handle < 0 || handle >= DecalManager::DCU_POOL_SIZE) return nullptr;
    if (!used.test(handle)) return nullptr;
    return &units[handle];
}

static inline void drawObject(EmDrawContext* context, EmObject* object, const EmObjectCompiled* compiled) {
    if (compiled) {
        object->DrawCompiled(context, compiled, (EmObjectConfig::DrawMode)0);
    } else {
        object->Draw(context, (EmObjectConfig::DrawMode)0);
    }
}

// Draws the decal volume itself with Z test and write on.
static inline void drawDecalObject(EmDrawContext* context, EmObject* object, const EmObjectCompiled* compiled) {
    EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    EmMaterialContainer* materials = context->GetMaterialContainer();
    int z_enable, z_write;
    gdc->GetZBufferState(z_enable, z_write);
    context->SetDrawContextFlagOn(0x400);
    gdc->SetZBufferState(1, 1);
    drawObject(context, object, compiled);
    context->SetDrawContextFlagOff(0x400);
    gdc->SetZBufferState(z_enable, z_write);
}

// Stencil state of a draw context, saved and put back around the carving passes.
struct StencilState {
    void Save(EmDrawContext* context) {
        EmGeDeviceContext* gdc = context->GetGeDeviceContext();
        gdc->GetStencilBufferState(enable);
        gdc->GetStencilTestFunc(ref, func, read_mask, write_mask);
        gdc->GetStencilOperation(fail, zfail, pass);
    }
    void Restore(EmDrawContext* context) {
        EmGeDeviceContext* gdc = context->GetGeDeviceContext();
        gdc->SetStencilBufferState(enable);
        gdc->SetStencilTestFunc(ref, func, read_mask, write_mask);
        gdc->SetStencilOperation(fail, zfail, pass);
    }

    int enable;
    int ref;
    EmCmpType func;
    unsigned int read_mask;
    unsigned int write_mask;
    EmStencilOp fail;
    EmStencilOp zfail;
    EmStencilOp pass;
};

// Marks the decal volume in the stencil buffer: back faces, front faces, then
// the Z-tested pass that keeps only the covered pixels.
void drawCarvingStencil(EmDrawContext* context, EmObject* object, const EmObjectCompiled* compiled) {
    EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    int texture_enable = context->GetTextureEnable();
    EmTextureContainer* textures = context->GetTextureContainer();
    int material_enable = context->GetMaterialEnable();
    EmMaterialContainer* materials = context->GetMaterialContainer();
    int stencil_object_mode = context->GetStencilObjectModeEnable();
    StencilState stencil;
    stencil.Save(context);
    int z_enable, z_write;
    gdc->GetZBufferState(z_enable, z_write);
    unsigned int color_mask, color_mask_mrt;
    gdc->GetColorBufferMask(color_mask);
    gdc->GetColorBufferMaskMrt(color_mask_mrt, 1);

    context->SetTextureEnable(0);
    context->SetTextureContainer(nullptr);
    context->SetMaterialEnable(0);
    context->SetMaterialContainer(nullptr);
    context->SetStencilObjectModeEnable(1);
    gdc->SetStencilBufferState(1);
    gdc->SetZBufferState(1, 0);
    gdc->SetColorBufferMask(0);
    gdc->SetColorBufferMaskMrt(0, 1);
    context->SetCommonMaterial(5);

    gdc->SetStencilTestFunc(0x80, (EmCmpType)6, 0x80, DecalManager::DECAL_RENDER_STENCIL_WRITE_MASK);
    gdc->SetStencilOperation((EmStencilOp)1, (EmStencilOp)1, (EmStencilOp)7);
    gdc->SetCullMode((EmCullMode)2);
    drawObject(context, object, compiled);

    gdc->SetStencilTestFunc(0x80, (EmCmpType)6, 0x80, DecalManager::DECAL_RENDER_STENCIL_WRITE_MASK);
    gdc->SetStencilOperation((EmStencilOp)1, (EmStencilOp)1, (EmStencilOp)8);
    gdc->SetCullMode((EmCullMode)1);
    drawObject(context, object, compiled);

    gdc->SetZBufferState(1, 1);
    gdc->SetZTestFunc((EmCmpType)7);
    gdc->SetStencilTestFunc(0, (EmCmpType)6, DecalManager::DECAL_RENDER_STENCIL_WRITE_MASK,
                            DecalManager::DECAL_RENDER_STENCIL_WRITE_MASK);
    gdc->SetStencilOperation((EmStencilOp)1, (EmStencilOp)1, (EmStencilOp)7);
    gdc->SetCullMode((EmCullMode)2);
    drawObject(context, object, compiled);

    gdc->SetZTestFunc((EmCmpType)4);
    gdc->SetCullMode((EmCullMode)2);
    gdc->SetColorBufferMask(color_mask);
    gdc->SetColorBufferMaskMrt(color_mask_mrt, 1);
    gdc->SetZBufferState(z_enable, z_write);
    context->SetStencilObjectModeEnable(stencil_object_mode);
    stencil.Restore(context);
    gdc->SetStencilTestFunc(0, (EmCmpType)8, 0xffffffff, 0xffffffff);
    gdc->SetStencilOperation((EmStencilOp)1, (EmStencilOp)1, (EmStencilOp)1);
    context->SetTextureEnable(texture_enable);
    context->SetTextureContainer(textures);
    context->SetMaterialEnable(material_enable);
    context->SetMaterialContainer(materials);
}

DecalManager::DecalManager() : m_monitor(0), m_initialized(0), m_sub_scene(-1) {
    for (int i = 0; i < 4; i++) m_mcbf_table[0][i] = nullptr;
}

DecalManager::~DecalManager() { Finalize(); }

void DecalManager::BeginDrawCarvingDecal(EmDrawContext* context, int handle) {
    EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    gdc->PushPriority();
    gdc->SetPrioritySubScene(m_sub_scene);
    gdc->SetPriorityPass((EmPriorityPass)2);
    gdc->SetPriorityUser(0);
    gdc->ApplyPriority();
}

int DecalManager::CreateAddDecalControlUnit(const DCUParam& param) {
    MonitorLock lock(m_monitor);
    if (m_initialized) {
        int handle = allocDCU();
        if (handle != DCU_HANDLE_INVALID) {
            DecalControlUnit* dcu = getDCU(handle);
            dcu->param = param;
            appendToDCURegisteredList(handle);
            return handle;
        }
    }
    return DCU_HANDLE_INVALID;
}

void DecalManager::DrawCarvingDecal(EmDrawContext* context, EmObject* object, int handle) {
    DrawCarvingDecal(context, object, nullptr, handle);
}

void DecalManager::DrawCarvingDecal(EmDrawContext* context, EmObject* object, const EmObjectCompiled* compiled,
                                    int handle) {
    EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    if (!isAllowedToDraw(handle)) return;

    drawDecalObject(context, object, compiled);

    gdc->PushPriority();
    gdc->SetPriorityPass((EmPriorityPass)4);
    gdc->SetPriorityUser(0xfffff);
    gdc->ApplyPriority();
    drawCarvingStencil(context, object, compiled);
    gdc->PopPriority();
    gdc->ApplyPriority();
}

void DecalManager::EndDrawCarvingDecal(EmDrawContext* context, int handle) {
    EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    gdc->PopPriority();
    gdc->ApplyPriority();
}

inline void DecalManager::shutdownDecalMcbfTable() {
    for (int i = 0; i < 4; i++) {
        if (m_mcbf_table[0][i]) {
            delete m_mcbf_table[0][i];
            m_mcbf_table[0][i] = nullptr;
        }
    }
}

void DecalManager::Finalize() {
    m_initialized = 0;
    shutdownDCUManagement();
    shutdownDecalMcbfTable();
    m_sub_scene = -1;
}

int DecalManager::GetDecalControlUnitParam(DCUParam& param, int handle) const {
    MonitorLock lock(m_monitor);
    if (m_initialized) {
        const DecalControlUnit* dcu = getUsedDCU(m_dcu_used, m_dcu, handle);
        if (dcu) {
            param = dcu->param;
            return 1;
        }
    }
    return 0;
}

void DecalManager::Initialize(const InitConfig& config) {
    m_sub_scene = config.sub_scene;
    setupDecalMcbfTable();
    setupDCUManagement();
    m_initialized = 1;
}

void DecalManager::MakeDecalRenderPassTaskState(const DecalRenderPassDesc& desc) {
    RenderPass::State* state = RenderPass::GetNextTaskState();
    state->m_task.func = updateDecalManagement;
    state->m_task.name = "Update Decal Management";
    state->m_task.arg = desc.arg;
}

inline int DecalManager::isDCUUsed(int handle) const {
    if (handle < 0 || handle >= DCU_POOL_SIZE) return 0;
    return m_dcu_used.test(handle);
}

inline void DecalManager::removeFromDCURegisteredList(int handle) {
    std::vector<int>::iterator it = std::find(m_registered.begin(), m_registered.end(), handle);
    if (it != m_registered.end()) m_registered.erase(it);
}

inline void DecalManager::ReleaseDecalControlUnit(int handle) {
    MonitorLock lock(m_monitor);
    if (!m_initialized) return;
    removeFromDCURegisteredList(handle);
    if (isDCUUsed(handle)) freeDCU(handle);
}

void DecalManager::ReleaseAllDecalControlUnit() {
    MonitorLock lock(m_monitor);
    if (m_initialized) {
        for (int i = 0; i < DCU_POOL_SIZE; i++) ReleaseDecalControlUnit(i);
    }
}

int DecalManager::RevertDecalMaterial(EmMaterialContainer* container, DecalMaterialRevertInfo& info) {
    if (!m_initialized) return 0;
    for (int i = 0; i < 4; i++) {
        if (m_mcbf_table[info.m_type][i]) {
            for (int j = 0; j < container->GetSize(); j++) {
                EmMaterial* material = container->GetMaterial(j);
                if (material) material->UnregisterCallback((EmMaterialCallbackId)i, m_mcbf_table[info.m_type][i]);
            }
        }
    }
    info.Reset();
    return 1;
}

int DecalManager::SetupDecalMaterial(EmMaterialContainer* container, DecalType type, DecalMaterialRevertInfo& info) {
    if (!m_initialized) return 0;
    info.Reset();
    info.m_type = type;
    for (int i = 0; i < 4; i++) {
        if (m_mcbf_table[type][i]) {
            for (int j = 0; j < container->GetSize(); j++) {
                EmMaterial* material = container->GetMaterial(j);
                if (material) material->RegisterCallback((EmMaterialCallbackId)i, m_mcbf_table[type][i]);
            }
        }
    }
    return 1;
}

int DecalManager::UpdateDecalControlUnitParam(int handle, const DCUParam& param) {
    MonitorLock lock(m_monitor);
    if (m_initialized) {
        DecalControlUnit* dcu = getUsedDCU(m_dcu_used, m_dcu, handle);
        if (dcu) {
            dcu->param = param;
            return 1;
        }
    }
    return 0;
}

int DecalManager::allocDCU() {
    for (int i = 0; i < DCU_POOL_SIZE; i++) {
        if (!m_dcu_used.test(i)) {
            m_dcu_used.set(i);
            m_dcu[i] = DecalControlUnit();
            return i;
        }
    }
    return DCU_HANDLE_INVALID;
}

int DecalManager::appendToDCURegisteredList(int handle) {
    if (m_registered.size() < m_registered.capacity()) {
        m_registered.push_back(handle);
        return 1;
    }
    return 0;
}

void DecalManager::buildDrawableDCUList(const EmDrawContext* context) {
    int min_priority = 0x7fffffff;
    int max_priority = 0;
    for (std::vector<int>::reverse_iterator it = m_registered.rbegin(); it != m_registered.rend(); ++it) {
        if (m_drawable.size() >= m_drawable.capacity()) {
            // Full: if a lower-priority decal is drawn, drop it for this one.
            std::vector<int>::reverse_iterator found = it;
            for (; found != m_registered.rend(); ++found) {
                const DecalControlUnit* dcu = getUsedDCU(m_dcu_used, m_dcu, *found);
                if (dcu && dcu->param.priority > min_priority) break;
            }
            if (found != m_registered.rend()) {
                std::vector<int>::reverse_iterator victim = m_drawable.rbegin();
                for (; victim != m_drawable.rend(); ++victim) {
                    const DecalControlUnit* dcu = getUsedDCU(m_dcu_used, m_dcu, *victim);
                    if (dcu && dcu->param.priority == min_priority) break;
                }
                if (victim != m_drawable.rend()) {
                    m_drawable.erase(victim.base() - 1);
                    it = found;
                }
            }
        }
        if (m_drawable.size() < m_drawable.capacity()) {
            DCUParam param = getUsedDCU(m_dcu_used, m_dcu, *it)->param;
            if (!param.frustum_check || isDCUInsideViewFrustum(*it, context)) {
                m_drawable.push_back(*it);
                min_priority = min_priority < param.priority ? min_priority : param.priority;
                max_priority = max_priority > param.priority ? max_priority : param.priority;
            }
        }
    }
}

void DecalManager::freeDCU(int handle) {
    if (handle < 0 || handle >= DCU_POOL_SIZE) return;
    m_dcu_used.reset(handle);
    m_dcu[handle] = DecalControlUnit();
}

DecalManager::DecalControlUnit* DecalManager::getDCU(int handle) { return getUsedDCU(m_dcu_used, m_dcu, handle); }

int DecalManager::isDCUInsideViewFrustum(int handle, const EmDrawContext* context) {
    const DecalControlUnit* dcu = nullptr;
    if (handle >= 0 && handle < DCU_POOL_SIZE && m_dcu_used.test(handle)) dcu = &m_dcu[handle];
    if (!dcu) return 0;
    const EmShaderContext* shader = context->GetShaderContext();
    EmMatrix view, projection;
    shader->GetViewMatrix(view);
    shader->GetProjectionMatrix(projection);
    EmFrustum frustum;
    frustum.SetPerspectiveLH(projection);
    return 1;
}

void DecalManager::setupDCUManagement() {
    m_dcu_used.reset();
    for (int i = 0; i < DCU_POOL_SIZE; i++) m_dcu[i] = DecalControlUnit();
    {
        std::vector<int> empty;
        m_registered.swap(empty);
        m_registered.reserve(DCU_POOL_SIZE);
    }
    {
        std::vector<int> empty;
        m_drawable.swap(empty);
        m_drawable.reserve(DECAL_RENDER_NUM_MAX);
    }
}

void DecalManager::setupDecalMcbfTable() {
    IEmMaterialCallbackFunctor* ztest = XG_NEW DecalZTestFuncSettingMCbFunctor((EmCmpType)3, 0);
    IEmMaterialCallbackFunctor* ztest_force = XG_NEW DecalZTestFuncSettingMCbFunctor((EmCmpType)4, 1);
    IEmMaterialCallbackFunctor* stencil_test = XG_NEW SceneMaskStencilTestMCbFunctor;
    IEmMaterialCallbackFunctor* stencil_reset = XG_NEW SceneMaskStencilResetMCbFunctor;
    m_mcbf_table[0][0] = stencil_test;
    m_mcbf_table[0][1] = ztest;
    m_mcbf_table[0][2] = ztest_force;
    m_mcbf_table[0][3] = stencil_reset;
}

void DecalManager::shutdownDCUManagement() {
    ReleaseAllDecalControlUnit();
    m_dcu_used.reset();
    for (int i = 0; i < DCU_POOL_SIZE; i++) m_dcu[i] = DecalControlUnit();
    {
        std::vector<int> empty;
        m_registered.swap(empty);
    }
    {
        std::vector<int> empty;
        m_drawable.swap(empty);
    }
}

void DecalManager::updateDecalManagement(EmTask& task) {
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    DecalManager* manager = GetInstancePtr();
    if (manager && manager->m_initialized) manager->update(context);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
