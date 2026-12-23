#include "Game/Common/Chara.h"
#include "Eva/Skeleton.h"
#include "Eva/Animation.h"
#include "Eva/Model.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "DynToon/DynToonRUController.h"
#include "Eva/EmCamera.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmShaderContext.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/System/RenderSettings.h"
#include "Eva/SkeletonMotioner.h"
#include "DynToon/DynToonMaterialBlockMapper.h"
#include "Game/Common/FrameTiming.h"
#include "DynToon/DynToonMCbFunctors.h"
#include "Game/Common/CharaAttachPhysics.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/ModelResourceBase.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SceneDynToonLightManager.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/Model.h"
#include "XG/MapBodyInfo.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>

__declspec(dllimport) void* operator new(unsigned __int64 size, const char* name, int line, const char* file);
__declspec(dllimport) void operator delete(void* p, const char* name, int line, const char* file);
__declspec(dllimport) void* operator new[](unsigned __int64 size, const char* name, int line, const char* file);
__declspec(dllimport) void operator delete[](void* p, const char* name, int line, const char* file);

namespace XG {
namespace Game {
namespace Common {

// 0x14027bd40
Chara::Chara(CharaUnk30* owner, const XG::Eva::EmMatrix& world, int attach, int world_index)
    : m_monitor(0),
      m_unk30(owner),
      m_skeleton(owner->m_skeletons[owner->m_index]),
      m_unk40(owner->m_has_unka8 ? owner->m_unka8[owner->m_index] : nullptr),
      m_obj48(nullptr),
      m_obj50(nullptr),
      m_unk5a0(1),
      m_unk5a4(0),
      m_anim_index5a8(-1),
      m_unk5aa(-1),
      m_sequencer_index5ac(-1),
      m_unk5b0(0),
      m_unk5b4(-1),
      m_body_shape5b8(0),
      m_unk5bc(-1),
      m_unk5c0(-1),
      m_unk5c4(-1),
      m_unk5c8(-1),
      m_world_matrix(world),
      m_matrix610(XG::Eva::EmMathConst::mIdentity),
      m_unk650(1),
      m_buf658(nullptr),
      m_buf660(nullptr),
      m_vec670{XG::Eva::EmMathConst::vZero, XG::Eva::EmMathConst::vZero, XG::Eva::EmMathConst::vZero,
               XG::Eva::EmMathConst::vZero, XG::Eva::EmMathConst::vZero},
      m_vec6c0(XG::Eva::EmMathConst::vW),
      m_quat6d0(XG::Eva::EmMathConst::qIdentity),
      m_vec6e0(XG::Eva::EmMathConst::vZero),
      m_vec6f0(XG::Eva::EmMathConst::vW),
      m_quat700(XG::Eva::EmMathConst::qIdentity),
      m_head_yaw710(0.0f),
      m_body_yaw714(0.0f),
      m_unk718(1.0f),
      m_unk71c(1.0f),
      m_unk720(1.0f),
      m_unk724(0.0f),
      m_root_height728(0.0f),
      m_body_height72c(0.0f),
      m_unk730(1),
      m_unk734(0),
      m_world778(nullptr),
      m_unk780(0),
      m_color_fade_engine(nullptr),
      m_unk790(0),
      m_unk794(0),
      m_unk7d0(0.99f),
      m_attach7f8(attach),
      m_unk9fc(0.0f) {
    ++owner->m_instance_count;

    if (world_index >= 0 && world_index < static_cast<int>(g_chara_worlds.size()) &&
        g_chara_worlds[world_index] != nullptr) {
        m_world778 = g_chara_worlds[world_index]->m_world;
    }

    std::memset(m_arr58, 0, sizeof(m_arr58));
    std::memset(m_arr370, 0, sizeof(m_arr370));
    std::memset(m_arr3c0, 0, sizeof(m_arr3c0));
    for (int i = 0; i < 4; ++i) {
        m_group_id4d0[i] = -1;
    }
    std::memset(m_arr798, 0, sizeof(m_arr798));
    std::memset(m_range7a8, 0, sizeof(m_range7a8));

    for (int i = 0; i < 0x63; ++i) {
        void* resource = owner->Func8090(i);
        if (resource != nullptr) {
            m_arr58[i] = new (nullptr, -1, nullptr) CharaAnimation(resource);
        }
    }

    for (int i = 8; i >= 0; --i) {
        const XG::Eva::EAN_HEADER* ean = static_cast<const XG::Eva::EAN_HEADER*>(owner->Func8090(i));
        if (ean != nullptr) {
            m_obj48 = XG::Eva::CreateAnimationSequencer(ean);
            m_obj50 = XG::Eva::CreateAnimationSequencer(ean);
            m_sequencer_index5ac = static_cast<short>(i);
            break;
        }
    }

    for (int i = 0; i < 0x23; ++i) {
        const char* name = XG::Game::GetCharaNodeSlotName(i);
        int index;
        if (name == nullptr) {
            index = 0;
        } else if (m_skeleton == nullptr) {
            index = 0;
        } else {
            index = m_skeleton->FindNodeIndex(name);
            if (index < 0) {
                index = m_skeleton->GetSocketManager().FindSocketIndex(name);
                if (index >= 0) {
                    index += m_skeleton->GetNodeNum();
                }
            }
        }
        m_node_slot4e0[i] = index;
    }

    const CharaDataFile* data = owner->m_data;
    if (data != nullptr) {
        m_unk718 = data->unk30;
        m_unk71c = data->unk34;
        if (m_skeleton != nullptr) {
            if (owner->m_instance_count == 1) {
                if (m_body_shape5b8 < data->body_shape_count) {
                    const unsigned int* table =
                        data->body_shape_offset
                            ? reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(data) + data->body_shape_offset)
                            : nullptr;
                    unsigned int offset = table[m_body_shape5b8];
                    const CharaDataList<CharaDataNodeOffset>* list =
                        offset ? reinterpret_cast<const CharaDataList<CharaDataNodeOffset>*>(reinterpret_cast<const char*>(data) + offset)
                               : nullptr;
                    if (list != nullptr) {
                        for (unsigned short i = 0; i < list->count; ++i) {
                            const CharaDataNodeOffset* item = list->Get(i);
                            int node = m_skeleton->FindNodeIndex(item->GetName());
                            if (node >= 0) {
                                m_list580.push_back(
                                    CharaNodeOffset(node, XG::Eva::EmVector(item->x, item->y, item->z, 1.0f)));
                            }
                        }
                    }
                }
                vf58(m_unk30->m_costume, 0, 0.0f);
                if (m_list580.size() > 0) {
                    std::list<CharaNodeOffset>::iterator it = m_list580.begin();
                    std::list<CharaNodeOffset>::iterator end = m_list580.end();
                    do {
                        int node_num = static_cast<int>(m_skeleton->GetNodeNum());
                        if (node_num > it->node) {
                            XG::Eva::Transform& transform = m_skeleton->GetNodeLocalTransform(it->node);
                            transform.scale = it->offset * transform.scale;
                        }
                        ++it;
                    } while (it != end);
                }
                m_skeleton->CalcNodeGlobalTransforms();
            }

            int index = 0;
            if (m_attach7f8 != 0 && data->attach_offset != 0) {
                unsigned int offset =
                    *reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(data) + data->attach_offset);
                const CharaDataList<CharaDataAttach>* list =
                    offset ? reinterpret_cast<const CharaDataList<CharaDataAttach>*>(reinterpret_cast<const char*>(data) + offset)
                           : nullptr;
                if (list != nullptr) {
                    for (unsigned short i = 0; i < list->count; ++i) {
                        const CharaDataAttach* item = list->Get(i);
                        const char* name = item->GetName();
                        if (name == nullptr) {
                            continue;
                        }
                        if (m_world778 != nullptr && m_skeleton->FindNodeIndex(name) >= 0) {
                            CharaWorld778* chara_world = m_world778;
                            CharaAttachCommand command(
                                chara_world, index,
                                new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<Chara>(
                                    this, reinterpret_cast<HavokCommandCallbackFunctor<Chara>::Callback>(&Chara::OnCreateAttachBody)),
                                item);
                            CharaTaggedCommand* slot = static_cast<CharaTaggedCommand*>(chara_world->AllocCommand(9));
                            if (slot != nullptr) {
                                slot->tag = 0x80000008;
                                slot->body = command;
                            }
                        }
                        ++index;
                    }
                }
            }
        }
    }

    if (g_chara_costume_db != nullptr) {
        CharaCostumeTable* table = g_chara_costume_db->GetTable();
        if (table != nullptr) {
            const CharaCostumeEntry* entry = table->Find(m_unk30->m_chara_code, m_unk30->m_costume);
            if (entry != nullptr) {
                m_unk720 = entry->unk18;
            }
        }
    }

    if (m_skeleton != nullptr) {
        m_buf658 = new (nullptr, -1, nullptr) CharaNodeMatrix[m_skeleton->GetNodeNum()];
        m_buf660 = new (nullptr, -1, nullptr) CharaNodeMatrix[m_skeleton->GetNodeNum()];
    }

    for (int i = 0; i < 0x22; ++i) {
        m_arr3c0[i] = new (nullptr, -1, nullptr) CharaPolyObj();
        if (m_arr3c0[i] != nullptr) {
            m_arr3c0[i]->FuncE700(m_skeleton);
        }
    }

    XG::Eva::IEmColorFadeEngineHolder* holder = XG::Eva::IEmColorFadeEngineHolder::GetInstance();
    CharaColorFadeDesc desc = {0x10, 0x20};
    m_color_fade_engine = holder->CreateEngine(XG::Game::GetCharacterCode(owner->m_chara_code), &desc, nullptr);
    if (m_color_fade_engine != nullptr) {
        void* engine = m_color_fade_engine;
        m_unk30->AddColorFade(engine);
    }

    FindGripNodes();
    FindStainTechniques();
}

Chara::~Chara() {
    if (m_color_fade_engine != nullptr) {
        void* engine = m_color_fade_engine;
        m_unk30->RemoveColorFade(engine);
        XG::Eva::IEmColorFadeEngineHolder::GetInstance()->DestroyEngine(m_color_fade_engine);
        m_color_fade_engine = nullptr;
    }

    if (m_obj48 != nullptr) {
        delete m_obj48;
        m_obj48 = nullptr;
    }
    if (m_obj50 != nullptr) {
        delete m_obj50;
        m_obj50 = nullptr;
    }

    for (int i = 0; i < 0x63; ++i) {
        if (m_arr58[i] != nullptr) {
            delete m_arr58[i];
            m_arr58[i] = nullptr;
        }
    }

    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr) {
            delete m_arr3c0[i];
            m_arr3c0[i] = nullptr;
        }
    }

    for (int i = 0; i < sizeof(m_arr798) / sizeof(m_arr798[0]); ++i) {
        if (m_arr798[i] != nullptr) {
            delete m_arr798[i];
            m_arr798[i] = nullptr;
        }
    }

    if (m_world778 != nullptr) {
        m_world778->m_monitor.Lock();
    }

    std::list<CharaListEntry570>::iterator end = m_list570.end();
    for (std::list<CharaListEntry570>::iterator it = m_list570.begin();
         it != end; ++it) {
        if (it->id.IsValid() && m_world778 != nullptr) {
            m_world778->Func86F0(it->id, 1);
            m_world778->Func8560(it->id, 1);
        }
    }
    m_list570.clear();

    if (m_world778 != nullptr) {
        m_world778->m_monitor.Unlock();
    }

    if (m_buf658 != nullptr) {
        delete[] m_buf658;
        m_buf658 = nullptr;
    }
    if (m_buf660 != nullptr) {
        delete[] m_buf660;
        m_buf660 = nullptr;
    }

    m_unk30->Release();
}

// [1] Runs the three per-frame update stages.
void Chara::vf01(float dt, int arg) {
    vf02(dt);
    vf03(dt);
    vf04(dt, arg);
}

// [19]
void Chara::vf19() {
    m_unk650 = 1;
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr) {
            m_arr3c0[i]->FuncDBC0();
        }
    }
}

// [35] Detaches every part when the character leaves a different world.
void Chara::vf35(CharaWorld778* world) {
    if (m_world778 != world) {
        for (int i = 0; i < 0x22; ++i) {
            if (m_arr3c0[i] != nullptr) {
                m_arr3c0[i]->FuncDA20();
            }
        }
        m_world778 = nullptr;
    }
}

// [38]
void Chara::vf38(int value) {
    m_unk5b4 = value;
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr) {
            m_arr3c0[i]->FuncCB50(value);
        }
    }
}

// [61] Translation row of the world matrix (slot 62).
void Chara::vf61(XG::Eva::EmVector& out) {
    XG::Eva::EmMatrix m;
    vf62(m);
    out = m.Row(3);
}

// [66] Translation row of a slot matrix (slot 72).
void Chara::vf66(XG::Eva::EmVector& out, int slot) {
    XG::Eva::EmMatrix m;
    vf72(m, slot);
    out = m.Row(3);
}

// [67] Translation row of a node matrix (slot 73).
void Chara::vf67(XG::Eva::EmVector& out, int node) {
    XG::Eva::EmMatrix m;
    vf73(m, node);
    out = m.Row(3);
}

// [114]
void Chara::vf114(int index, void* arg) {
    if (index < 4 && arg != nullptr) {
        CharaPolyObj* obj = m_arr3c0[30 + index];
        if (obj != nullptr) {
            obj->FuncDFC0(arg, m_world778);
            obj->FuncC440();
        }
    }
}

// [116]
void Chara::vf116() {
    for (int i = 0; i < 4; ++i) {
        CharaPolyObj* obj = m_arr3c0[30 + i];
        if (obj != nullptr) {
            obj->FuncDD50();
            obj->FuncD9A0();
        }
    }
    for (int i = 0; i < 4; ++i) {
        m_group_id4d0[i] = -1;
    }
}

// [117]
void Chara::vf117(int id) {
    for (int i = 0; i < 4; ++i) {
        if (m_arr3c0[30 + i] != nullptr && id == m_group_id4d0[i]) {
            m_arr3c0[30 + i]->FuncD9A0();
        }
    }
}

// [127]
void Chara::vf127(int index) {
    if (static_cast<unsigned int>(index) < 2 && m_unk30->Func8090(10) != nullptr) {
        if (m_arr798[index] != nullptr) {
            delete m_arr798[index];
            m_arr798[index] = nullptr;
        }
    }
}

// [152] Removes the offset registered for a skeleton node.
void Chara::vf152(const char* node_name) {
    if (node_name == nullptr) {
        return;
    }
    int node = m_skeleton->FindNodeIndex(node_name);
    for (std::list<CharaNodeOffset>::iterator it = m_list580.begin(); it != m_list580.end(); ++it) {
        if (it->node == node) {
            m_list580.erase(it);
            return;
        }
    }
}

// [153]
void Chara::vf153() {
    m_list580.clear();
}

// [154] Updates the offset registered for a skeleton node.
void Chara::vf154(const char* node_name, const XG::Eva::EmVector& offset) {
    if (node_name == nullptr) {
        return;
    }
    int node = m_skeleton->FindNodeIndex(node_name);
    for (std::list<CharaNodeOffset>::iterator it = m_list580.begin(); it != m_list580.end(); ++it) {
        if (it->node == node) {
            it->offset = offset;
            return;
        }
    }
}

// [166]
XG::Eva::Skeleton* Chara::vf166() {
    return m_skeleton;
}

// [29] 0x140280f10
int Chara::vf29() {
    return m_unk5a4;
}

// [30] 0x140280d20
int Chara::vf30() {
    if (m_unk30 == nullptr) {
        return -1;
    }
    return m_unk30->m_chara_code;
}

// [31] 0x140281610
int Chara::vf31() {
    if (m_unk30 == nullptr) {
        return -1;
    }
    return m_unk30->m_unkc8;
}

// [33] 0x140280ef0
int Chara::vf33() {
    if (m_unk30 == nullptr) {
        return 0;
    }
    return m_unk30->m_index;
}

// [36] 0x140284150
void Chara::vf36(int value) {
    m_unk5b0 = value;
}

// [37] 0x140282f80
void Chara::vf37() {
    m_unk5b0 = 0;
}

// [76] 0x140280c70
XG::Eva::EmVector& Chara::vf76() {
    return m_vec670[0];
}

// [80] 0x140284140
void Chara::vf80(int value) {
    m_unk734 = value;
}

// [81] 0x140281a60
int Chara::vf81() {
    return m_unk734;
}

// [82] 0x1402815f0
XG::Eva::EmVector& Chara::vf82() {
    return m_vec670[2];
}

// [86] 0x140284c80
void Chara::vf86(int value) {
    m_unk5bc = value;
}

// [87] 0x140280ee0
int Chara::vf87() {
    return m_unk5bc;
}

// [88] 0x140284790
void Chara::vf88(int a, int b) {
    m_unk5c0 = a;
    m_unk5c4 = b;
}

// [89] 0x140280db0
int Chara::vf89() {
    return m_unk5c0;
}

// [90] 0x140280d90
int Chara::vf90() {
    return m_unk5c0 >= 0 ? m_unk5c4 : -1;
}

// [94] 0x140280d40
XG::Eva::EmVector& Chara::vf94() {
    return m_vec6e0;
}

// [95] 0x140284390
void Chara::vf95(const XG::Eva::EmQuat& value) {
    m_quat700 = value;
}

// [96] 0x140281600
XG::Eva::EmQuat& Chara::vf96() {
    return m_quat700;
}

// [97] 0x140280d50
float Chara::vf97() {
    return m_unk718;
}

// [98] 0x140280d60
float Chara::vf98() {
    return m_unk71c;
}

// [99] 0x140280dc0
float Chara::vf99() {
    return m_unk720;
}

// [100] 0x140283b50
void Chara::vf100(float value) {
    m_unk724 = value;
}

// [101] 0x140280d70
float Chara::vf101() {
    return m_unk724;
}

// [102] 0x1402846e0
void Chara::vf102(int value) {
    m_unk730 = value;
}

// [103] 0x140281ba0
int Chara::vf103() {
    return m_unk730;
}

// [112] 0x140280d80
void* Chara::vf112() {
    return m_color_fade_engine;
}

// [113] 0x140281a30
int Chara::vf113() {
    return m_unk5a0;
}

// [119] 0x14027f860
void Chara::vf119(int value) {
    m_unk790 = value;
}

// [120] 0x14027f870
void Chara::vf120(int value) {
    m_unk794 = value;
}

// [121] 0x140281a40
int Chara::vf121() {
    return m_unk790;
}

// [122] 0x140281a50
int Chara::vf122() {
    return m_unk794;
}

// [125] 0x140280ea0
CharaSub798* Chara::vf125(int index) {
    if (static_cast<unsigned int>(index) >= 2) {
        return nullptr;
    }
    return m_arr798[index];
}

// [138] 0x140281bb0
int Chara::vf138() {
    return m_unk40 != nullptr;
}

// [140] 0x140280c60
XG::Eva::EmMatrix& Chara::vf140() {
    return m_world_matrix;
}

// [155] 0x140280dd0
unsigned int Chara::vf155() {
    return m_body_shape5b8;
}

// [160] 0x140283b30
void Chara::vf160(float value) {
    m_unk718 = value;
}

// [161] 0x140283b40
void Chara::vf161(float value) {
    m_unk71c = value;
}

// [162] 0x140280a00
short Chara::vf162() {
    return m_anim_index5a8;
}

// [163] 0x140280a10
short Chara::vf163() {
    return m_unk5aa;
}

// [164] 0x140280970
XG::Eva::AnimationSequencer* Chara::vf164() {
    return m_obj48;
}

// [171] 0x140283f80
void Chara::vf171(float value) {
    m_unk9fc = value;
}

// [173] 0x140283b20
void Chara::vf173(int value) {
    m_unk5c8 = value;
}

// ---- #668 leaf slots ----

// [22] 0x14027e490
void Chara::vf22(short index) {
    if (static_cast<unsigned short>(index) <= 0x62 && m_arr58[index] != nullptr) {
        m_arr58[index]->Stop();
    }
}

// [32] 0x140280ce0
int Chara::vf32() {
    if (m_unk30 == nullptr || m_unk30->m_data == nullptr) {
        return -1;
    }
    int code = m_unk30->m_chara_code;
    return code == 0x66 || code == 0x67 ? 1 : m_unk30->m_data->unk2c;
}

// [45] 0x14027f010
void Chara::vf45() {
    m_sub818.m_unk0 = 0;
}

// [60] 0x140283af0
void Chara::vf60(const XG::Eva::EmMatrix& rotation) {
    m_world_matrix.Row(0) = rotation.Row(0);
    m_world_matrix.Row(1) = rotation.Row(1);
    m_world_matrix.Row(2) = rotation.Row(2);
}

// [65] 0x140280f20
int Chara::vf65(int slot) {
    if (m_skeleton == nullptr || static_cast<unsigned int>(slot) > 0x22) {
        return 0;
    }
    return m_node_slot4e0[slot];
}

// [68] 0x140281420
void Chara::vf68(XG::Eva::EmQuat& out, int slot) {
    if (static_cast<unsigned int>(slot) <= 0x22) {
        vf69(out, m_node_slot4e0[slot]);
    }
}

// [70] 0x140281530
void Chara::vf70(XG::Eva::EmVector& out, int slot) {
    if (static_cast<unsigned int>(slot) <= 0x22) {
        vf71(out, m_node_slot4e0[slot]);
    }
}

// [72] 0x140280fc0
void Chara::vf72(XG::Eva::EmMatrix& out, int slot) {
    if (static_cast<unsigned int>(slot) <= 0x22) {
        vf73(out, m_node_slot4e0[slot]);
    }
}

// [74] 0x1402816b0
void Chara::vf74(XG::Eva::EmMatrix& out) {
    out = m_world_matrix;
    out.Row(3) = out.Row(3) + (m_vec670[2] + (m_vec670[1] + m_vec670[0]));
    out.m[3][1] += m_unk724;
}

// [75] 0x140283950
void Chara::vf75(const XG::Eva::EmVector& value) {
    m_vec670[0].Set(value.x, value.y, value.z, 0.0f);
}

// [77] 0x140283ec0
void Chara::vf77(const XG::Eva::EmVector& value) {
    m_vec670[1].Set(value.x, value.y, value.z, 0.0f);
}

// [79] 0x140284360
void Chara::vf79(const XG::Eva::EmVector& value) {
    m_vec670[2].Set(value.x, value.y, value.z, 0.0f);
}

// [83] 0x140284690
void Chara::vf83(float speed) {
    if (m_anim_index5a8 == -1) {
        return;
    }
    CharaAnimation* anim = m_arr58[m_anim_index5a8];
    if (anim == nullptr) {
        return;
    }
    anim->m_speed84 = speed;
    if (m_arr58[9] != nullptr) {
        m_arr58[9]->m_speed84 = speed;
    }
    if (m_arr58[10] != nullptr) {
        m_arr58[10]->m_speed84 = speed;
    }
}

// [84] 0x140281650
float Chara::vf84() {
    return m_anim_index5a8 != -1 && m_arr58[m_anim_index5a8] != nullptr ? m_arr58[m_anim_index5a8]->m_speed84 : 1.0f;
}

// [85] 0x140281680
float Chara::vf85() {
    return m_anim_index5a8 != -1 && m_arr58[m_anim_index5a8] != nullptr ? m_arr58[m_anim_index5a8]->m_unk134 : 1.0f;
}

// [104] 0x140280940
CharaAnimation* Chara::vf104(short index) {
    if (index < 0) {
        if (m_anim_index5a8 < 0) {
            return nullptr;
        }
        return m_arr58[m_anim_index5a8];
    }
    return m_arr58[index];
}

// [105] 0x140281880
int Chara::vf105(short index) {
    if (index < 0) {
        index = m_anim_index5a8;
    }
    switch (index) {
    case 9:
    case 10:
    case 11:
    case 21:
    case 22:
        return 0;
    }
    return 1;
}

// [106] 0x140281980
int Chara::vf106(short index) {
    if (index < 0) {
        index = m_anim_index5a8;
    }
    int result = 0;
    switch (index) {
    case 0: case 1: case 2: case 3:
    case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20:
    case 40: case 41: case 42: case 43:
    case 66: case 67: case 68: case 69: case 70: case 71: case 72: case 73: case 74:
    case 75: case 76: case 77: case 78: case 79: case 80: case 81: case 82: case 83:
    case 84: case 85: case 86: case 87: case 88: case 89: case 90: case 91: case 92:
    case 93: case 94: case 96: case 97: case 98:
        result = 1;
        break;
    }
    return result;
}

// [107] 0x140280cc0
float Chara::vf107() {
    if (m_unk30 == nullptr || m_unk30->m_data == nullptr) {
        return 0.0f;
    }
    return m_unk30->m_data->unk40;
}

// [110] 0x14027e580
void Chara::vf110(int slot, int group) {
    if (static_cast<unsigned int>(group) <= 3) {
        CharaPolyObj* part = m_arr3c0[group + 30];
        if (part != nullptr) {
            part->FuncCC70(m_node_slot4e0[slot]);
        }
    }
}

// [115] 0x1402838f0
void Chara::vf115(int group, int id) {
    if (static_cast<unsigned int>(group) <= 3 && id < 10) {
        CharaPolyObj* part = m_arr3c0[group + 30];
        if (part != nullptr && part->m_unk12c != 0) {
            m_group_id4d0[group] = id;
        }
    }
}

// [126] 0x140284290
void Chara::vf126(float value) {
    if (!(value >= 0.0f)) {
        m_unk7d0 = 0.0f;
    } else {
        m_unk7d0 = value < 0.99f ? value : 0.99f;
    }
}

// [128] 0x140280e80
CharaRange7a8* Chara::vf128(int index) {
    if (index >= 2) {
        return nullptr;
    }
    return &m_range7a8[index];
}

// [129] 0x140280ec0
float Chara::vf129(int index) {
    if (static_cast<unsigned int>(index) >= 2) {
        return 0.0f;
    }
    return m_arr798[index]->Func0220();
}

// [136] 0x140281a70
int Chara::vf136(int which) {
    switch (which) {
    case 0:
        return 1;
    case 1:
        return m_sub738.m_unk18;
    case 2:
        return m_sub738.m_unk1c;
    }
    return 0;
}

// [137] 0x140282af0
void Chara::vf137() {
    m_sub7d8.m_unk1c = 1;
}

// [139] 0x140283920
void Chara::vf139(const XG::Eva::EmMatrix& world) {
    m_world_matrix = world;
}

// [156] 0x140280980
CharaPolyObj* Chara::vf156(int group, int index) {
    int base = group >= 0 ? group * 3 : 30;
    int i = base + index;
    if (i >= 0x22) {
        return nullptr;
    }
    CharaPolyObj* part = m_arr3c0[i];
    if (part == nullptr || part->m_unk12c == 0) {
        return nullptr;
    }
    return part;
}

// [158] 0x1402809c0
CharaPartModel* Chara::vf158(int group, int index) {
    int base = group >= 0 ? group * 3 : 30;
    int i = base + index;
    if (i >= 0x22) {
        return nullptr;
    }
    CharaPolyObj* part = m_arr3c0[i];
    if (part == nullptr || part->m_unk12c == 0) {
        return nullptr;
    }
    return part->FuncD990();
}

// [168] 0x140280de0
XG::DynToon::DynToonRUController* Chara::vf168(int index) {
    if (static_cast<unsigned int>(index) <= 9 && m_arr370[index] != nullptr) {
        return m_arr370[index]->GetController();
    }
    return nullptr;
}

// ---- #668 named members ----

// [5] 0x140285af0 Forwards a scaled rate to the flagged animations.
void Chara::vf05(float rate) {
    if (m_skeleton == nullptr || m_anim_index5a8 == -1) {
        return;
    }
    rate *= 60.0f;
    for (int i = 0; i < 0x63; ++i) {
        CharaAnimation* anim = m_arr58[i];
        if (anim != nullptr && (anim->m_flagsa4 & 1) != 0) {
            anim->Update(rate);
        }
    }
}

// [6] 0x1402860f0 Copies the main skeleton's global transforms into the
// secondary skeleton and recomputes its matrices.
void Chara::vf06() {
    if (m_skeleton == nullptr || m_unk40 == nullptr) {
        return;
    }
    XG::Eva::Transform* transforms = m_unk40->GetNodeGlobalTransforms();
    unsigned int count = m_unk40->GetNodeNum();
    for (unsigned int i = 0; i < count; ++i) {
        transforms[i] = m_skeleton->GetNodeGlobalTransform(i);
    }
    m_unk40->SolveNodeGlobalTransforms();
    m_unk40->CalcNodeGlobalMatrices();
    m_unk40->CalcNodeSkinMatrices(0);
}

// [25] 0x1402826e0 Deletes one animation.
void Chara::vf25(short index) {
    if (static_cast<unsigned short>(index) <= 0x62) {
        if (m_arr58[index] != nullptr) {
            delete m_arr58[index];
            m_arr58[index] = nullptr;
        }
        if (m_anim_index5a8 == index) {
            m_anim_index5a8 = -1;
        }
        if (m_unk5aa == index) {
            m_unk5aa = -1;
        }
    }
}

// [28] 0x1402831c0
void Chara::vf28() {
    if (m_unk30 == nullptr) {
        return;
    }
    for (int i = 0; i < 10; ++i) {
        if (m_skeleton != nullptr) {
            m_skeleton->UnregisterModel(i);
        }
        if (m_arr370[i] != nullptr) {
            m_arr370[i]->vf04();
        }
    }
    std::memset(m_arr370, 0, sizeof(m_arr370));
    vf26(m_unk30->m_unkd4);
}

// [34] 0x140284020 Moves every part to another world.
void Chara::vf34(CharaWorld778* world) {
    vf149();
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr) {
            m_arr3c0[i]->FuncDA20();
        }
    }
    m_world778 = world;
    if (world != nullptr) {
        vf150(0);
    }
}

// [49] 0x14027e4b0
void Chara::vf49(int group_mask) {
    unsigned int mask = group_mask != 0 ? group_mask : 0xffffffff;
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0 && (mask & (1u << (i / 3))) != 0) {
            part->FuncCB60();
        }
    }
}

// [50] 0x140283f90
void Chara::vf50(void* arg, float value, int group_mask) {
    unsigned int mask = group_mask != 0 ? group_mask : 0xffffffff;
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0 && (mask & (1u << (i / 3))) != 0) {
            part->FuncDFA0(arg, value);
        }
    }
}

// [51] 0x140283260
void Chara::vf51(int group_mask, float value) {
    unsigned int mask = group_mask != 0 ? group_mask : 0xffffffff;
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0 && (mask & (1u << (i / 3))) != 0) {
            part->FuncDDE0(value);
        }
    }
}

// [52] 0x1402844d0
void Chara::vf52(int value, int group_mask) {
    unsigned int mask = group_mask != 0 ? group_mask : 0xffffffff;
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0 && (mask & (1u << (i / 3))) != 0) {
            part->FuncE650(value);
        }
    }
    for (int i = 0; i < 4; ++i) {
        CharaPolyObj* part = m_arr3c0[30 + i];
        if (part != nullptr && part->m_unk12c != 0 && (mask & (1u << m_group_id4d0[i])) != 0) {
            part->FuncE650(value);
        }
    }
}

// [54] 0x140283b60
void Chara::vf54(int value, int group_mask) {
    std::list<CharaListEntry570>::iterator end = m_list570.end();
    for (std::list<CharaListEntry570>::iterator it = m_list570.begin(); it != end; ++it) {
        if (it->id.IsValid() && m_world778 != nullptr) {
            m_world778->Func8870(it->id, value);
        }
    }
    unsigned int mask = group_mask != 0 ? group_mask : 0xffffffff;
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0 && (mask & (1u << (i / 3))) != 0) {
            part->FuncE670(value);
        }
    }
}

// [55] 0x140282c90
void Chara::vf55(int group_mask) {
    std::list<CharaListEntry570>::iterator end = m_list570.end();
    for (std::list<CharaListEntry570>::iterator it = m_list570.begin(); it != end; ++it) {
        if (it->id.IsValid() && m_world778 != nullptr) {
            m_world778->Func8870(it->id, it->m_unk54);
        }
    }
    unsigned int mask = group_mask != 0 ? group_mask : 0xffffffff;
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0 && (mask & (1u << (i / 3))) != 0) {
            part->FuncDE00();
        }
    }
}

// [63] 0x14027cf60 Transforms a local point by the world matrix (slot 59).
void Chara::vf63(const XG::Eva::EmVector& local) {
    XG::Eva::EmVector l = local;
    __m128 rotated = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(l.x), m_world_matrix.r[0]),
                                      _mm_mul_ps(_mm_set1_ps(l.y), m_world_matrix.r[1])),
                           _mm_mul_ps(_mm_set1_ps(l.z), m_world_matrix.r[2]));
    XG::Eva::EmVector pos;
    pos.v = _mm_add_ps(_mm_loadu_ps(m_world_matrix.m[3]), rotated);
    vf59(pos);
}

// [64] 0x140280f40 Node or socket index (sockets follow the nodes).
int Chara::vf64(const char* node_name) {
    if (node_name == nullptr || m_skeleton == nullptr) {
        return 0;
    }
    int index = m_skeleton->FindNodeIndex(node_name);
    if (index < 0) {
        index = m_skeleton->GetSocketManager().FindSocketIndex(node_name);
        if (index >= 0) {
            index += m_skeleton->GetNodeNum();
        }
    }
    return index;
}

// [111] 0x1402840a0 Hides or shows every material of an attached model.
void Chara::vf111(int index, int hidden) {
    if (static_cast<unsigned int>(index) > 9) {
        return;
    }
    CharaSub370* sub = m_arr370[index];
    if (sub == nullptr) {
        return;
    }
    XG::Eva::Model* model = sub->GetModel();
    if (model == nullptr) {
        return;
    }
    XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
    if (materials == nullptr) {
        return;
    }
    for (int i = 0; i < materials->GetSize(); ++i) {
        XG::Eva::EmMaterial* material = materials->GetMaterial(i);
        if (material != nullptr) {
            XG::Eva::EmContextParameter* context = material->GetContextParameter();
            if (context != nullptr) {
                context->SetHidden(hidden);
            }
        }
    }
}

// [142] 0x1402842c0 Sets a shader parameter on one material of a model. Ids
// below 10 name a model slot of the main skeleton; larger ids encode a part
// (bits 11-14: group + 1, bits 4-11: index) and its model slot (bits 0-3).
void Chara::vf142(unsigned int id, int material, int param, const float* values, int count) {
    XG::Eva::Model* model;
    if (id < 10) {
        model = m_skeleton->GetModel(id);
    } else {
        CharaPartModel* part = vf158(((id >> 11) & 0xf) - 1, static_cast<unsigned char>(id >> 4));
        if (part == nullptr || part->m_skeleton == nullptr) {
            return;
        }
        model = part->m_skeleton->GetModel(id & 0xf);
    }
    if (model == nullptr) {
        return;
    }
    XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
    if (materials == nullptr) {
        return;
    }
    XG::Eva::EmMaterial* target = materials->GetMaterial(material);
    if (target == nullptr) {
        return;
    }
    target->SetParameter(static_cast<XG::Eva::EmShaderParamId>(param), values, count);
}

// [71] 0x140281550 Global scale of a node or socket (sockets follow the nodes).
void Chara::vf71(XG::Eva::EmVector& out, int node) {
    if (m_skeleton == nullptr) {
        return;
    }
    unsigned int nodes = m_skeleton->GetNodeNum();
    XG::Eva::SkeletonSocketManager& sockets = m_skeleton->GetSocketManager();
    unsigned int count = sockets.GetSocketNum();
    if (node < 0 || node >= static_cast<int>(count + nodes)) {
        return;
    }
    const XG::Eva::EmVector* scale;
    if (node < static_cast<int>(nodes)) {
        scale = &m_skeleton->GetNodeGlobalTransform(node).scale;
    } else {
        scale = &sockets.GetSocket(node - nodes)->m_global.scale;
    }
    out = *scale;
}

// [145] 0x140282f90 Applies the queued material parameters, newest first.
void Chara::vf145() {
    for (std::vector<CharaMaterialParam>::reverse_iterator it = m_material_params.rbegin(); it != m_material_params.rend(); ++it) {
        const CharaMaterialParam& entry = *it;
        const std::vector<float>& values = entry.values;
        XG::Eva::Model* model = m_skeleton->GetModel(entry.slot);
        if (model == nullptr) {
            continue;
        }
        XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
        if (materials == nullptr) {
            continue;
        }
        XG::Eva::EmMaterial* material = materials->GetMaterial(entry.material);
        if (material == nullptr) {
            continue;
        }
        material->SetParameter(static_cast<XG::Eva::EmShaderParamId>(entry.param), values.data(),
                               static_cast<int>(values.size()));
    }
}

// [147] 0x14027cdb0 Queues a havok attach command for a skeleton node.
void Chara::vf147(const char* node_name, const CharaDataAttach* data, int index) {
    if (m_world778 == nullptr) {
        return;
    }
    if (m_skeleton->FindNodeIndex(node_name) < 0) {
        return;
    }
    CharaWorld778* chara_world = m_world778;
    CharaAttachCommand command(chara_world, index,
                               new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<Chara>(
                                    this, reinterpret_cast<HavokCommandCallbackFunctor<Chara>::Callback>(&Chara::OnCreateAttachBody)),
                               data);
    CharaTaggedCommand* slot = static_cast<CharaTaggedCommand*>(chara_world->AllocCommand(9));
    if (slot != nullptr) {
        slot->tag = 0x80000008;
        slot->body = command;
    }
}

// [169] 0x140284f20 Unregisters and releases the attached models.
void Chara::vf169() {
    if (m_unk30 == nullptr) {
        return;
    }
    for (int i = 0; i < 10; ++i) {
        m_skeleton->UnregisterModel(i);
        if (m_arr370[i] != nullptr) {
            m_arr370[i]->vf04();
        }
    }
    std::memset(m_arr370, 0, sizeof(m_arr370));
}

// [170] 0x140280e00
XG::Eva::EmVector Chara::vf170() {
    XG::Eva::EmVector result = XG::Eva::EmMathConst::vZero;
    CharaSub370* sub = m_arr370[2];
    if (sub != nullptr) {
        for (int i = 0; i < 2; ++i) {
            result.v.m128_f32[i] = sub->FuncC0C0(i);
        }
    }
    return result;
}

// ---- #668 DynToon cluster members ----

// [39] 0x14027e5b0 Selects the main toon cluster of every body and part.
void Chara::vf39(int cluster) {
    for (int i = 0; i < 10; ++i) {
        if (m_arr370[i] != nullptr) {
            m_arr370[i]->GetController()->SetMainCluster(cluster);
        }
    }
    for (int i = 0; i < 30; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c) {
            m_arr3c0[i]->FuncCB70(cluster);
        }
    }
}

// [40] 0x14027e6d0 Selects `cluster` as the main cluster, or `fallback` where
// a controller does not have it.
void Chara::vf40(int cluster, int fallback) {
    for (int i = 0; i < 10; ++i) {
        if (m_arr370[i] != nullptr) {
            XG::DynToon::DynToonRUController* controller = m_arr370[i]->GetController();
            if (controller->IsExsistCluster(cluster)) {
                controller->SetMainCluster(cluster);
            } else if (controller->IsExsistCluster(fallback)) {
                controller->SetMainCluster(fallback);
            }
        }
    }
    for (int i = 0; i < 30; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c) {
            m_arr3c0[i]->FuncCBF0(cluster, fallback);
        }
    }
}

// [41] 0x14027e640 Selects the blend cluster of every body and part.
void Chara::vf41(int cluster) {
    for (int i = 0; i < 10; ++i) {
        if (m_arr370[i] != nullptr) {
            m_arr370[i]->GetController()->SetBlendCluster(cluster);
        }
    }
    for (int i = 0; i < 30; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c) {
            m_arr3c0[i]->FuncCBB0(cluster);
        }
    }
}

// [42] 0x140283ef0 Sets the cluster blend ratio of every body and part.
void Chara::vf42(float ratio) {
    for (int i = 0; i < 10; ++i) {
        if (m_arr370[i] != nullptr) {
            m_arr370[i]->GetController()->SetBlendRatio(ratio);
        }
    }
    for (int i = 0; i < 30; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c) {
            m_arr3c0[i]->FuncDF60(ratio);
        }
    }
}

// [43] 0x140282db0 Resets every body and part to its default cluster, unblended.
void Chara::vf43() {
    for (int i = 0; i < 10; ++i) {
        CharaSub370* body = m_arr370[i];
        if (body != nullptr) {
            XG::DynToon::DynToonRUController* controller = body->GetController();
            controller->SetMainCluster(body->FuncE010());
            controller->SetBlendCluster(body->FuncE010());
            controller->SetBlendRatio(0.0f);
        }
    }
    for (int i = 0; i < 30; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c) {
            m_arr3c0[i]->FuncDBD0();
        }
    }
}

// [24] 0x14027f310 Replaces animation `index` with one built from `resource`;
// the first suitable one also creates the two sequencers.
void Chara::vf24(short index, void* resource) {
    if (resource == nullptr) {
        return;
    }
    if (static_cast<unsigned short>(index) <= 0x62) {
        delete m_arr58[index];
        m_arr58[index] = new (nullptr, -1, nullptr) CharaAnimation(resource);
        if (m_obj48 == nullptr && vf105(index)) {
            const XG::Eva::EAN_HEADER* ean = static_cast<const XG::Eva::EAN_HEADER*>(resource);
            m_obj48 = XG::Eva::CreateAnimationSequencer(ean);
            m_obj50 = XG::Eva::CreateAnimationSequencer(ean);
            m_sequencer_index5ac = index;
        }
    }
}

// [118] 0x140284c90
void Chara::vf118() {
    for (int i = 0; i < 10; ++i) {
        CreateParts(i);
    }
    RegisterModels();
    UpdateHiddenMaterials();
    BuildMaterialGroups();
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr) {
            m_arr3c0[i]->FuncE780();
        }
    }
    vf130(1, 0);
    vf131(1, 0);
    FindGripNodes();
    UpdateToonFlags();
}

}  // namespace Common
}  // namespace Game
}  // namespace XG

namespace XG {
namespace Game {

namespace Battle {
Eva::EmQuat* MultiplyQuat(Eva::EmQuat* a, const Eva::EmQuat* b);  // 0x140098350 (CameraBase.cpp)
}  // namespace Battle

namespace Common {

// What sub_14027a830 draws a skeleton with. GUESS: names.
struct CharaDrawParam {
    // Where the model was in the previous frame.
    struct Previous {
        XG::Eva::EmMatrix world;  // +0x00
        const void* globals;      // +0x40 a matrix per node, null: the current ones
        const void* skins;        // +0x48
    };

    CharaDrawParam(XG::Eva::EmDrawContext* ctx_, const XG::Eva::EmMatrix& world_, const XG::Eva::EmMatrix& previous_,
                   const void* globals, const void* skins, const CharaSub758* list_, int pass_)
        : ctx(ctx_), world(world_) {
        previous.world = previous_;
        previous.globals = globals;
        previous.skins = skins;
        list = list_;
        pass = pass_;
    }
    XG::Eva::EmDrawContext* ctx;  // +0x00
    XG::Eva::EmMatrix world;      // +0x10
    Previous previous;            // +0x50
    const CharaSub758* list;      // +0xa0
    int pass;                     // +0xa8 bit of the pass that is drawn
};

struct CharaSimpleDrawParam {
    CharaSimpleDrawParam(XG::Eva::EmDrawContext* ctx_, const XG::Eva::EmMatrix& world_) : ctx(ctx_), world(world_) {}
    XG::Eva::EmDrawContext* ctx;  // +0x00
    XG::Eva::EmMatrix world;      // +0x10
};

void DrawSkeleton(XG::Eva::Skeleton* skeleton, const CharaDrawParam& param);              // sub_14027a830
void DrawSkeletonSimple(XG::Eva::Skeleton* skeleton, const CharaSimpleDrawParam& param);  // sub_14027b100

// ---- drawing ----

// [9] 0x14027f880
void Chara::vf09(XG::Eva::EmDrawContext* ctx) {
    if (!IsAnimationPlaying()) {
        return;
    }
    XG::Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    XG::Eva::EmMatrix world;
    vf74(world);
    if (m_sub738.m_unk1c == 0) {
        ctx->SetMaterialEnable(1);
        ctx->SetTextureEnable(1);
        ctx->SetStencilObjectModeEnable(0);
        ApplyLight(ctx, world);
        CharaDrawParam param(ctx, world, world, nullptr, nullptr, &m_sub758, 4);
        if (m_skeleton != nullptr) {
            DrawSkeleton(m_skeleton, param);
        }
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c != 0) {
            m_arr3c0[i]->DrawColor(ctx);
        }
    }
}

// [14] 0x14027fa20
void Chara::vf14(XG::Eva::EmDrawContext* ctx) {
    if (!IsAnimationPlaying()) {
        return;
    }
    XG::Eva::EmShaderContext* shader = ctx->GetShaderContext();
    XG::Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    if (m_sub738.m_unk18 != 0 && m_sub738.m_unk1c == 0) {
        ctx->SetMaterialEnable(0);
        ctx->SetTextureEnable(0);
        shader->SetSkinningEnable(1, 0);
        XG::Eva::EmCullMode cull_mode;
        device->GetCullMode(cull_mode);
        device->SetCullMode(static_cast<XG::Eva::EmCullMode>(0));
        XG::Eva::EmMatrix world;
        vf74(world);
        CharaDrawParam param(ctx, world, world, nullptr, nullptr, &m_sub758, 2);
        if (m_skeleton != nullptr) {
            DrawSkeleton(m_skeleton, param);
        }
        ctx->SetMaterialEnable(1);
        ctx->SetTextureEnable(1);
        device->SetCullMode(cull_mode);
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c != 0) {
            m_arr3c0[i]->DrawDepthAfro(ctx);
        }
    }
}

// [13] 0x14027fc10
void Chara::vf13(XG::Eva::EmDrawContext* ctx) {
    if (!IsAnimationPlaying()) {
        return;
    }
    XG::Eva::EmShaderContext* shader = ctx->GetShaderContext();
    XG::Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    if (m_sub738.m_unk1c == 0) {
        ctx->SetMaterialEnable(0);
        ctx->SetTextureEnable(0);
        shader->SetSkinningEnable(1, 0);
        XG::Eva::EmMatrix world;
        vf74(world);
        CharaDrawParam param(ctx, world, world, nullptr, nullptr, &m_sub758, 1);
        if (m_skeleton != nullptr) {
            DrawSkeleton(m_skeleton, param);
        }
        ctx->SetMaterialEnable(1);
        ctx->SetTextureEnable(1);
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c != 0) {
            m_arr3c0[i]->DrawDepth(ctx);
        }
    }
}

// [11] 0x14027fdc0
void Chara::vf11(XG::Eva::EmDrawContext* ctx) {
    XG::Eva::EmShaderContext* shader = ctx->GetShaderContext();
    XG::Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    ctx->SetMaterialEnable(0);
    ctx->SetTextureEnable(0);
    shader->SetSkinningEnable(1, 0);
    XG::Eva::EmMatrix world;
    vf74(world);
    CharaSimpleDrawParam param(ctx, world);
    if (m_skeleton != nullptr) {
        DrawSkeletonSimple(m_skeleton, param);
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c != 0) {
            m_arr3c0[i]->DrawShadow(ctx);
        }
    }
    ctx->SetMaterialEnable(1);
    ctx->SetTextureEnable(1);
    device->SetClipPlaneFlag(0);
    ctx->SetPrevPaletteMatrixEnable(0);
}

// [10] 0x14027fef0
void Chara::vf10(XG::Eva::EmDrawContext* ctx) {
    System::RenderSettingDesc desc;
    System::RenderSettings::GetDesc(desc);
    if (desc.unk0c <= 0 || !IsAnimationPlaying()) {
        return;
    }
    XG::Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    XG::Eva::EmMatrix world;
    vf74(world);
    if (m_sub738.m_unk1c == 0) {
        ctx->SetMaterialEnable(1);
        ctx->SetTextureEnable(1);
        ctx->SetStencilObjectModeEnable(0);
        CharaSimpleDrawParam param(ctx, world);
        if (m_unk40 != nullptr) {
            DrawSkeletonSimple(m_unk40, param);
        }
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c != 0) {
            m_arr3c0[i]->DrawColor(ctx);
        }
    }
}

// [12] 0x140280060
void Chara::vf12(XG::Eva::EmDrawContext* ctx) {
    XG::Eva::EmShaderContext* shader = ctx->GetShaderContext();
    XG::Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    ctx->SetMaterialEnable(0);
    ctx->SetTextureEnable(0);
    shader->SetSkinningEnable(1, 0);
    XG::Eva::EmMatrix world;
    vf74(world);
    CharaSimpleDrawParam param(ctx, world);
    if (m_unk40 != nullptr) {
        DrawSkeletonSimple(m_unk40, param);
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c != 0) {
            m_arr3c0[i]->DrawShadow(ctx);
        }
    }
    ctx->SetMaterialEnable(1);
    ctx->SetTextureEnable(1);
    device->SetClipPlaneFlag(0);
    ctx->SetPrevPaletteMatrixEnable(0);
}

// [16] 0x140280190
void Chara::vf16(XG::Eva::EmDrawContext* ctx) {
    if (!IsAnimationPlaying()) {
        return;
    }
    XG::Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    if (m_sub738.m_unk1c != 0) {
        XG::Eva::EmMatrix world;
        vf74(world);
        ctx->SetMaterialEnable(1);
        ctx->SetTextureEnable(1);
        ApplyLight(ctx, world);
        CharaDrawParam param(ctx, world, world, nullptr, nullptr, &m_sub758, 8);
        if (m_skeleton != nullptr) {
            DrawSkeleton(m_skeleton, param);
        }
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c != 0) {
            m_arr3c0[i]->DrawSubColor(ctx);
        }
    }
}

// [18] 0x140280320
void Chara::vf18(XG::Eva::EmDrawContext* ctx) {
    if (!IsAnimationPlaying()) {
        return;
    }
    XG::Eva::EmShaderContext* shader = ctx->GetShaderContext();
    XG::Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    if (m_sub738.m_unk1c != 0 && m_sub738.m_unk18 != 0) {
        ctx->SetMaterialEnable(0);
        ctx->SetTextureEnable(0);
        shader->SetSkinningEnable(1, 0);
        XG::Eva::EmCullMode cull_mode;
        device->GetCullMode(cull_mode);
        device->SetCullMode(static_cast<XG::Eva::EmCullMode>(0));
        XG::Eva::EmMatrix world;
        vf74(world);
        CharaDrawParam param(ctx, world, world, nullptr, nullptr, &m_sub758, 0x20);
        if (m_skeleton != nullptr) {
            DrawSkeleton(m_skeleton, param);
        }
        ctx->SetMaterialEnable(1);
        ctx->SetTextureEnable(1);
        device->SetCullMode(cull_mode);
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c != 0) {
            m_arr3c0[i]->DrawSubDepthAfro(ctx);
        }
    }
}

// [17] 0x140280510
void Chara::vf17(XG::Eva::EmDrawContext* ctx) {
    if (!IsAnimationPlaying()) {
        return;
    }
    XG::Eva::EmShaderContext* shader = ctx->GetShaderContext();
    XG::Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    if (m_sub738.m_unk1c != 0) {
        ctx->SetMaterialEnable(0);
        ctx->SetTextureEnable(0);
        shader->SetSkinningEnable(1, 0);
        XG::Eva::EmMatrix world;
        vf74(world);
        CharaDrawParam param(ctx, world, world, nullptr, nullptr, &m_sub758, 0x10);
        if (m_skeleton != nullptr) {
            DrawSkeleton(m_skeleton, param);
        }
        ctx->SetMaterialEnable(1);
        ctx->SetTextureEnable(1);
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c != 0) {
            m_arr3c0[i]->DrawSubDepth(ctx);
        }
    }
}

// [15] 0x1402806c0 Draws with the pose of the previous frame (motion blur) and keeps this one.
void Chara::vf15(XG::Eva::EmDrawContext* ctx) {
    if (!IsAnimationPlaying()) {
        return;
    }
    XG::Eva::EmShaderContext* shader = ctx->GetShaderContext();
    XG::Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    ctx->SetMaterialEnable(0);
    ctx->SetTextureEnable(0);
    shader->SetSkinningEnable(1, 0);
    XG::Eva::EmMatrix world;
    vf74(world);
    const XG::Eva::EmMatrix* previous = &m_matrix610;
    const void* globals = m_buf658;
    const void* skins = m_buf660;
    if (m_unk650 != 0) {
        previous = &world;
        if (m_skeleton != nullptr) {
            globals = m_skeleton->GetNodeGlobalMatrices();
            skins = m_skeleton->GetNodeSkinMatrices();
        }
        m_unk650 = 0;
    }
    CharaDrawParam param(ctx, world, *previous, globals, skins, nullptr, 0);
    if (m_skeleton != nullptr) {
        DrawSkeleton(m_skeleton, param);
        if (ctx->GetPrevPaletteMatrixEnable()) {
            m_matrix610 = world;
            std::memcpy(m_buf658, m_skeleton->GetNodeGlobalMatrices(), m_skeleton->GetNodeNum() * sizeof(XG::Eva::EmMatrix));
            std::memcpy(m_buf660, m_skeleton->GetNodeSkinMatrices(), m_skeleton->GetNodeNum() * sizeof(XG::Eva::EmMatrix));
        }
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && m_arr3c0[i]->m_unk12c != 0) {
            m_arr3c0[i]->DrawVelocity(ctx);
        }
    }
    ctx->SetMaterialEnable(1);
    ctx->SetTextureEnable(1);
}

// ---- matrices ----

// The product a * b.
static __forceinline XG::Eva::EmMatrix Multiply(const XG::Eva::EmMatrix& a, const XG::Eva::EmMatrix& b) {
    XG::Eva::EmMatrix out = a;
    for (int i = 0; i < 4; ++i) {
        const XG::Eva::EmVector row = out.Row(i);
        out.r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.w), b.r[3]), _mm_mul_ps(_mm_set1_ps(row.z), b.r[2])),
                              _mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.x), b.r[0]), _mm_mul_ps(_mm_set1_ps(row.y), b.r[1])));
    }
    return out;
}
// Puts `local` in front of `world`.
static __forceinline XG::Eva::EmMatrix& PreMultiply(XG::Eva::EmMatrix& world, const XG::Eva::EmMatrix& local) {
    world = Multiply(local, world);
    return world;
}
static __forceinline XG::Eva::EmVector& PostTurn(XG::Eva::EmVector& rotation, const XG::Eva::EmVector& turn) {
    XG::Eva::EmVector copy = rotation;
    rotation = *reinterpret_cast<const XG::Eva::EmVector*>(
        Battle::MultiplyQuat(reinterpret_cast<XG::Eva::EmQuat*>(&copy), reinterpret_cast<const XG::Eva::EmQuat*>(&turn)));
    return rotation;
}

// [62] 0x140280a20 World matrix of the root node of the animation.
void Chara::vf62(XG::Eva::EmMatrix& out) {
    out = m_world_matrix;
    if (m_anim_index5a8 != -1) {
        CharaAnimation* anim = m_arr58[m_anim_index5a8];
        if (anim != nullptr) {
            XG::Eva::EmMatrix world;
            vf74(world);
            out = Multiply(m_skeleton->GetNodeGlobalMatrix(m_node_slot4e0[anim->m_play.unknown24]), world);
        }
    }
}

// [172] 0x140280cb0
int Chara::vf172() {
    return m_unk5c8;
}

// [73] 0x140280fe0 World matrix of a node or socket (sockets follow the nodes).
void Chara::vf73(XG::Eva::EmMatrix& out, int node) {
    if (m_skeleton == nullptr) {
        return;
    }
    unsigned int nodes = m_skeleton->GetNodeNum();
    XG::Eva::SkeletonSocketManager& sockets = m_skeleton->GetSocketManager();
    unsigned int count = sockets.GetSocketNum();
    if (node < 0 || node >= static_cast<int>(count + nodes)) {
        return;
    }
    XG::Eva::EmMatrix world;
    vf74(world);
    if (node < static_cast<int>(nodes)) {
        out = PreMultiply(world, m_skeleton->GetNodeGlobalMatrix(node));
    } else {
        out = PreMultiply(world, sockets.GetSocket(node - nodes)->m_global_matrix);
    }
}

// [69] 0x140281440 World rotation of a node or socket.
void Chara::vf69(XG::Eva::EmQuat& out, int node) {
    if (m_skeleton == nullptr) {
        return;
    }
    unsigned int nodes = m_skeleton->GetNodeNum();
    XG::Eva::SkeletonSocketManager& sockets = m_skeleton->GetSocketManager();
    unsigned int count = sockets.GetSocketNum();
    if (node < 0 || node >= static_cast<int>(count + nodes)) {
        return;
    }
    XG::Eva::EmMatrix world;
    vf74(world);
    XG::Eva::EmVector rotation;
    Battle::SetRotationFromBasis(&rotation, &world);
    XG::Eva::EmVector& result = reinterpret_cast<XG::Eva::EmVector&>(out);
    if (node < static_cast<int>(nodes)) {
        result = PostTurn(rotation, m_skeleton->GetNodeGlobalTransform(node).rotate);
    } else {
        result = PostTurn(rotation, sockets.GetSocket(node - nodes)->m_global.rotate);
    }
}

// [108] 0x1402818b0 Whether the camera is within the radius of the character.
int Chara::vf108(const XG::Eva::EmCamera* camera, float scale, int fixed, int near_slot) {
    if (camera == nullptr || m_unk30 == nullptr || m_unk30->m_data == nullptr) {
        return 0;
    }
    scale *= m_unk30->m_data->unk44;
    if (fixed != 0) {
        scale = 0.65f;
    }
    XG::Eva::EmVector position;
    scale *= scale;
    if (near_slot != 0) {
        vf66(position, 1);
    } else {
        vf66(position, 4);
    }
    XG::Eva::EmVector delta;
    delta.v = _mm_sub_ps(camera->GetPosition().v, position.v);
    if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z < scale) {
        return 1;
    }
    return 0;
}


// ---- detail level, clusters, parts ----

// Takes the skeleton of the resource, which has just been loaded.
__forceinline void Chara::LoadSkeleton() {
    m_skeleton = m_unk30->m_skeletons[m_unk30->m_index];
    m_unk40 = m_unk30->m_has_unka8 ? m_unk30->m_unka8[m_unk30->m_index] : nullptr;
    for (int i = 0; i < 0x23; ++i) {
        m_node_slot4e0[i] = vf64(XG::Game::GetCharaNodeSlotName(i));
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr) {
            m_arr3c0[i]->FuncE700(m_skeleton);
        }
    }
    vf28();
    vf58(m_body_shape5b8, 0, 0.0f);
}

// [7] 0x140285b60 Loads the detail level that fits the distance to the
// camera. Returns whether a level is being loaded.
int Chara::vf07(const CharaLodParam& param, float dt) {
    if (param.camera == nullptr) {
        return 0;
    }
    if (m_unk30->m_state16c != 8) {
        m_unk30->Poll();
        if (m_unk30->m_state16c == 8) {
            LoadSkeleton();
            m_unk780 = param.interval;
        }
        return 1;
    }
    m_unk780 -= dt;
    if (m_unk780 > 0.0f) {
        return 0;
    }
    XG::Eva::EmVector delta;
    delta.v = _mm_sub_ps(m_world_matrix.r[3], param.camera->GetPosition().v);
    float distance = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    if (distance < param.distance[0]) {
        if (m_unk30->m_index != 0) {
            m_unk30->vf01(param.flags & ~0xe, 0x80);
        }
    } else if (distance < param.distance[1]) {
        if (m_unk30->m_index != 1) {
            m_unk30->vf01((param.flags & ~0xe) | 2, 0x80);
        }
    } else if (distance < param.distance[2]) {
        if (m_unk30->m_index != 2) {
            m_unk30->vf01((param.flags & ~0xe) | 4, 0x80);
        }
    } else {
        if (m_unk30->m_index != 3) {
            m_unk30->vf01((param.flags & ~0xe) | 8, 0x80);
        }
    }
    return m_unk30->m_state16c != 8;
}

// [8] 0x140285d90 Loads the detail level the flags name.
int Chara::vf08(const CharaLodParam& param, float dt) {
    if (param.camera == nullptr) {
        return 0;
    }
    if (m_unk30->m_state16c != 8) {
        m_unk30->Poll();
        if (m_unk30->m_state16c == 8) {
            LoadSkeleton();
            m_unk780 = param.interval;
        }
        return 1;
    }
    m_unk780 -= dt;
    if (m_unk780 > 0.0f) {
        return 0;
    }
    int level = 0;
    int flag = 0;
    if (param.flags & 2) {
        level = 1;
        flag = 2;
    } else if (param.flags & 4) {
        level = 2;
        flag = 4;
    } else if (param.flags & 8) {
        level = 3;
        flag = 8;
    }
    if (m_unk30->m_index != level) {
        m_unk30->vf01((param.flags & ~0xe) | flag, 0x80);
    }
    return m_unk30->m_state16c != 8;
}

// [4] 0x140285f60 Updates the parts.
void Chara::vf04(float dt, int arg) {
    if (m_skeleton == nullptr) {
        return;
    }
    if (dt > 0.0f) {
        vf146(dt, m_sub7d8.m_unk1c);
    }
    XG::Eva::EmMatrix world;
    vf74(world);
    for (int i = 0; i < 0x22; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part == nullptr || part->m_unk12c == 0) {
            continue;
        }
        part->Update(dt, world, arg);
        CharaSub370* model = part->GetModel();
        if (m_world778 != nullptr && part->FuncD990() == nullptr && IsAnimationPlaying() && model != nullptr &&
            model->FuncE060() != 0 && model->FuncDFA0() <= 1) {
            part->CreatePhysics(m_world778);
            part->Update(0.0f, world, 0);
        }
    }
    if (m_sub7d8.m_unk1c != 0) {
        m_sub7d8.m_unk1c = 0;
    }
}

// [44] 0x140281bc0 Saves the toon clusters of the models.
void Chara::vf44() {
    if (m_sub818.m_unk0 == 1) {
        return;
    }
    for (int i = 0; i < 10; ++i) {
        if (m_arr370[i] != nullptr) {
            XG::DynToon::DynToonRUController* controller = m_arr370[i]->GetController();
            CharaSub818::Clusters& saved = m_sub818.bodies[i];
            saved.main = controller->GetMainCluster();
            saved.blend = controller->GetBlendCluster();
            saved.ratio = controller->GetBlendRatio();
        }
    }
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0 && part->GetModel() != nullptr) {
            XG::DynToon::DynToonRUController* controller = part->GetModel()->GetController();
            CharaSub818::Clusters& saved = m_sub818.parts[i];
            saved.main = controller->GetMainCluster();
            saved.blend = controller->GetBlendCluster();
            saved.ratio = controller->GetBlendRatio();
        }
    }
    m_sub818.m_unk0 = 1;
}

// [46] 0x140282e80 Brings the saved toon clusters back.
void Chara::vf46() {
    if (m_sub818.m_unk0 == 0) {
        return;
    }
    for (int i = 0; i < 10; ++i) {
        if (m_arr370[i] != nullptr) {
            XG::DynToon::DynToonRUController* controller = m_arr370[i]->GetController();
            CharaSub818::Clusters& saved = m_sub818.bodies[i];
            controller->SetMainCluster(saved.main);
            controller->SetBlendCluster(saved.blend);
            controller->SetBlendRatio(saved.ratio);
        }
    }
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0) {
            const CharaSub818::Clusters& saved = m_sub818.parts[i];
            part->FuncCB70(saved.main);
            part->FuncCBB0(saved.blend);
            part->FuncDF60(saved.ratio);
        }
    }
}

// [48] 0x140283870
void Chara::vf48(void* arg, int group_mask) {
    unsigned int mask = group_mask != 0 ? group_mask : 0xffffffff;
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0 && (mask & (1u << (static_cast<unsigned int>(i) / 3)))) {
            part->Play(*static_cast<const CharaAttach::Animation*>(arg));
        }
    }
}

// [53] 0x1402845a0
void Chara::vf53(int value, int group_mask) {
    unsigned int mask = group_mask != 0 ? group_mask : 0xffffffff;
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0 && (mask & (1u << (static_cast<unsigned int>(i) / 3)))) {
            CharaAttachPhysics* model = static_cast<CharaAttachPhysics*>(part->GetPhysics());
            if (model != nullptr) {
                model->m_carry = value != 0;
            }
        }
    }
    for (int i = 0; i < 4; ++i) {
        CharaPolyObj* part = m_arr3c0[30 + i];
        if (part != nullptr && part->m_unk12c != 0 && (mask & (1u << m_group_id4d0[i]))) {
            CharaAttachPhysics* model = static_cast<CharaAttachPhysics*>(part->GetPhysics());
            if (model != nullptr) {
                model->m_carry = value != 0;
            }
        }
    }
}

// [56] 0x140281aa0 Whether every body of the physics world exists.
int Chara::vf56() {
    if (m_world778 == nullptr || m_list570.empty()) {
        return 0;
    }
    for (std::list<CharaListEntry570>::iterator it = m_list570.begin(); it != m_list570.end(); ++it) {
        if (!it->id.IsValid()) {
            return 0;
        }
    }
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0) {
            CharaAttachPhysics* model = static_cast<CharaAttachPhysics*>(part->GetPhysics());
            if (model == nullptr) {
                return 0;
            }
            for (int j = 0; j < model->GetBodyNum(); ++j) {
                CharaPartBody* body = model->GetBody(j);
                if (body == nullptr || !body->m_id.IsValid()) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

// [59] 0x140283980 Moves the character; the root of the animation that plays
// is held in place.
void Chara::vf59(const XG::Eva::EmVector& pos) {
    m_world_matrix.Row(3) = pos;
    if (m_anim_index5a8 == -1) {
        return;
    }
    const CharaAnimation* anim = m_arr58[m_anim_index5a8];
    if (anim == nullptr || !(anim->m_flagsa4 & CharaAnimation::FLAG_PLAYING) || m_sub758.m_unk18 != 0 ||
        !(anim->m_play.flags & 0x8007)) {
        return;
    }
    const XG::Eva::Transform& root = m_skeleton->GetNodeGlobalTransform(m_node_slot4e0[0]);
    m_vec670[0] = XG::Eva::EmMathConst::vZero;
    bool twice = (static_cast<unsigned int>(anim->m_play.flags) >> 15) & 1;
    if (anim->m_play.flags & 1) {
        m_vec670[0].x = -root.translate.x;
    } else if (twice) {
        m_vec670[0].x = root.translate.x * -2.0f;
    }
    if (anim->m_play.flags & 2) {
        m_vec670[0].y = -root.translate.y;
    } else if (twice) {
        m_vec670[0].y = root.translate.y * -2.0f;
    }
    if (anim->m_play.flags & 4) {
        m_vec670[0].z = -root.translate.z;
    } else if (twice) {
        m_vec670[0].z = root.translate.z * -2.0f;
    }
    m_vec670[0].v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(m_vec670[0].x), m_world_matrix.r[0]),
                                          _mm_mul_ps(_mm_set1_ps(m_vec670[0].y), m_world_matrix.r[1])),
                               _mm_mul_ps(_mm_set1_ps(m_vec670[0].z), m_world_matrix.r[2]));
    m_vec670[0].w = 0.0f;
}

// [23] 0x140282b00
void Chara::vf23() {
    vf28();
    vf19();
    vf130(1, 0);
    vf131(1, 0);
    vf58(m_unk30->m_costume, 0, 0.0f);
    m_vec670[3] = XG::Eva::EmMathConst::vZero;
    m_vec670[4] = XG::Eva::EmMathConst::vZero;
    m_vec6c0 = XG::Eva::EmMathConst::vW;
    m_quat6d0 = XG::Eva::EmMathConst::qIdentity;
    m_vec6e0 = XG::Eva::EmMathConst::vZero;
    m_vec6f0 = XG::Eva::EmMathConst::vW;
    m_unk9fc = 0.0f;
    for (unsigned int i = 0; i < 10; ++i) {
        vf91(i, 0.0f, 3);
    }
}

// [91] 0x140283c30 Sets a value of the materials of a body part that use one
// of the techniques of the list.
void Chara::vf91(int index, float value, int flags) {
    if (static_cast<unsigned int>(index) >= 10) {
        return;
    }
    XG::Eva::Model* model = m_skeleton->GetModel(index);
    if (model == nullptr) {
        return;
    }
    XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
    if (materials == nullptr) {
        return;
    }
    for (int i = 0; i < materials->GetSize(); ++i) {
        XG::Eva::EmMaterial* material = materials->GetMaterial(i);
        int technique = material->GetTechIndex();
        if (m_sub738.Has(technique)) {
            if (flags & 1) {
                material->SetParameter(static_cast<XG::Eva::EmShaderParamId>(0x27), &value, 1);
            }
            if (flags & 2) {
                material->SetParameter(static_cast<XG::Eva::EmShaderParamId>(0x28), &value, 1);
            }
        }
    }
    for (int i = index * 3; i < index * 3 + 3; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part == nullptr || part->m_unk12c == 0) {
            continue;
        }
        const XG::Eva::EmMaterialContainer* part_materials = part->GetMaterials();
        if (part_materials == nullptr) {
            continue;
        }
        for (int j = 0; j < part_materials->GetSize(); ++j) {
            int technique = part_materials->GetMaterial(j)->GetTechIndex();
            if (m_sub738.Has(technique)) {
                if (flags & 1) {
                    part->SetMaterialParameter(j, static_cast<XG::Eva::EmShaderParamId>(0x27), value);
                }
                if (flags & 2) {
                    part->SetMaterialParameter(j, static_cast<XG::Eva::EmShaderParamId>(0x28), value);
                }
            }
        }
    }
}

// [123] 0x14027f3f0
void Chara::vf123(int index, void* resource) {
    if (m_unk30 == nullptr || static_cast<unsigned int>(index) >= 2) {
        return;
    }
    void* animations = m_unk30->Func8140();
    if (animations == nullptr) {
        animations = m_unk30->Func8090(10);
    }
    if (animations != nullptr && resource != nullptr) {
        if (m_arr798[index] != nullptr) {
            delete m_arr798[index];
            m_arr798[index] = nullptr;
        }
        m_arr798[index] = new (nullptr, -1, nullptr) CharaSub798(animations, resource);
        std::memset(&m_range7a8[index], 0, sizeof(m_range7a8[index]));
    }
}

// [124] 0x140284160
void Chara::vf124(int index, int id, float a, int kind, float b, int c, float frame) {
    if (static_cast<unsigned int>(index) >= 2) {
        return;
    }
    CharaSub798* sub = m_arr798[index];
    if (sub == nullptr) {
        return;
    }
    sub->Func0290(id);
    sub->Func0340(a);
    sub->Func03A0(kind);
    sub->Func0370(b);
    sub->m_unk00 = c;
    if (frame > 0.0f) {
        sub->Func0280(frame);
    }
    XG::Eva::AnimationSequencer* sequencer = GetSequencer(10);
    if (sequencer != nullptr) {
        sub->Func0240(sequencer);
        m_range7a8[index].id = id;
        m_range7a8[index].unk04 = a;
        m_range7a8[index].unk0c = b;
        m_range7a8[index].kind = kind;
        m_range7a8[index].unk10 = c;
    }
}

// [135] 0x1402846f0
void Chara::vf135(int value) {
    for (int i = 0; i < 10; ++i) {
        CharaSub370* body = GetBody(i);
        if (body != nullptr) {
            CharaSubBufferLink* link = body->FuncDFB0(1);
            if (link != nullptr) {
                link->m_unk08 = value;
            }
        }
    }
    for (int i = 0; i < 0x22; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0) {
            part->SetSubBufferValue(value);
        }
    }
}

// [143] 0x140281cf0 Queues the current value of a material parameter.
void Chara::vf143(unsigned int id, int material, int param, int count) {
    XG::Eva::Skeleton* skeleton;
    unsigned int slot;
    if (id < 10) {
        skeleton = m_skeleton;
        slot = id;
    } else {
        int group = ((id >> 11) & 0xf) - 1;
        int index = (id >> 4) & 0xff;
        slot = id & 0xf;
        CharaPartModel* part = vf158(group, index);
        if (part == nullptr) {
            return;
        }
        skeleton = part->m_skeleton;
        if (skeleton == nullptr) {
            return;
        }
    }
    XG::Eva::Model* model = skeleton->GetModel(slot);
    if (model == nullptr) {
        return;
    }
    XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
    if (materials == nullptr) {
        return;
    }
    XG::Eva::EmMaterial* target = materials->GetMaterial(material);
    if (target == nullptr) {
        return;
    }
    std::vector<float> values;
    values.resize(count);
    target->GetParameter(static_cast<XG::Eva::EmShaderParamId>(param), values.data(), count);
    m_material_params.emplace_back(id, material, param, count, values.data());
}

// [144] 0x14027f020 Drops the queued material parameters.
void Chara::vf144() {
    m_material_params.clear();
}

// [148] 0x14027f500 Takes one attachment out of the physics world.
void Chara::vf148(const char* node_name, int index) {
    if (m_world778 != nullptr) {
        m_world778->m_monitor.Lock();
    }
    int node = m_skeleton->FindNodeIndex(node_name);
    for (std::list<CharaListEntry570>::iterator it = m_list570.begin(); it != m_list570.end(); ++it) {
        if (it->node == node && it->index == index) {
            if (it->id.IsValid() && m_world778 != nullptr) {
                m_world778->Func86F0(it->id, 1);
                m_world778->Func8560(it->id, 1);
            }
            m_list570.erase(it);
            break;
        }
    }
    if (m_world778 != nullptr) {
        m_world778->m_monitor.Unlock();
    }
}

// [149] 0x14027f600 Takes every attachment out of the physics world.
void Chara::vf149() {
    if (m_world778 != nullptr) {
        m_world778->m_monitor.Lock();
    }
    for (CharaListEntry570& entry : m_list570) {
        if (entry.id.IsValid() && m_world778 != nullptr) {
            m_world778->Func86F0(entry.id, 1);
            m_world778->Func8560(entry.id, 1);
        }
    }
    m_list570.clear();
    if (m_world778 != nullptr) {
        m_world778->m_monitor.Unlock();
    }
}

// [150] 0x140281e90 Puts the attachments into the physics world again.
void Chara::vf150(int value) {
    if (m_attach7f8 != 0) {
        const CharaDataFile* data = m_unk30->m_data;
        if (data != nullptr && data->attach_offset != 0) {
            const CharaDataList<CharaDataAttach>* list =
                data->At<CharaDataList<CharaDataAttach> >(*data->At<unsigned int>(data->attach_offset));
            if (list != nullptr) {
                int index = 0;
                for (unsigned short i = 0; i < list->count; ++i) {
                    const CharaDataAttach* attach = list->Get(i);
                    const char* name = attach->GetName();
                    if (name != nullptr) {
                        vf147(name, attach, index);
                        ++index;
                    }
                }
            }
        }
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr && value == 0) {
            m_arr3c0[i]->FuncDA20();
        }
    }
}

// [151] 0x14027ce90 Moves a node of the skeleton by an offset.
void Chara::vf151(const char* node_name, const XG::Eva::EmVector& offset) {
    if (node_name == nullptr) {
        return;
    }
    int node = m_skeleton->FindNodeIndex(node_name);
    if (node >= 0) {
        vf152(node_name);
        m_list580.push_back(CharaNodeOffset(node, offset));
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

namespace Game {

int IsTransformedCode(int code);  // sub_1402900c0 (GUESS: name)

namespace Battle {
void InvertMatrix(Eva::EmMatrix* out, const Eva::EmMatrix* matrix);            // 0x140096320
void MatrixFromQuat(Eva::EmMatrix* out, const Eva::EmQuat* q);                 // 0x140096e50
void GetEulerAngles(const Eva::EmQuat* q, float* x, float* y, float* z);       // 0x1400afb10
}  // namespace Battle

namespace Common {

int AcceptAnimator(XG::Eva::Skeleton* skeleton, XG::Eva::SkeletonAnimator& animator);  // sub_14027aee0
void QuatFromEulerAngles(XG::Eva::EmQuat* out, const XG::Eva::EmVector* angles);       // sub_1402843a0

static __forceinline const XG::Eva::EmVector& AsVector(const XG::Eva::EmQuat& q) {
    return reinterpret_cast<const XG::Eva::EmVector&>(q);
}
static __forceinline XG::Eva::EmVector* MultiplyRotation(XG::Eva::EmVector* a, const XG::Eva::EmVector* b) {
    return reinterpret_cast<XG::Eva::EmVector*>(
        Battle::MultiplyQuat(reinterpret_cast<XG::Eva::EmQuat*>(a), reinterpret_cast<const XG::Eva::EmQuat*>(b)));
}

// ---- models ----

// Lets animation `index` follow the sequencer of the model of a body part.
__forceinline void Chara::SyncAnimation(int body, int index) {
    if (m_arr370[body] == nullptr) {
        return;
    }
    XG::Eva::AnimationSequencer* sequencer = m_arr370[body]->GetSequencer();
    if (sequencer != nullptr) {
        if (m_arr58[index] == nullptr) {
            m_arr58[index] = new (nullptr, -1, nullptr) CharaAnimation(const_cast<XG::Eva::EAN_HEADER*>(sequencer->GetResource()));
        }
        m_arr58[index]->SetSequencer(sequencer);
        if (m_unk30->Func8090(index) == nullptr) {
            m_arr58[index]->Play(0, 0.0f);
        }
    } else if (m_arr58[index] != nullptr) {
        m_arr58[index]->SetSequencer(nullptr);
    }
}

// [26] 0x14027e7a0 Takes the models of a part set.
void Chara::vf26(int value) {
    if (m_unk30 == nullptr) {
        return;
    }
    m_unk5a4 = value;
    m_unk30->Func7910(value, m_arr370);
    CharaPartSet* set = m_unk30->Func8150(value);
    if (set != nullptr) {
        std::list<CharaSub370*> models;
        set->FuncD1F0(&models);
        int count = 0;
        for (CharaSub370* model : models) {
            CharaPolyObj* part = m_arr3c0[30 + count];
            if (part != nullptr) {
                part->FuncDFC0(model, m_world778);
                part->FuncC440();
                int id = model->FuncAE80();
                if (id != -1) {
                    vf115(count, id);
                }
                ++count;
                if (count >= 4) {
                    break;
                }
            }
        }
    }
    vf118();
    SyncAnimation(0, 10);
    SyncAnimation(1, 11);
    for (unsigned int i = 0; i < 10; ++i) {
        vf91(i, 0.0f, 3);
    }
}

// [27] 0x14027edc0
void Chara::vf27(int value, int a, int b) {
    if (m_unk30 == nullptr) {
        return;
    }
    m_unk5a4 = value;
    m_unk30->Func79E0(value, m_arr370, a, b);
    vf118();
    SyncAnimation(0, 10);
    SyncAnimation(1, 11);
    for (unsigned int i = 0; i < 10; ++i) {
        vf91(i, 0.0f, 3);
    }
}

// [109] 0x14027eaa0 Replaces the model of a body part.
void Chara::vf109(unsigned int index, CharaSub370* model) {
    if (index >= 10) {
        return;
    }
    m_skeleton->UnregisterModel(index);
    for (int i = 0; i < 3; ++i) {
        CharaPolyObj* part = m_arr3c0[index * 3 + i];
        if (part != nullptr) {
            part->FuncD9A0();
        }
    }
    switch (index) {
    case 0:
        if (m_arr58[10] != nullptr) {
            m_arr58[10]->Stop();
        }
        break;
    case 1:
        if (m_arr58[11] != nullptr) {
            m_arr58[11]->Stop();
        }
        break;
    }
    if (m_arr370[index] != nullptr) {
        m_arr370[index]->vf04();
    }
    m_arr370[index] = model;
    if (model == nullptr) {
        return;
    }
    model->vf03();
    CreateParts(index);
    for (int i = 0; i < 4; ++i) {
        CharaPolyObj* part = m_arr3c0[30 + i];
        if (part == nullptr) {
            continue;
        }
        part->FuncC440();
        int id = -1;
        CharaSub370* part_model = part->GetModel();
        if (part_model != nullptr) {
            id = part_model->FuncAE80();
        }
        if ((id != -1 && index == -1) || id == index) {
            vf115(i, index);
        }
    }
    RegisterModels();
    UpdateHiddenMaterials();
    BuildMaterialGroups();
    RefreshPartMaterials(index);
    vf130(1, 0);
    vf131(1, 0);
    FindGripNodes();
    UpdateToonFlags();
    switch (index) {
    case 0:
        SyncAnimation(0, 10);
        break;
    case 1:
        SyncAnimation(1, 11);
        break;
    }
    vf91(index, 0.0f, 3);
}

// [47] 0x140282760 Hands something to every model of the resource.
void Chara::vf47(void* arg) {
    const CharaDataFile* data = m_unk30->m_data;
    for (unsigned short i = 0; i < data->part_set_count; ++i) {
        CharaPartSet* set = m_unk30->Func8150(i);
        if (set == nullptr) {
            continue;
        }
        const CharaDataPartSet* parts = data->GetPartSet(i);
        if (parts == nullptr) {
            continue;
        }
        for (unsigned short j = 0; j < parts->part_count; ++j) {
            CharaSub370* body = set->FuncD2A0(j);
            if (body == nullptr) {
                continue;
            }
            XG::Eva::Model* body_model = body->GetModel();
            if (body_model == nullptr) {
                continue;
            }
            body->FuncE0E0(body_model, arg);
            std::list<CharaSub370*> models;
            body->FuncC000(&models);
            if (models.empty()) {
                continue;
            }
            for (CharaSub370*& model : models) {
                XG::Eva::Skeleton* skeleton = model->GetSkeleton();
                if (skeleton == nullptr) {
                    continue;
                }
                unsigned int count = skeleton->GetModelNum();
                for (unsigned int k = 0; k < count; ++k) {
                    XG::Eva::Model* item = skeleton->GetModel(k);
                    if (item != nullptr) {
                        model->FuncE0E0(item, arg);
                    }
                }
            }
        }
        std::list<CharaSub370*> models;
        set->FuncD1F0(&models);
        if (models.empty()) {
            continue;
        }
        for (CharaSub370*& model : models) {
            XG::Eva::Skeleton* skeleton = model->GetSkeleton();
            if (skeleton == nullptr) {
                continue;
            }
            unsigned int count = skeleton->GetModelNum();
            for (unsigned int k = 0; k < count; ++k) {
                XG::Eva::Model* item = skeleton->GetModel(k);
                if (item != nullptr) {
                    model->FuncE0E0(item, arg);
                }
            }
        }
    }
}

// ---- colors ----

static __forceinline unsigned int ToChannel(float value) {
    float scaled = value * 255.0f;
    if (!(scaled > 0.0f)) {
        scaled = 0.0f;
    }
    unsigned int channel = static_cast<unsigned int>(scaled);
    return channel < 0xffu ? channel : 0xffu;
}

static __forceinline XG::Eva::EmColor32 Pack4(float r, float g, float b, float a) {
    XG::Eva::EmColor32 packed;
    unsigned int red = ToChannel(r), green = ToChannel(g), blue = ToChannel(b), alpha = ToChannel(a);
    packed.SetR(red);
    packed.SetG(green);
    packed.SetB(blue);
    packed.SetA(alpha);
    return packed;
}

// [57] 0x14027d890 Colors the materials whose name contains `name`.
void Chara::vf57(const char* name, const CharaColor* colors, int enable) {
    if (name == nullptr) {
        return;
    }
    if (colors == nullptr) {
        return;
    }
    for (int i = 0; i < 10; ++i) {
        CharaSub370* body = m_arr370[i];
        if (body == nullptr) {
            continue;
        }
        XG::DynToon::TRUColorCustomizer* customizer = body->GetController()->GetColorCustomizer();
        if (customizer == nullptr) {
            continue;
        }
        XG::Eva::Model* model = body->GetModel();
        if (model == nullptr) {
            continue;
        }
        XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
        if (materials == nullptr) {
            continue;
        }
        XG::DynToon::DynToonMaterialBlockMapper mapper;
        mapper.Build(materials);
        for (int j = 0; j < materials->GetSize(); ++j) {
            std::string material_name(materials->GetMaterial(j)->GetMaterialName());
            if (material_name.find(name) == std::string::npos) {
                continue;
            }
            unsigned int block = mapper.GetBlockIndex(j);
            XG::DynToon::TRUColorCustomizer::BlockCustomColors block_colors;
            customizer->GetColorCustomizeColors(block_colors, block);
            block_colors.colors[0] = Pack4(colors->lines[0].r, colors->lines[0].g, colors->lines[0].b, colors->lines[0].a).value;
            block_colors.colors[1] = Pack4(colors->lines[1].r, colors->lines[1].g, colors->lines[1].b, colors->lines[1].a).value;
            block_colors.colors[2] = Pack4(colors->lines[2].r, colors->lines[2].g, colors->lines[2].b, colors->lines[2].a).value;
            block_colors.colors[3] = Pack4(colors->lines[3].r, colors->lines[3].g, colors->lines[3].b, colors->lines[3].a).value;
            block_colors.enable = enable;
            customizer->SetColorCustomizeEnable(1);
            customizer->SetColorCustomizeColors(block, block_colors);
        }
    }
    for (int i = 0; i < 30; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0) {
            part->SetCustomColors(name, reinterpret_cast<const float (*)[4]>(colors), enable);
        }
    }
}

// [130] 0x140284960 Gives the body parts the colors of their part sets.
void Chara::vf130(int enable, const char* filter) {
    CharaColor default_color;
    for (unsigned int i = 0; i < 10; ++i) {
        CharaSub370* body = m_arr370[i];
        if (body == nullptr) {
            continue;
        }
        unsigned int part_set = body->m_part_set218;
        const CharaDataFile* data = m_unk30->m_data;
        if (data == nullptr) {
            continue;
        }
        const CharaDataPartSet* parts = data->GetPartSet(part_set);
        if (parts == nullptr) {
            continue;
        }
        const CharaDataPart* part = parts->GetPart(i);
        if (part == nullptr) {
            continue;
        }
        for (unsigned int j = 0; j < part->color_count; ++j) {
            const CharaColorSet* set = data->GetColorSet(part->GetColorSet(j));
            if (set == nullptr) {
                continue;
            }
            const CharaColor* color = set->GetColor(part->GetColor(j));
            if (color == nullptr) {
                color = &default_color;
            }
            if (filter != nullptr) {
                std::string name(set->GetName());
                if (name.find(filter) != std::string::npos) {
                    vf57(set->GetName(), color, enable);
                }
            } else {
                vf57(set->GetName(), color, enable);
            }
        }
    }
}

// [131] 0x140284d40 Applies the colors of the resource.
void Chara::vf131(int enable, const char* filter) {
    for (int i = 0; i < 0x20; ++i) {
        short index = m_unk30->m_colors120[i];
        if (index < 0) {
            continue;
        }
        const CharaDataFile* data = m_unk30->m_data;
        if (data == nullptr) {
            continue;
        }
        const CharaColorSet* set = data->GetColorSet(i);
        if (set == nullptr) {
            continue;
        }
        const CharaColor* color = set->GetColor(index);
        if (color == nullptr) {
            continue;
        }
        if (filter != nullptr) {
            std::string name(set->GetName());
            if (name.find(filter) != std::string::npos) {
                vf57(set->GetName(), color, enable);
            }
        } else {
            vf57(set->GetName(), color, enable);
        }
    }
}

// [132] 0x1402847a0 Applies one color of every set.
void Chara::vf132(int color_index, int enable, const char* filter) {
    for (unsigned int i = 0; i < 0x20; ++i) {
        const CharaDataFile* data = m_unk30->m_data;
        if (data == nullptr) {
            continue;
        }
        const CharaColorSet* set = data->GetColorSet(i);
        if (set == nullptr) {
            continue;
        }
        const CharaColor* color = set->GetColor(color_index);
        if (color == nullptr) {
            continue;
        }
        if (filter != nullptr) {
            std::string name(set->GetName());
            if (name.find(filter) != std::string::npos) {
                vf57(set->GetName(), color, enable);
            }
        } else {
            vf57(set->GetName(), color, enable);
        }
    }
}

// Asks Scene to draw a sub buffer in one of its ways. GUESS: name.
static __forceinline void SetSubBufferDrawType(const int* id, int type) {
    XG::Game::Common::Scene* scene = XG::Game::Common::Scene::GetInstancePtr();
    if (scene == nullptr || *id < 0) {
        return;
    }
    switch (type) {
    case 0:
        scene->SetCharaSubBufferDrawType(*id, static_cast<Scene::CharaSubBufferDrawType>(0));
        break;
    case 1:
        scene->SetCharaSubBufferDrawType(*id, static_cast<Scene::CharaSubBufferDrawType>(1));
        break;
    case 2:
        scene->SetCharaSubBufferDrawType(*id, static_cast<Scene::CharaSubBufferDrawType>(2));
        break;
    case 3:
        scene->SetCharaSubBufferDrawType(*id, static_cast<Scene::CharaSubBufferDrawType>(3));
        break;
    case 4:
        scene->SetCharaSubBufferDrawType(*id, static_cast<Scene::CharaSubBufferDrawType>(4));
        break;
    case 5:
        scene->SetCharaSubBufferDrawType(*id, static_cast<Scene::CharaSubBufferDrawType>(5));
        break;
    case 6:
        scene->SetCharaSubBufferDrawType(*id, static_cast<Scene::CharaSubBufferDrawType>(6));
        break;
    }
}

// [133] 0x14027cfd0 Draws the character into a sub buffer of Scene.
void Chara::vf133(int type, const int* id) {
    for (int i = 0; i < 10; ++i) {
        CharaSub370* body = GetBody(i);
        if (body == nullptr) {
            continue;
        }
        ToonFlags info = body->FuncDF70();
        SetSubBufferFlags(&info, type);
        body->vf07(&info);
        CharaSubBufferLink* link = body->FuncDFB0(1);
        if (link != nullptr) {
            link->m_id0c = *id;
            SetSubBufferDrawType(id, type);
        }
    }
    m_sub7d8.m_unk18 = type;
    BuildMaterialGroups();
    int part_type;
    switch (type) {
    case 0:
        part_type = 0;
        break;
    case 1:
        part_type = 1;
        break;
    case 2:
        part_type = 2;
        break;
    case 3:
        part_type = 3;
        break;
    case 4:
        part_type = 4;
        break;
    case 5:
        part_type = 5;
        break;
    case 6:
        part_type = 6;
        break;
    }
    for (int i = 0; i < 0x22; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0) {
            int part_id = *id;
            part->SetSubBuffer(part_type, &part_id);
        }
    }
}

// [134] 0x140283030 Draws the character the normal way again.
void Chara::vf134() {
    XG::MonitorLock lock(m_monitor);
    if (m_sub7d8.m_unk18 != 0) {
        for (int i = 0; i < 10; ++i) {
            CharaSub370* body = GetBody(i);
            if (body == nullptr) {
                continue;
            }
            body->FuncE370();
            CharaSubBufferLink* link = body->FuncDFB0(1);
            if (link == nullptr) {
                continue;
            }
            int id = link->m_id0c;
            XG::Game::Common::Scene* scene = XG::Game::Common::Scene::GetInstancePtr();
            if (scene != nullptr && id >= 0) {
                scene->SetCharaSubBufferDraw(id, CharaSubBufferDrawParam());
            }
            link->m_id0c = -1;
        }
        m_sub7d8.m_unk18 = 0;
        BuildMaterialGroups();
        for (int i = 0; i < 0x22; ++i) {
            CharaPolyObj* part = m_arr3c0[i];
            if (part != nullptr && part->m_unk12c != 0) {
                part->ResetSubBuffer();
            }
        }
    }
}

// ---- looking ----

// [92] 0x14027e0e0 Turns the body and the head to a target.
void Chara::vf92(float a, float b, int enable, IChara* target, int bone, XG::Eva::EmVector offset) {
    int fixed = enable & 0x10000;
    int turned = 0;
    XG::Eva::EmVector position;
    vf61(position);
    XG::Eva::EmVector goal = offset;
    if (fixed == 0) {
        if (target == nullptr) {
            int body_turned = 0;
            if (LookWithBody(a * 0.75f, b, enable, nullptr)) {
                body_turned = 1;
            }
            if (LookWithHead(a, b, enable, nullptr) || body_turned) {
                CalcNodeMatrices();
            }
            return;
        }
        target->vf61(goal);
    }
    XG::Eva::EmVector delta = goal;
    delta.v = _mm_sub_ps(delta.v, position.v);
    if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z < 6.25f) {
        a *= 0.75f;
        b *= 0.25f;
    }
    float body = a * 0.75f;
    {
        XG::Eva::EmVector aim;
        if (fixed != 0) {
            aim = goal;
        } else {
            target->vf67(aim, bone >= 0 ? bone : target->vf65(1));
        }
        if (LookWithBody(body, b, enable, &aim)) {
            turned = 1;
        }
    }
    CalcNodeMatrices();
    {
        XG::Eva::EmVector aim;
        if (fixed != 0) {
            aim = goal;
        } else {
            target->vf67(aim, bone >= 0 ? bone : target->vf65(2));
            if (bone < 0) {
                aim = XG::Eva::EmVector(goal.x, aim.y, goal.z, 1.0f);
            }
        }
        if (LookWithHead(a, b, enable, &aim) || turned) {
            CalcNodeMatrices();
        }
    }
}

static __forceinline XG::Eva::EmVector QuatFromAxisAngle(const XG::Eva::EmVector& axis, float angle) {
    float half = angle * 0.5f;
    float s = sinf(half);
    float c = cosf(half);
    return XG::Eva::EmVector(axis.x * s, axis.y * s, axis.z * s, c);
}

// [93] 0x14027e360 Tilts two nodes.
void Chara::vf93() {
    if (0.0f == m_unk9fc) {
        return;
    }
    int first = m_node_slot4e0[13];
    int second = m_node_slot4e0[14];
    if (first >= 0) {
        XG::Eva::Transform& transform = m_skeleton->GetNodeLocalTransform(first);
        transform.rotate.v = QuatFromAxisAngle(XG::Eva::EmMathConst::vX, m_unk9fc).v;
    }
    if (second >= 0) {
        XG::Eva::Transform& transform = m_skeleton->GetNodeLocalTransform(second);
        transform.rotate.v = QuatFromAxisAngle(XG::Eva::EmMathConst::vX, m_unk9fc).v;
    }
    CalcNodeMatrices();
}

// ---- animation ----

static __forceinline XG::Eva::Transform* GetPose(XG::Eva::AnimationSequencer* sequencer) {
    return static_cast<XG::Eva::Transform*>(sequencer->GetNodeValues());
}

static __forceinline XG::Eva::Transform& GetNode(XG::Eva::AnimationSequencer* sequencer, unsigned int node) {
    return GetPose(sequencer)[node];
}

// [20] 0x1402832e0 Plays an animation.
void Chara::vf20(short index, const CharaAnimation::PlayParameter& play, int flag) {
    if (static_cast<unsigned short>(index) > 0x62 || static_cast<unsigned int>(play.id) >= 0x7fffffff) {
        return;
    }
    if (m_unk5bc >= 0 && static_cast<unsigned short>(index - 5) <= 3) {
        index = static_cast<short>(m_unk5bc + 0x19);
    }
    CharaAnimation* anim = m_arr58[index];
    if (anim == nullptr) {
        return;
    }
    if (m_anim_index5a8 != -1) {
        if (vf105(index)) {
            CharaAnimation* current = m_arr58[m_anim_index5a8];
            m_obj50->SetId(current->m_play.id);
            m_obj50->SetFrame(current->m_frame78);
            m_obj50->Copy(current->m_current);
        } else {
            XG::Eva::Animation::MergeSpec spec(m_obj50, anim->m_current, 1.0f, XG::Eva::Animation::MergeSpec::PRESERVE_NODE_FLAG);
            if (g_chara_system_81e0->Func3140() != 0 && index == 10 && anim->m_play.id != play.id) {
                m_obj50->Copy(anim->m_current);
            } else {
                m_obj50->Overwrite(spec);
            }
        }
    }
    anim->Play(play);
    if (!vf105(index)) {
        return;
    }
    if (m_anim_index5a8 != -1) {
        CharaAnimation* previous = m_arr58[m_anim_index5a8];
        if (index != m_anim_index5a8) {
            previous->Stop();
        }
        int node = previous->m_previous.unknown24;
        if (node == 0 && (anim->m_play.flags & 0x4000)) {
            unsigned int root = previous->m_nodeIndicesa8[0];
            GetNode(m_obj50, root).rotate = *reinterpret_cast<const XG::Eva::EmVector*>(&XG::Eva::EmMathConst::qIdentity);
        }
        if (play.unknown24 != 0) {
            if (node == 0) {
                unsigned int root = m_arr58[m_sequencer_index5ac]->m_nodeIndicesa8[play.unknown24];
                m_sub758.m_unk1c = GetNode(m_obj50, root).translate.y - m_unk30->m_data->unk38;
            }
        } else if (node != 0) {
            unsigned int root = m_arr58[m_sequencer_index5ac]->m_nodeIndicesa8[node];
            m_sub758.m_unk1c = GetNode(m_obj50, root).translate.y + m_unk30->m_data->unk38;
        }
        if ((index != m_anim_index5a8 || anim->m_play.id != previous->m_play.id) && flag == 0) {
            vf51(0, 0.0f);
        }
    }
    CharaAnimation* base = m_arr58[m_sequencer_index5ac];
    if (base != nullptr) {
        unsigned int node = base->m_nodeIndicesa8[0x17];
        if (node <= 0x22) {
            GetNode(m_obj50, node).translate = XG::Eva::EmMathConst::vW;
        }
    }
    m_vec670[0] = XG::Eva::EmMathConst::vZero;
    m_unk5aa = m_anim_index5a8;
    m_anim_index5a8 = index;
    m_sub758.m_unk18 = 1;
}

// [21] 0x140283600 Plays an animation from a frame.
void Chara::vf21(short index, int id, float frame, int flag) {
    if (static_cast<unsigned short>(index) > 0x62 || static_cast<unsigned int>(id) >= 0x7fffffff) {
        return;
    }
    if (m_unk5bc >= 0 && static_cast<unsigned short>(index - 5) <= 3) {
        index = static_cast<short>(m_unk5bc + 0x19);
    }
    CharaAnimation* anim = m_arr58[index];
    if (anim == nullptr) {
        return;
    }
    if (m_anim_index5a8 != -1) {
        if (vf105(index)) {
            CharaAnimation* current = m_arr58[m_anim_index5a8];
            m_obj50->SetId(current->m_play.id);
            m_obj50->SetFrame(current->m_frame78);
            m_obj50->Copy(current->m_current);
        } else {
            XG::Eva::Animation::MergeSpec spec(m_obj50, anim->m_current, 1.0f, XG::Eva::Animation::MergeSpec::PRESERVE_NODE_FLAG);
            if (g_chara_system_81e0->Func3140() != 0 && index == 10 && anim->m_play.id != id) {
                m_obj50->Copy(anim->m_current);
            } else {
                m_obj50->Overwrite(spec);
            }
        }
    }
    anim->Play(id, frame);
    if (!vf105(index)) {
        return;
    }
    if (m_anim_index5a8 != -1) {
        if (index != m_anim_index5a8) {
            m_arr58[m_anim_index5a8]->Stop();
        }
        unsigned int root = m_arr58[m_sequencer_index5ac]->m_nodeIndicesa8[0];
        m_sub758.m_unk1c = GetNode(m_obj50, root).translate.y;
        if (index == m_anim_index5a8) {
            unsigned int played = anim->m_play.id;
            if (played == m_obj50->GetId()) {
                flag = 1;
            }
        }
        if (flag == 0) {
            vf51(0, 0.0f);
        }
    }
    CharaAnimation* base = m_arr58[m_sequencer_index5ac];
    if (base != nullptr) {
        unsigned int node = base->m_nodeIndicesa8[0x17];
        if (node <= 0x22) {
            GetNode(m_obj50, node).translate = XG::Eva::EmMathConst::vW;
        }
    }
    m_vec670[0] = XG::Eva::EmMathConst::vZero;
    m_unk5aa = m_anim_index5a8;
    m_anim_index5a8 = index;
    m_sub758.m_unk18 = 1;
}

// Moves a node of an animation to where a node of another animation is.
static __forceinline void CopyTranslate(XG::Eva::AnimationSequencer* to, unsigned int to_node, const XG::Eva::Transform* from, unsigned int from_node) {
    GetPose(to)[to_node].translate = from[from_node].translate;
}

// [2] 0x140284ff0 Puts the pose of the skeleton together from the animations.
void Chara::vf02(float dt) {
    if (m_skeleton == nullptr || m_obj48 == nullptr || m_anim_index5a8 == -1) {
        return;
    }
    float rate = dt * 60.0f;
    CharaAnimation* current = m_arr58[m_anim_index5a8];
    CharaAnimation* previous = m_unk5aa != -1 ? m_arr58[m_unk5aa] : nullptr;
    if (current != nullptr) {
        current->Calculate(rate);
        if (current->m_play.flags & 0x8000) {
            XG::Eva::EmVector half_turn = QuatFromAxisAngle(XG::Eva::EmMathConst::vY, 3.1415927f);
            unsigned int root = current->m_nodeIndicesa8[0];
            MultiplyRotation(&GetNode(current->m_current, root).rotate, &half_turn);
        }
        if (previous != nullptr && current->m_blend7c < 1.0f) {
            XG::Eva::AnimationSequencer* to = current->m_current;
            XG::Eva::AnimationSequencer* from = m_obj50;
            {
                unsigned int source = current->m_nodeIndicesa8[0];
                const XG::Eva::Transform* pose = GetPose(to);
                CopyTranslate(from, previous->m_nodeIndicesa8[0], pose, source);
            }
            int node = current->m_play.unknown24;
            int previous_node = previous->m_previous.unknown24;
            if (node != 0) {
                if (previous_node != 0) {
                    {
                        unsigned int source = current->m_nodeIndicesa8[node];
                        const XG::Eva::Transform* pose = GetPose(to);
                        CopyTranslate(from, previous->m_nodeIndicesa8[node], pose, source);
                    }
                } else {
                    {
                        unsigned int source = current->m_nodeIndicesa8[node];
                        const XG::Eva::Transform* pose = GetPose(to);
                        CopyTranslate(from, previous->m_nodeIndicesa8[node], pose, source);
                    }
                    GetNode(from, previous->m_nodeIndicesa8[node]).translate.y = m_sub758.m_unk1c;
                }
            } else if (previous_node != 0) {
                {
                    unsigned int source = current->m_nodeIndicesa8[previous_node];
                    const XG::Eva::Transform* pose = GetPose(to);
                    CopyTranslate(from, previous->m_nodeIndicesa8[previous_node], pose, source);
                }
                GetNode(from, previous->m_nodeIndicesa8[previous_node]).translate.y = m_sub758.m_unk1c;
            }
            XG::Eva::Animation::MergeSpec spec(from, to, current->m_blend7c, XG::Eva::Animation::MergeSpec::PRESERVE_NODE_FLAG);
            m_obj48->Lerp(spec);
        } else {
            m_obj48->Copy(current->m_current);
        }
    }
    int held = 0;
    for (int i = 0; i < 9; ++i) {
        const CharaAnimation* anim = m_arr58[12 + i];
        if (anim != nullptr && (anim->m_flagsa4 & CharaAnimation::FLAG_PLAYING)) {
            int chara = m_unk5c8;
            const CharaUnk30* owner = m_unk30;
            if (chara < 0) {
                chara = owner->m_unkc8;
            }
            if (g_chara_battle_system->entries[chara].hold[i] != 0) {
                held = 1;
            }
        }
    }
    for (int i = 0; i < 28; ++i) {
        const CharaAnimation* anim = m_arr58[66 + i];
        if (anim != nullptr && (anim->m_flagsa4 & CharaAnimation::FLAG_PLAYING)) {
            int chara = m_unk5c8;
            const CharaUnk30* owner = m_unk30;
            if (chara < 0) {
                chara = owner->m_unkc8;
            }
            if (g_chara_battle_system->entries[chara].hold2[i] != 0) {
                held = 1;
            }
        }
    }
    for (int i = 0; i < 0x63; ++i) {
        CharaAnimation* anim = m_arr58[i];
        if (anim == nullptr || !(anim->m_flagsa4 & CharaAnimation::FLAG_PLAYING) || vf105(static_cast<short>(i))) {
            continue;
        }
        if (held != 0 && (anim->m_play.flags & 0x2000)) {
            continue;
        }
        if (i == 9) {
            short index = m_anim_index5a8;
            if (static_cast<unsigned short>(index - 0x17) > 1) {
                if (!(m_unk5bc >= 0 && static_cast<unsigned short>(index - 0x19) <= 7) &&
                    !(m_unk5c0 >= 0 && static_cast<unsigned short>(index - 0x19) <= 7)) {
                    if (index != 0 && (vf121() || vf122())) {
                        continue;
                    }
                    if (!vf106(m_anim_index5a8)) {
                        continue;
                    }
                }
            } else if (!IsTransformedCode(m_unk30->m_chara_code) && m_arr58[0] != nullptr && m_arr58[5] != nullptr) {
                continue;
            }
        }
        anim->Calculate(rate);
        XG::Eva::Animation::MergeSpec spec(m_obj48, anim->m_current, anim->m_blend7c, XG::Eva::Animation::MergeSpec::PRESERVE_NODE_FLAG);
        if (i == 10 || (i == 11 && m_unk5aa != -1)) {
            spec.a = m_obj50;
        }
        if (anim->m_blend7c < 1.0f) {
            m_obj48->Lerp(spec);
        } else {
            m_obj48->Overwrite(spec);
        }
    }
    for (int i = 0; i < sizeof(m_arr798) / sizeof(m_arr798[0]); ++i) {
        CharaSub798* sub = m_arr798[i];
        if (sub == nullptr) {
            continue;
        }
        sub->Func03B0(dt);
        if (!sub->Func0230()) {
            continue;
        }
        XG::Eva::AnimationSequencer* sequencer = sub->GetSequencer();
        if (sequencer == nullptr) {
            continue;
        }
        XG::Eva::Animation::MergeSpec spec;
        spec.a = m_obj48;
        spec.b = sequencer;
        spec.weight = m_unk7d0;
        spec.param = XG::Eva::Animation::MergeSpec::PRESERVE_NODE_FLAG;
        m_obj48->Lerp(spec);
    }
    XG::Eva::SkeletonAnimator animator(m_obj48);
    AcceptAnimator(m_skeleton, animator);
    for (int i = 0; i < 0x22; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part != nullptr && part->m_unk12c != 0) {
            part->Animate(dt);
        }
    }
}

// sub_1402843a0
void QuatFromEulerAngles(XG::Eva::EmQuat* out, const XG::Eva::EmVector* angles) {
    float half_x = angles->x * 0.5f;
    float sx = sinf(half_x);
    float cx = cosf(half_x);
    float half_y = angles->y * 0.5f;
    float sy = sinf(half_y);
    float cy = cosf(half_y);
    float half_z = angles->z * 0.5f;
    float sz = sinf(half_z);
    float cz = cosf(half_z);
    float cysx = cy * sx;
    float cycx = cy * cx;
    float sycx = sy * cx;
    float sysx = sy * sx;
    *reinterpret_cast<XG::Eva::EmVector*>(out) = XG::Eva::EmVector(cysx * cz - sycx * sz, sycx * cz + cysx * sz, cycx * sz - sysx * cz, sysx * sz + cycx * cz);
}

// [3] 0x1402861b0 Computes the global transforms of the skeleton.
void Chara::vf03(float dt) {
    if (m_skeleton == nullptr) {
        return;
    }
    XG::Eva::Transform& waist = m_skeleton->GetNodeLocalTransform(m_node_slot4e0[4]);
    XG::Eva::EmVector root = m_skeleton->GetNodeLocalTransform(m_node_slot4e0[0]).rotate;
    XG::Eva::EmMatrix matrix = XG::Eva::EmMathConst::mIdentity;
    XG::Eva::EmVector angles = XG::Eva::EmMathConst::vZero;
    XG::Eva::EmQuat turn = XG::Eva::EmMathConst::qIdentity;
    Battle::GetEulerAngles(&m_quat700, &angles.x, &angles.y, &angles.z);
    Battle::MatrixFromQuat(&matrix, reinterpret_cast<XG::Eva::EmQuat*>(&root));
    Battle::InvertMatrix(&matrix, &matrix);
    angles.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(angles.y), matrix.r[1]), _mm_mul_ps(_mm_set1_ps(angles.x), matrix.r[0])), _mm_mul_ps(_mm_set1_ps(angles.z), matrix.r[2]));
    QuatFromEulerAngles(&turn, &angles);
    {
        XG::Eva::EmVector copy = AsVector(turn);
        waist.rotate = *MultiplyRotation(&copy, &waist.rotate);
    }
    if (m_unk5a0 == 0 && m_list590.size() > 0) {
        m_unk5a0 = 1;
        for (CharaNodeBlend& entry : m_list590) {
            entry.time += dt;
            float rate = entry.time / (GetFrameDelta() * entry.rate);
            if (rate > 1.0f) {
                rate = 1.0f;
            }
            XG::Eva::Transform& transform = m_skeleton->GetNodeLocalTransform(entry.node);
            XG::Eva::EmVector value = entry.value;
            XG::Eva::EmVector target = GetNodeScale(entry.node, transform);
            XG::Eva::EmVector step;
            step.v = _mm_mul_ps(_mm_set1_ps(rate), (target - value).v);
            value = value + step;
            if (rate < 1.0f) {
                m_unk5a0 = 0;
            }
            transform.scale = transform.scale * value;
        }
    } else if (m_list580.size() > 0) {
        for (CharaNodeOffset& entry : m_list580) {
            int node_num = static_cast<int>(m_skeleton->GetNodeNum());
            if (node_num > entry.node) {
                XG::Eva::Transform& transform = m_skeleton->GetNodeLocalTransform(entry.node);
                transform.scale = entry.offset * transform.scale;
            }
        }
    }
    CalcNodeMatrices();
    CalcPelvisOffset();
    UpdateEyes();
    CalcRootOffset();
    XG::Eva::SkeletonSocketManager& sockets = m_skeleton->GetSocketManager();
    sockets.CalcSocketGlobalTransforms();
    sockets.CalcSocketGlobalMatrices();
}

}  // namespace Common
}  // namespace Game
}  // namespace XG

namespace XG {
namespace Game {

namespace Battle {
Eva::EmMatrix* PostMultiplyMatrix(Eva::EmMatrix* matrix, const Eva::EmMatrix* by);  // 0x1400c07d0
void NormalizeVector(Eva::EmVector* v);  // 0x140077b10
}  // namespace Battle

namespace Common {

// The axes a body starts from. GUESS: names.
extern const XG::Eva::EmVector g_chara_axis_x;  // dat_1414c6b90
extern const XG::Eva::EmVector g_chara_axis_y;  // dat_1414c6ba0
extern const XG::Eva::EmVector g_chara_axis_z;  // dat_1414c6bb0

extern float g_chara_blend_time;       // dat_14148a28c 7 frames (GUESS: name)
extern float g_chara_body_step_scale;  // dat_14148a290 0.5 (GUESS: name)

// ---- setup ----

// [0] 0x14027d1d0 Gives the character another resource and builds everything again.
void Chara::vf00(CharaUnk30* owner) {
    if (m_color_fade_engine != nullptr) {
        void* engine = m_color_fade_engine;
        m_unk30->RemoveColorFade(engine);
        XG::Eva::IEmColorFadeEngineHolder::GetInstance()->DestroyEngine(m_color_fade_engine);
        m_color_fade_engine = nullptr;
    }
    if (m_obj48 != nullptr) {
        delete m_obj48;
        m_obj48 = nullptr;
    }
    if (m_obj50 != nullptr) {
        delete m_obj50;
        m_obj50 = nullptr;
    }
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr) {
            delete m_arr3c0[i];
            m_arr3c0[i] = nullptr;
        }
    }
    for (int i = 0; i < sizeof(m_arr798) / sizeof(m_arr798[0]); ++i) {
        if (m_arr798[i] != nullptr) {
            delete m_arr798[i];
            m_arr798[i] = nullptr;
        }
    }
    vf149();
    if (m_buf658 != nullptr) {
        delete[] m_buf658;
        m_buf658 = nullptr;
    }
    if (m_buf660 != nullptr) {
        delete[] m_buf660;
        m_buf660 = nullptr;
    }
    m_unk30->Release();

    m_unk30 = owner;
    m_skeleton = owner->m_skeletons[owner->m_index];
    m_unk40 = owner->m_has_unka8 ? owner->m_unka8[owner->m_index] : nullptr;
    m_unk5a0 = 1;
    m_unk5a4 = 0;
    m_body_shape5b8 = 0;
    ++owner->m_instance_count;

    std::memset(m_arr370, 0, sizeof(m_arr370));
    std::memset(m_arr3c0, 0, sizeof(m_arr3c0));
    for (int i = 0; i < 4; ++i) {
        m_group_id4d0[i] = -1;
    }
    std::memset(m_arr798, 0, sizeof(m_arr798));
    std::memset(m_range7a8, 0, sizeof(m_range7a8));

    if (m_arr58[11] != nullptr) {
        delete m_arr58[11];
        m_arr58[11] = nullptr;
    }
    for (int i = 0; i < 0x63; ++i) {
        void* resource = owner->Func8090(i);
        if (resource != nullptr) {
            vf24(static_cast<short>(i), resource);
        }
    }
    for (int i = 8; i >= 0; --i) {
        const XG::Eva::EAN_HEADER* ean = static_cast<const XG::Eva::EAN_HEADER*>(owner->Func8090(i));
        if (ean != nullptr) {
            m_obj48 = XG::Eva::CreateAnimationSequencer(ean);
            m_obj50 = XG::Eva::CreateAnimationSequencer(ean);
            m_sequencer_index5ac = static_cast<short>(i);
            break;
        }
    }
    for (int i = 0; i < 0x23; ++i) {
        m_node_slot4e0[i] = vf64(XG::Game::GetCharaNodeSlotName(i));
    }

    const CharaDataFile* data = owner->m_data;
    if (data != nullptr) {
        m_unk718 = data->unk30;
        m_unk71c = data->unk34;
        if (m_skeleton != nullptr) {
            if (owner->m_instance_count == 1) {
                const CharaDataList<CharaDataNodeOffset>* list = data->GetBodyShape(m_body_shape5b8);
                if (list != nullptr) {
                    for (unsigned short i = 0; i < list->count; ++i) {
                        const CharaDataNodeOffset* item = list->Get(i);
                        int node = m_skeleton->FindNodeIndex(item->GetName());
                        if (node >= 0) {
                            m_list580.push_back(CharaNodeOffset(node, XG::Eva::EmVector(item->x, item->y, item->z, 1.0f)));
                        }
                    }
                }
                vf58(m_unk30->m_costume, 0, 0.0f);
                if (m_list580.size() > 0) {
                    for (CharaNodeOffset& entry : m_list580) {
                        int node_num = static_cast<int>(m_skeleton->GetNodeNum());
                        if (node_num > entry.node) {
                            XG::Eva::Transform& transform = m_skeleton->GetNodeLocalTransform(entry.node);
                            transform.scale = entry.offset * transform.scale;
                        }
                    }
                }
                m_skeleton->CalcNodeGlobalTransforms();
            }
            int index = 0;
            if (m_attach7f8 != 0 && data->attach_offset != 0) {
                unsigned int offset =
                    *reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(data) + data->attach_offset);
                const CharaDataList<CharaDataAttach>* list =
                    offset ? reinterpret_cast<const CharaDataList<CharaDataAttach>*>(reinterpret_cast<const char*>(data) + offset)
                           : nullptr;
                if (list != nullptr) {
                    for (unsigned short i = 0; i < list->count; ++i) {
                        const CharaDataAttach* item = list->Get(i);
                        const char* name = item->GetName();
                        if (name != nullptr) {
                            vf147(name, item, index);
                            ++index;
                        }
                    }
                }
            }
        }
    }

    if (g_chara_costume_db != nullptr) {
        CharaCostumeTable* table = g_chara_costume_db->GetTable();
        if (table != nullptr) {
            const CharaCostumeEntry* entry = table->Find(m_unk30->m_chara_code, m_unk30->m_costume);
            if (entry != nullptr) {
                m_unk720 = entry->unk18;
            }
        }
    }

    if (m_skeleton != nullptr) {
        m_buf658 = new (nullptr, -1, nullptr) CharaNodeMatrix[m_skeleton->GetNodeNum()];
        m_buf660 = new (nullptr, -1, nullptr) CharaNodeMatrix[m_skeleton->GetNodeNum()];
    }
    for (int i = 0; i < 0x22; ++i) {
        m_arr3c0[i] = new (nullptr, -1, nullptr) CharaPolyObj();
        if (m_arr3c0[i] != nullptr) {
            m_arr3c0[i]->FuncE700(m_skeleton);
        }
    }

    {
        XG::Eva::IEmColorFadeEngineHolder* holder = XG::Eva::IEmColorFadeEngineHolder::GetInstance();
        CharaColorFadeDesc desc = {0x10, 0x20};
        m_color_fade_engine = holder->CreateEngine(XG::Game::GetCharacterCode(owner->m_chara_code), &desc, nullptr);
        if (m_color_fade_engine != nullptr) {
            void* engine = m_color_fade_engine;
            m_unk30->AddColorFade(engine);
        }
    }
    FindGripNodes();
    FindStainTechniques();
}

// [58] 0x14027ddc0 Scales the nodes for a body shape, at once or over some frames.
void Chara::vf58(int costume, int arg, float blend) {
    if (m_unk30 == nullptr || m_skeleton == nullptr) {
        return;
    }
    m_list590.clear();
    if (arg != 0) {
        m_unk5a0 = 0;
        if (blend <= 0.0f) {
            blend = g_chara_blend_time;
        }
        for (unsigned int i = 0; i < m_skeleton->GetNodeNum(); ++i) {
            m_list590.push_back(CharaNodeBlend(i, m_skeleton->GetNodeLocalTransform(i).scale, blend));
        }
    } else {
        m_unk5a0 = 1;
    }
    m_list580.clear();
    if (costume < 0) {
        costume = m_unk30->m_costume;
        if (costume < 0) {
            return;
        }
    }
    const CharaDataFile* data = m_unk30->m_data;
    if (data == nullptr) {
        return;
    }
    const CharaDataList<CharaDataNodeOffset>* list = data->GetBodyShape(costume);
    if (list == nullptr) {
        return;
    }
    for (unsigned int i = 0; i < list->count; ++i) {
        const CharaDataNodeOffset* item = list->Get(i);
        const char* name = item->GetName();
        if (name == nullptr) {
            continue;
        }
        int node = m_skeleton->FindNodeIndex(name);
        if (node < 0) {
            continue;
        }
        m_list580.push_back(CharaNodeOffset(node, XG::Eva::EmVector(item->x, item->y, item->z, 1.0f)));
    }
    m_body_shape5b8 = costume;
}

// ---- nodes and bodies ----

static __forceinline bool Differs(const XG::Eva::EmVector& b, const XG::Eva::EmVector& a) {
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
}

// [141] 0x14027f0a0 Computes the listed nodes again without the scale of their parents.
void Chara::vf141() {
    for (int node : m_sub7d8.m_list) {
        int parent = m_skeleton->GetNode(node).parent;
        if (parent < 0 || static_cast<unsigned int>(parent) >= m_skeleton->GetNodeNum()) {
            continue;
        }
        m_skeleton->GetNodeName(node);
        m_skeleton->GetNodeName(parent);
        XG::Eva::Transform& global = m_skeleton->GetNodeGlobalTransform(node);
        const XG::Eva::Transform& local = m_skeleton->GetNodeLocalTransform(node);
        const XG::Eva::Transform& base = m_skeleton->GetNodeGlobalTransform(parent);
        XG::Eva::Transform result = { base.translate, base.rotate, XG::Eva::EmMathConst::vOne };
        if (Differs(XG::Eva::EmMathConst::vZero, local.translate)) {
            XG::Eva::EmVector scaled = result.scale * local.translate;
            XG::Eva::EmVector point(scaled.x, scaled.y, scaled.z, 0.0f);
            XG::Eva::EmVector turn = result.rotate;
            XG::Eva::EmVector back(-turn.x, -turn.y, -turn.z, turn.w);
            point = *MultiplyRotation(&turn, &point);
            result.translate = result.translate + *MultiplyRotation(&point, &back);
        }
        if (Differs(*reinterpret_cast<const XG::Eva::EmVector*>(&XG::Eva::EmMathConst::qIdentity), local.rotate)) {
            MultiplyRotation(&result.rotate, &local.rotate);
        }
        result.scale = result.scale * local.scale;
        global.translate = result.translate;
        global.rotate = result.rotate;
        global.scale = result.scale;
    }
}

// Where a body is and how it is turned.
struct CharaBodyPose {
    CharaBodyPose() {
        axis[0] = g_chara_axis_x;
        axis[1] = g_chara_axis_y;
        axis[2] = g_chara_axis_z;
        position.v = _mm_setzero_ps();
    }
    XG::Eva::EmVector position;
    XG::Eva::EmVector axis[3];
};

static __forceinline void NormalizeRow(XG::Eva::EmVector& row) {
    float length = std::sqrt(row.x * row.x + row.y * row.y + row.z * row.z);
    if (length != 0.0f) {
        row.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), row.v);
    }
}

static __forceinline float MaxOf(float a, float b) {
    return a < b ? b : a;
}

static __forceinline void QuatFromMatrix(XG::Eva::EmQuat& out, const XG::Eva::EmMatrix& matrix) {
    const float trace = matrix.m[0][0] + matrix.m[1][1] + matrix.m[2][2];
    if (trace >= 0.0f) {
        const float root = std::sqrt(trace + 1.0f);
        const float factor = 0.5f / root;
        out.w = root * 0.5f;
        out.x = (matrix.m[1][2] - matrix.m[2][1]) * factor;
        out.y = (matrix.m[2][0] - matrix.m[0][2]) * factor;
        out.z = (matrix.m[0][1] - matrix.m[1][0]) * factor;
        return;
    }
    const float largest = MaxOf(MaxOf(matrix.m[0][0], matrix.m[1][1]), matrix.m[2][2]);
    if (largest == matrix.m[0][0]) {
        const float root = std::sqrt(matrix.m[0][0] - (matrix.m[1][1] + matrix.m[2][2]) + 1.0f);
        const float factor = 0.5f / root;
        out.x = root * 0.5f;
        out.y = (matrix.m[1][0] + matrix.m[0][1]) * factor;
        out.z = (matrix.m[2][0] + matrix.m[0][2]) * factor;
        out.w = (matrix.m[1][2] - matrix.m[2][1]) * factor;
    } else if (largest == matrix.m[1][1]) {
        const float root = std::sqrt(matrix.m[1][1] - (matrix.m[2][2] + matrix.m[0][0]) + 1.0f);
        const float factor = 0.5f / root;
        out.y = root * 0.5f;
        out.z = (matrix.m[2][1] + matrix.m[1][2]) * factor;
        out.x = (matrix.m[1][0] + matrix.m[0][1]) * factor;
        out.w = (matrix.m[2][0] - matrix.m[0][2]) * factor;
    } else {
        const float root = std::sqrt(matrix.m[2][2] - (matrix.m[0][0] + matrix.m[1][1]) + 1.0f);
        const float factor = 0.5f / root;
        out.z = root * 0.5f;
        out.x = (matrix.m[2][0] + matrix.m[0][2]) * factor;
        out.y = (matrix.m[2][1] + matrix.m[1][2]) * factor;
        out.w = (matrix.m[0][1] - matrix.m[1][0]) * factor;
    }
}

// [146] 0x140281fa0 Moves the bodies of the attachments to their nodes.
void Chara::vf146(float dt, int flag) {
    XG::Eva::EmMatrix world;
    vf74(world);
    for (CharaListEntry570& entry : m_list570) {
        if (!entry.id.IsValid()) {
            continue;
        }
        CharaBodyPose pose;
        int node = m_skeleton->GetNodeName(entry.node) != nullptr ? entry.node : m_skeleton->GetBaseNodeIndex();
        const XG::Eva::EmMatrix& node_matrix = m_skeleton->GetNodeGlobalMatrix(node);
        XG::Eva::EmMatrix local = entry.offset;
        XG::Eva::EmMatrix matrix = Multiply(*Battle::PostMultiplyMatrix(&local, &node_matrix), world);
        NormalizeRow(matrix.Row(0));
        NormalizeRow(matrix.Row(1));
        NormalizeRow(matrix.Row(2));
        XG::Eva::EmQuat q;
        QuatFromMatrix(q, matrix);
        float square = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
        if (square == 0.0f) {
            q = XG::Eva::EmMathConst::qIdentity;
        } else {
            q.v = _mm_div_ps(q.v, _mm_set1_ps(std::sqrt(square)));
        }
        pose.position = matrix.Row(3);
        for (int i = 0; i < 3; ++i) {
            pose.axis[i].x = matrix.m[i][0];
            pose.axis[i].y = matrix.m[i][1];
            pose.axis[i].z = matrix.m[i][2];
        }
        XG::Eva::EmVector rotation(q.x, q.y, q.z, q.w);
        if (m_world778 == nullptr) {
            continue;
        }
        if (flag != 0) {
            m_world778->Func8AD0(entry.id, &pose.position);
            m_world778->Func8B70(entry.id, reinterpret_cast<const XG::Eva::EmMatrix*>(pose.axis));
            XG::Eva::EmVector linear, angular;
            linear.v = _mm_setzero_ps();
            angular.v = _mm_setzero_ps();
            m_world778->Func88B0(entry.id, &linear, &angular);
        } else {
            float rate = GetMeasuredFrameRate();
            float time = 1.0f / rate;
            if (rate > 80.0f) {
                pose.position.v = _mm_mul_ps(pose.position.v, _mm_set1_ps(time * 120.0f * g_chara_body_step_scale));
            }
            m_world778->Func82D0(entry.id, &pose.position, reinterpret_cast<const XG::Eva::EmQuat*>(&rotation), time);
        }
    }
}

// sub_140281640
void GetCharaBlendTime(float* out) {
    *out = g_chara_blend_time;
}

// sub_140281790 Inverts a matrix that only turns and moves.
void InvertRigidMatrix(XG::Eva::EmMatrix* matrix) {
    float m01 = matrix->m[0][1];
    float m02 = matrix->m[0][2];
    float m10 = matrix->m[1][0];
    float m12 = matrix->m[1][2];
    float m20 = matrix->m[2][0];
    float m21 = matrix->m[2][1];
    matrix->m[0][1] = m10;
    matrix->m[0][2] = m20;
    matrix->m[1][0] = m01;
    matrix->m[1][2] = m21;
    matrix->m[2][0] = m02;
    matrix->m[2][1] = m12;
    XG::Eva::EmVector move = matrix->Row(3);
    matrix->m[3][0] = -(move.x * matrix->m[0][0] + move.y * m01 + move.z * m02);
    matrix->m[3][1] = -(move.x * m10 + move.y * matrix->m[1][1] + move.z * m12);
    matrix->m[3][2] = -(move.x * m20 + move.y * m21 + move.z * matrix->m[2][2]);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;
extern template class RENDERPASS_API Singleton<Game::Common::SceneDynToonLightManager>;

namespace Game {
namespace Common {

extern float g_chara_eye_view_angle;     // 0x14148a278
static float g_chara_head_pitch_min = -0.174532920f;  // 0x14148a27c
static float g_chara_head_pitch_max = 0.959931076f;   // 0x14148a280
static float g_chara_head_yaw_limit = 1.04719758f;    // 0x14148a284
static float g_chara_body_yaw_limit = 0.785398185f;   // 0x14148a288
extern float g_chara_head_yaw_lift;      // 0x141582974

static __forceinline const XG::Eva::EmQuat& AsQuat(const XG::Eva::EmVector& v) {
    return reinterpret_cast<const XG::Eva::EmQuat&>(v);
}
static __forceinline XG::Eva::EmQuat& AsQuat(XG::Eva::EmVector& v) {
    return reinterpret_cast<XG::Eva::EmQuat&>(v);
}

// ---- looking ----

static __forceinline XG::Eva::EmVector Rotate(const XG::Eva::EmVector& v, const XG::Eva::EmMatrix& m) {
    XG::Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                       _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return out;
}
// The same for a copy of the vector.
static __forceinline XG::Eva::EmVector RotateCopy(XG::Eva::EmVector v, const XG::Eva::EmMatrix& m) {
    const __m128 x = _mm_mul_ps(_mm_set1_ps(v.x), m.r[0]);
    const __m128 y = _mm_mul_ps(_mm_set1_ps(v.y), m.r[1]);
    const __m128 z = _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]);
    XG::Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(x, y), z);
    return out;
}
static __forceinline XG::Eva::EmVector Negate(const XG::Eva::EmVector& v) {
    return XG::Eva::EmVector(-v.x, -v.y, -v.z, -v.w);
}
static __forceinline XG::Eva::EmVector Mix(const XG::Eva::EmVector& a, float rate_a, const XG::Eva::EmVector& b, float rate_b) {
    XG::Eva::EmVector out;
    out.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(rate_b), b.v), _mm_mul_ps(_mm_set1_ps(rate_a), a.v));
    return out;
}
static __forceinline void Normalize(XG::Eva::EmVector& v) {
    float length = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
}
static __forceinline float Clamp(float value, float low, float high) {
    if (value < low) {
        return low;
    }
    return value < high ? value : high;
}
// GUESS: a helper of the game, only seen expanded: the sign bit is cleared in memory through an
// integer, here (0x140287b00, 0x1402874e0) as in 0x140089900, 0x140098c80 and 0x1400c30d0.
static inline float Magnitude(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}
static __forceinline float WrapAngle(float angle) {
    if (angle > 3.14159274f) {
        angle -= 6.28318548f;
    } else if (angle < -3.14159274f) {
        angle += 6.28318548f;
    }
    return angle;
}
// The axis of the world in the space of a node.
static __forceinline XG::Eva::EmVector ToNodeSpace(XG::Eva::EmVector axis, const XG::Eva::Transform& node,
                                                        XG::Eva::EmMatrix& matrix) {
    Battle::MatrixFromQuat(&matrix, &AsQuat(node.rotate));
    Battle::InvertMatrix(&matrix, &matrix);
    return RotateCopy(axis, matrix);
}
static __forceinline void MatrixFromAxisAngle(XG::Eva::EmMatrix* out, const XG::Eva::EmVector& axis, float angle) {
    XG::Eva::EmVector turn = QuatFromAxisAngle(axis, angle);
    Battle::MatrixFromQuat(out, reinterpret_cast<const XG::Eva::EmQuat*>(&turn));
}

// Moves `q` to `goal`.
static __forceinline void Slerp(XG::Eva::EmQuat& q, const XG::Eva::EmQuat& goal, float rate) {
    if (rate <= 0.0f) {
        return;
    }
    if (rate >= 1.0f) {
        q = goal;
        return;
    }
    if (q.x == goal.x && q.y == goal.y && q.z == goal.z && q.w == goal.w) {
        return;
    }
    float dot = q.x * goal.x + q.y * goal.y + q.z * goal.z + q.w * goal.w;
    float sign = 1.0f;
    if (dot < 0.0f) {
        dot = -dot;
        sign = -1.0f;
    }
    float from = 1.0f - rate;
    float to = rate;
    if (dot < 0.99999988f) {
        float angle = acosf(dot);
        float inverse = 1.0f / std::sqrt(1.0f - dot * dot);
        to = sinf(angle * to) * inverse;
        from = sinf(from * angle) * inverse;
    }
    to *= sign;
    q.x = q.x * from + goal.x * to;
    q.y = q.y * from + goal.y * to;
    q.z = q.z * from + goal.z * to;
    q.w = q.w * from + goal.w * to;
}

// 0x1402868b0 Turns the upper body to a point. Answers whether it is turned.
int Chara::LookWithBody(float rate, float unused, int flags, const XG::Eva::EmVector* target) {
    if (target == nullptr) {
        m_vec6f0.w = 0.0f;
    } else if (!(flags & 0x10)) {
        if (m_vec6f0.w == 0.0f) {
            m_vec6f0 = *target;
        } else {
            m_vec6f0.v = Mix(*target, 0.4f, m_vec6f0, 0.6f).v;
        }
        m_vec6f0.w = 1.0f;
    }
    XG::Eva::EmMatrix turn = XG::Eva::EmMathConst::mIdentity;
    AddBodyPitch(&turn, flags);
    AddBodyYaw(&turn, flags);
    XG::Eva::EmQuat goal;
    Battle::SetRotationFromBasis(reinterpret_cast<XG::Eva::EmVector*>(&goal), &turn);
    Slerp(m_quat6d0, goal, rate);
    const XG::Eva::EmQuat& identity = XG::Eva::EmMathConst::qIdentity;
    if (identity.y * m_quat6d0.y + identity.x * m_quat6d0.x + identity.z * m_quat6d0.z + identity.w * m_quat6d0.w < 0.99999988f) {
        Battle::MultiplyQuat(&AsQuat(m_skeleton->GetNodeLocalTransform(m_node_slot4e0[1]).rotate), &m_quat6d0);
        return 1;
    }
    return 0;
}

// 0x140286c90 Bends the body to the height of the point it looks at.
void Chara::AddBodyPitch(XG::Eva::EmMatrix* out, int flags) {
    int fixed = flags & 0x10;
    if (!(flags & 2)) {
        if (fixed == 0) {
            m_vec6e0.x = 0.0f;
        }
        return;
    }
    const XG::Eva::Transform& node = m_skeleton->GetNodeGlobalTransform(m_node_slot4e0[1]);
    float pitch;
    if (fixed == 0) {
        XG::Eva::EmVector direction;
        vf66(direction, 1);
        direction.v = _mm_sub_ps(m_vec6f0.v, direction.v);
        Normalize(direction);
        pitch = Clamp(asinf(Clamp(direction.y, -1.0f, 1.0f)), -0.523598790f, 0.785398185f);
        m_vec6e0.x = pitch;
    } else {
        pitch = m_vec6e0.x;
    }
    XG::Eva::EmMatrix turn;
    MatrixFromAxisAngle(&turn, ToNodeSpace(XG::Eva::EmMathConst::vX, node, turn), pitch);
    Battle::PostMultiplyMatrix(out, &turn);
}

// 0x140286ec0 Turns the body half way to the point it looks at.
void Chara::AddBodyYaw(XG::Eva::EmMatrix* out, int flags) {
    int fixed = flags & 0x10;
    if (!(flags & 4)) {
        if (fixed == 0) {
            m_vec6e0.y = 0.0f;
            m_body_yaw714 = 0.0f;
        }
        return;
    }
    int index = m_node_slot4e0[1];
    const XG::Eva::Transform& node = m_skeleton->GetNodeGlobalTransform(index);
    const XG::Eva::Transform& local = m_skeleton->GetNodeLocalTransform(index);
    XG::Eva::EmMatrix turn;
    XG::Eva::EmVector axis = ToNodeSpace(XG::Eva::EmMathConst::vY, node, turn);
    if (fixed == 0) {
        XG::Eva::EmVector facing = Rotate(Negate(XG::Eva::EmMathConst::vZ), m_world_matrix);
        XG::Eva::EmVector direction;
        vf61(direction);
        direction.v = _mm_sub_ps(m_vec6f0.v, direction.v);
        Normalize(direction);
        direction.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(direction.v, facing.v), _mm_set1_ps(0.5f)), facing.v);
        m_vec6e0.y = atan2f(-direction.x, -direction.z) - atan2f(-facing.x, -facing.z);
        XG::Eva::EmVector angles;
        Battle::GetEulerAngles(&AsQuat(local.rotate), &angles.x, &angles.y, &angles.z);
        XG::Eva::EmVector front = Negate(XG::Eva::EmMathConst::vZ);
        MatrixFromAxisAngle(&turn, axis, m_vec6e0.y);
        front = Rotate(front, turn);
        m_body_yaw714 = Clamp(atan2f(-front.x, -front.z) + angles.y, -g_chara_body_yaw_limit, g_chara_body_yaw_limit);
        m_vec6e0.y = m_body_yaw714 - angles.y;
    }
    MatrixFromAxisAngle(&turn, axis, m_vec6e0.y);
    Battle::PostMultiplyMatrix(out, &turn);
}

// 0x1402874e0 Turns the neck and the head to a point. Answers whether they are turned.
int Chara::LookWithHead(float rate, float step, int flags, const XG::Eva::EmVector* target) {
    XG::Eva::EmVector angles;
    angles.v = XG::Eva::EmMathConst::vZero.v;
    if (target == nullptr) {
        m_vec6c0.w = 0.0f;
    } else {
        if (!(flags & 8)) {
            if (m_vec6c0.w == 0.0f) {
                m_vec6c0 = *target;
            } else {
                m_vec6c0.v = Mix(*target, 0.2f, m_vec6c0, 0.8f).v;
            }
        }
        XG::Eva::EmMatrix head;
        vf72(head, 2);
        XG::Eva::EmVector direction;
        direction.v = _mm_sub_ps(m_vec6c0.v, head.r[3]);
        XG::Eva::EmMatrix matrix = XG::Eva::EmMathConst::mIdentity;
        vf74(matrix);
        InvertRigidMatrix(&matrix);
        direction = Rotate(direction, matrix);
        XG::Eva::EmMatrix turn = XG::Eva::EmMathConst::mIdentity;
        Battle::MatrixFromQuat(&turn, &m_quat700);
        InvertRigidMatrix(&turn);
        direction = Rotate(direction, turn);
        float yaw = Magnitude(m_head_yaw710);
        if (yaw > g_chara_head_yaw_lift) {
            float lift = g_chara_head_yaw_limit < yaw ? g_chara_head_yaw_limit : yaw;
            float range = g_chara_head_yaw_limit - g_chara_head_yaw_lift;
            if (range > 0.0f) {
                lift = (lift - g_chara_head_yaw_lift) / range;
                direction.y += m_skeleton->GetNodeGlobalTransform(m_node_slot4e0[4]).translate.y * -0.5f * lift;
            }
        }
        if (flags & 1) {
            bool visible = true;
            if (!(flags & 4)) {
                XG::Eva::EmVector front = Negate(XG::Eva::EmMathConst::vZ);
                XG::Eva::EmVector flat;
                flat.x = direction.x;
                flat.y = 0.0f;
                flat.z = direction.z;
                flat.w = direction.w;
                Normalize(flat);
                if (front.y * flat.y + front.x * flat.x + front.z * flat.z < cosf(g_chara_eye_view_angle)) {
                    visible = false;
                }
            }
            if (visible) {
                CalcHeadAngles(&angles, &direction);
            }
        }
    }
    XG::Eva::EmVector previous = m_vec670[4];
    XG::Eva::EmVector delta = angles;
    delta.v = _mm_sub_ps(delta.v, previous.v);
    if ((delta.x * m_vec670[3].x < 0.0f || delta.y * m_vec670[3].y < 0.0f) && rate < 1.0f) {
        rate *= 0.1f;
        step *= 0.1f;
    }
    float square = delta.y * delta.y + delta.x * delta.x;
    float length = delta.z * delta.z + square;
    if (length < 0.1f) {
        rate *= (0.1f - length) * 10.0f;
    }
    XG::Eva::EmVector move;
    move.x = delta.x;
    move.y = delta.y;
    move.z = 0.0f;
    move.w = delta.w;
    XG::Eva::EmVector next = previous;
    next.v = _mm_add_ps(next.v, _mm_mul_ps(_mm_set1_ps(rate), delta.v));
    m_vec670[4].v = next.v;
    if (square > step * step) {
        Normalize(move);
        m_vec670[4].v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(step), move.v), m_vec670[4].v);
        m_vec670[4].x = move.x > 0.0f ? (std::min)(m_vec670[4].x, angles.x) : (std::max)(m_vec670[4].x, angles.x);
        m_vec670[4].y = move.y > 0.0f ? (std::min)(m_vec670[4].y, angles.y) : (std::max)(m_vec670[4].y, angles.y);
    }
    m_vec670[3].v = _mm_sub_ps(m_vec670[4].v, previous.v);
    const XG::Eva::EmVector& now = m_vec670[4];
    if (now.x * now.x + now.y * now.y + now.z * now.z > 0.001f) {
        int head = m_node_slot4e0[2];
        XG::Eva::EmQuat neck_turn, head_turn;
        XG::Eva::EmVector half;
        half.v = _mm_mul_ps(_mm_loadu_ps(&m_vec670[4].x), _mm_set1_ps(0.5f));
        QuatFromEulerAngles(&neck_turn, &half);
        half.v = _mm_mul_ps(_mm_loadu_ps(&m_vec670[4].x), _mm_set1_ps(0.5f));
        QuatFromEulerAngles(&head_turn, &half);
        if (m_node_slot4e0[3] >= 0) {
            Battle::MultiplyQuat(&AsQuat(m_skeleton->GetNodeLocalTransform(m_node_slot4e0[3]).rotate), &neck_turn);
        }
        if (head >= 0) {
            Battle::MultiplyQuat(&AsQuat(m_skeleton->GetNodeLocalTransform(head).rotate), &head_turn);
        }
        return 1;
    }
    return 0;
}

// Turns around the y axis.
static __forceinline XG::Eva::EmMatrix RotationY(float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    XG::Eva::EmMatrix out;
    out.Row(0) = XG::Eva::EmMathConst::mIdentity.Row(0);
    out.Row(1) = XG::Eva::EmMathConst::mIdentity.Row(1);
    out.Row(2) = XG::Eva::EmMathConst::mIdentity.Row(2);
    out.Row(3) = XG::Eva::EmMathConst::mIdentity.Row(3);
    out.m[0][0] = c;
    out.m[0][2] = -s;
    out.m[2][0] = s;
    out.m[2][2] = c;
    return out;
}

// 0x140287b00 The pitch (x) and yaw (y) that turn the head to a direction.
void Chara::CalcHeadAngles(XG::Eva::EmVector* out, const XG::Eva::EmVector* direction) {
    int head = m_node_slot4e0[2];
    const XG::Eva::Transform& node = m_skeleton->GetNodeGlobalTransform(head);
    const XG::Eva::Transform& local = m_skeleton->GetNodeLocalTransform(head);
    XG::Eva::EmMatrix world;
    vf72(world, 2);
    XG::Eva::EmVector angles;
    Battle::GetEulerAngles(&AsQuat(local.rotate), &angles.x, &angles.y, &angles.z);
    XG::Eva::EmVector facing =
        RotateCopy(Negate(XG::Eva::EmMathConst::vZ), m_skeleton->GetNodeGlobalMatrix(m_node_slot4e0[2]));
    XG::Eva::EmMatrix matrix = XG::Eva::EmMathConst::mIdentity;
    Battle::MatrixFromQuat(&matrix, &m_quat700);
    InvertRigidMatrix(&matrix);
    facing = RotateCopy(facing, matrix);
    XG::Eva::EmVector to = *direction;
    to.y = 0.0f;
    Normalize(to);
    XG::Eva::EmVector from;
    from.x = facing.x;
    from.y = 0.0f;
    from.z = facing.z;
    from.w = facing.w;
    Normalize(from);
    float yaw = WrapAngle(atan2f(-to.x, -to.z) - atan2f(-from.x, -from.z));
    m_head_yaw710 = angles.y + yaw;
    if (m_head_yaw710 < -g_chara_head_yaw_limit) {
        m_head_yaw710 = -g_chara_head_yaw_limit;
    } else if (m_head_yaw710 > g_chara_head_yaw_limit) {
        m_head_yaw710 = g_chara_head_yaw_limit;
    }
    yaw = m_head_yaw710 - angles.y;
    out->y = yaw;

    XG::Eva::EmVector aim = *direction;
    matrix = XG::Eva::EmMathConst::mIdentity;
    Battle::MatrixFromQuat(&matrix, &m_quat700);
    aim = Rotate(aim, matrix);
    Battle::MatrixFromQuat(&matrix, &AsQuat(node.rotate));
    XG::Eva::EmMatrix turn = RotationY(yaw);
    matrix = Multiply(turn, matrix);
    InvertRigidMatrix(&matrix);
    aim = Rotate(aim, matrix);
    aim.x = 0.0f;
    Normalize(aim);
    float pitch = WrapAngle(atan2f(aim.y, -aim.z));
    // The further the head is turned aside, the less it can look up.
    float rate = Magnitude(m_head_yaw710) * 0.636619747f < 1.0f ? 1.0f - Magnitude(m_head_yaw710) * 0.636619747f : 0.0f;
    if (pitch < g_chara_head_pitch_min) {
        out->x = g_chara_head_pitch_min;
    } else {
        float limit = (rate * 0.7f + 0.3f) * g_chara_head_pitch_max;
        out->x = limit < pitch ? limit : pitch;
    }
}

// ---- skeleton ----

// 0x140287300 How much higher the pelvis is than that of the default body.
void Chara::CalcBodyHeight() {
    m_unk724 = 0.0f;
    if (m_unk730 == 0) {
        return;
    }
    int now = vf106(m_anim_index5a8);
    int before = vf106(m_unk5aa);
    short index = m_anim_index5a8;
    const CharaAnimation* anim = m_arr58[index];
    if (anim == nullptr || !(anim->m_flagsa4 & CharaAnimation::FLAG_PLAYING)) {
        return;
    }
    const CharaUnk30* owner = m_unk30;
    int own = m_unk5c8;
    int shared = owner->m_unkc8;
    int chara = own < 0 ? shared : own;
    const CharaBattleSystem::Entry& holds = g_chara_battle_system->entries[chara];
    int current = index;
    int previous = m_unk5aa;
    if (static_cast<unsigned int>(current - 12) <= 8 && holds.hold[current - 12] != 0) {
        now = 0;
    }
    if (static_cast<unsigned int>(previous - 12) <= 8 && holds.hold[previous - 12] != 0) {
        before = 0;
    }
    if (static_cast<unsigned int>(current - 66) <= 13 && holds.hold2[current - 66] != 0) {
        now = 0;
    }
    if (static_cast<unsigned int>(previous - 66) <= 13 && holds.hold2[previous - 66] != 0) {
        before = 0;
    }
    if (static_cast<unsigned int>(current - 80) <= 13 && holds.hold2[current - 66] != 0) {
        now = 0;
    }
    if (static_cast<unsigned int>(previous - 80) <= 13 && holds.hold2[previous - 66] != 0) {
        before = 0;
    }
    if (now == 0 && before == 0) {
        return;
    }
    int pelvis = m_node_slot4e0[4];
    const XG::Eva::Transform& root = m_skeleton->GetNodeGlobalTransform(m_node_slot4e0[0]);
    const XG::Eva::Transform& body = m_skeleton->GetNodeGlobalTransform(pelvis);
    float rate = 1.0f;
    float height = body.translate.y - root.translate.y;
    if (before != 0) {
        if (now == 0) {
            height = m_body_height72c - m_root_height728;
            rate -= anim->m_blend7c;
        }
    } else if (now != 0) {
        rate = anim->m_blend7c;
    }
    m_unk724 = (m_unk718 - 1.0f) * height * rate;
    if (now != 0) {
        m_root_height728 = root.translate.y;
        m_body_height72c = body.translate.y;
    }
}

// 0x140288230 Computes the global transforms and the matrices of all nodes.
void Chara::CalcNodeMatrices() {
    if (m_skeleton == nullptr) {
        return;
    }
    m_skeleton->CalcNodeGlobalTransforms();
    vf141();
    m_skeleton->SolveNodeGlobalTransforms();
    XG::Eva::Skeleton* skeleton = m_skeleton;
    unsigned int nodes = skeleton->GetNodeNum();
    const XG::Eva::Transform* transforms = skeleton->GetNodeGlobalTransforms();
    XG::Eva::EmMatrix* matrices = skeleton->GetNodeGlobalMatrices();
    for (unsigned int i = 0; i < nodes; ++i) {
        const XG::Eva::Transform& transform = transforms[i];
        XG::Eva::EmMatrix rotation;
        Battle::MatrixFromQuat(&rotation, &AsQuat(transform.rotate));
        rotation.r[0] = _mm_mul_ps(rotation.r[0], _mm_set1_ps(transform.scale.x));
        rotation.r[1] = _mm_mul_ps(rotation.r[1], _mm_set1_ps(transform.scale.y));
        rotation.r[2] = _mm_mul_ps(rotation.r[2], _mm_set1_ps(transform.scale.z));
        rotation.Row(3) = transform.translate;
        matrices[i] = rotation;
    }
    m_skeleton->CalcNodeSkinMatrices(0);
}

// 0x140288340 How far the pelvis is moved by the body shape.
void Chara::CalcPelvisOffset() {
    m_vec670[2] = XG::Eva::EmMathConst::vZero;
    if (m_unk730 != 0 || m_unk734 != 0) {
        return;
    }
    int node = m_skeleton->FindNodeIndex("b_C_Pelvis");
    const XG::Eva::Transform& local = m_skeleton->GetNodeLocalTransform(node);
    const XG::Eva::Transform& global = m_skeleton->GetNodeGlobalTransform(node);
    XG::Eva::EmQuat rotation;
    Battle::SetRotationFromBasis(reinterpret_cast<XG::Eva::EmVector*>(&rotation), &m_world_matrix);
    XG::Eva::EmVector angles;
    Battle::GetEulerAngles(&rotation, &angles.x, &angles.y, &angles.z);
    XG::Eva::EmMatrix turn = RotationY(-angles.y);
    XG::Eva::EmVector now = RotateCopy(global.translate, turn);
    XG::Eva::EmVector rest = RotateCopy(local.translate, turn);
    m_vec670[2].v = _mm_sub_ps(now.v, rest.v);
    m_vec670[2].y = -m_vec670[2].y;
}

// 0x14028b040 How far the model is moved so that a node stays where it is.
void Chara::CalcRootOffset() {
    if (m_skeleton == nullptr || m_anim_index5a8 == -1) {
        return;
    }
    const CharaAnimation* anim = m_arr58[m_anim_index5a8];
    if (anim == nullptr || !(anim->m_flagsa4 & CharaAnimation::FLAG_PLAYING)) {
        return;
    }
    int root = m_node_slot4e0[0];
    XG::Eva::EmVector& offset = m_vec670[0];
    if (m_sub758.m_unk18 != 0 && (anim->m_play.flags & 0x70)) {
        if (anim->m_play.flags & 0x20) {
            offset = Negate(m_skeleton->GetNodeGlobalTransform(root).translate);
        } else {
            const XG::Eva::Transform& pelvis = m_skeleton->GetNodeGlobalTransform(m_node_slot4e0[4]);
            if (anim->m_play.flags & 0x40) {
                offset.Set(0.0f, -pelvis.translate.y, 0.0f, 0.0f);
            } else {
                offset = Negate(pelvis.translate);
            }
        }
        offset.v = Rotate(offset, m_world_matrix).v;
    }
    if (anim->m_play.flags & 0x1c00) {
        const XG::Eva::Transform& transform = m_skeleton->GetNodeGlobalTransform(root);
        if (anim->m_play.flags & 0x400) {
            offset.x = -transform.translate.x;
        }
        if (anim->m_play.flags & 0x800) {
            offset.y = -transform.translate.y;
        }
        if (anim->m_play.flags & 0x1000) {
            offset.z = -transform.translate.z;
        }
        offset.v = Rotate(offset, m_world_matrix).v;
    }
    CalcBodyHeight();
    offset.w = 0.0f;
    if (anim->m_blend7c >= 1.0f) {
        m_sub758.m_unk18 = 0;
    }
}

// 0x14028b290 Moves the textures of the eyes after the nodes of the irises.
void Chara::UpdateEyes() {
    static const int EYE_BODY = 2;
    XG::Eva::EmVector rate;
    const char* materials[4][2] = {
        {"eye_l", "eye_r"}, {"eye_l_sub", "eye_r_sub"}, {"eye_L_SS", "eye_R_SS"}, {"eye_L_SS3", "eye_R_SS3"}};
    const char* irises[2] = {"f_L_EyeIris", "f_R_EyeIris"};
    rate.v = _mm_mul_ps(_mm_set1_ps(7.5f), XG::Eva::EmMathConst::vOne.v);
    CharaSub370* body = m_arr370[EYE_BODY];
    if (body != nullptr) {
        for (int i = 0; i < 2; ++i) {
            float value = body->FuncC0C0(i);
            if (value > 0.0f) {
                (&rate.x)[i] *= value;
            }
        }
    }
    XG::Eva::Model* model = m_skeleton->GetModel(EYE_BODY);
    if (model == nullptr) {
        return;
    }
    XG::Eva::EmMaterialContainer* container = model->GetMaterial();
    if (container == nullptr) {
        return;
    }
    for (unsigned int eye = 0; eye < 2; ++eye) {
        int node = m_skeleton->FindNodeIndex(irises[eye]);
        if (node < 0) {
            continue;
        }
        const XG::Eva::Transform& bind = m_skeleton->GetNodeBindTransform(node);
        const XG::Eva::Transform& local = m_skeleton->GetNodeLocalTransform(node);
        XG::Eva::EmVector offset;
        offset.v = _mm_mul_ps(_mm_sub_ps(bind.translate.v, local.translate.v), rate.v);
        for (int i = 0; i < sizeof(materials) / sizeof(materials[0]); ++i) {
            int index = container->GetIndex(materials[i][eye]);
            if (index < 0) {
                continue;
            }
            XG::Eva::EmMaterial* material = container->GetMaterial(index);
            material->SetParameter(static_cast<XG::Eva::EmShaderParamId>(0x13), &offset.x, 1);
            material->SetParameter(static_cast<XG::Eva::EmShaderParamId>(0x14), &offset.y, 1);
        }
    }
}

static const char* const g_chara_blend_nodes[6] = {"g_C_Head", "g_R_Hand", "g_L_Hand", "g_C_Pelvis", "g_R_Foot", "g_L_Foot"};

// 0x1402899f0 Lists the nodes vf141 computes without the scale of their parents.
void Chara::FindGripNodes() {
    m_sub7d8.m_list.clear();
    if (m_skeleton == nullptr) {
        return;
    }
    for (unsigned int i = 0, nodes = m_skeleton->GetNodeNum(); i < nodes; ++i) {
        const char* name = m_skeleton->GetNodeName(i);
        for (unsigned int j = 0; j < 6; ++j) {
            if (std::strcmp(name, g_chara_blend_nodes[j]) == 0) {
                m_sub7d8.m_list.push_back(i);
                break;
            }
        }
        if (m_sub7d8.m_list.size() >= 6) {
            break;
        }
    }
}

// ---- costume ----

// Bits of the body parts whose materials a part covers.
static __forceinline int GetCoverMask(const CharaPolyObj* part) {
    CharaSub370* resource = part->GetResource();
    return resource != nullptr ? resource->FuncDF90() : 0;
}
// Bits of the body parts a part hides.
static __forceinline int GetHideMask(const CharaPolyObj* part) {
    CharaSub370* resource = part->GetResource();
    return resource != nullptr ? resource->FuncE000() : 0;
}

// 0x1402896b0 Lists the techniques of toon materials that can get stains.
void Chara::FindStainTechniques() {
    const char* names1[] = {"TOON", "STAIN"};
    const char* names2[] = {"TOON", "STN"};
    const char* names3[] = {"TN", "STN"};
    const char* excluded[] = {"STAIN1", "STN1"};
    XG::Eva::EmTechniqueContainer* techniques = XG::Eva::EmTechniqueContainer::GetInstance();
    for (int i = 0; i < techniques->GetSize(); ++i) {
        const char* name = techniques->GetName(i);
        bool found = true;
        for (int j = 0; j < 2; ++j) {
            if (std::strstr(name, names1[j]) == nullptr) {
                found = false;
                break;
            }
        }
        if (!found) {
            found = true;
            for (int j = 0; j < 2; ++j) {
                if (std::strstr(name, names2[j]) == nullptr) {
                    found = false;
                    break;
                }
            }
        }
        if (!found) {
            found = true;
            for (int j = 0; j < 2; ++j) {
                if (std::strstr(name, names3[j]) == nullptr) {
                    found = false;
                    break;
                }
            }
        }
        if (!found) {
            continue;
        }
        for (unsigned int j = 0; j < 2; ++j) {
            if (std::strstr(name, excluded[j]) != nullptr) {
                found = false;
                break;
            }
        }
        if (found) {
            m_sub738.m_list.push_back(i);
        }
    }
}

// 0x140288610 Whether body part `part` stays visible although part `by` can
// hide it: the part set of `by` lists the sets of `part` it goes with.
int Chara::IsCompatiblePart(int part, int by, int variant) {
    int part_set = -1;
    int by_set = -1;
    if (IsTransformedCode(m_unk30->m_chara_code)) {
        if (m_arr370[by] != nullptr) {
            by_set = m_arr370[by]->m_part_set218;
        }
        if (m_arr370[part] != nullptr) {
            part_set = m_arr370[part]->m_part_set218;
        }
    }
    const CharaDataFile* data = m_unk30->m_data;
    if (data == nullptr) {
        return 0;
    }
    const CharaDataPartSet* set = data->GetPartSet(by_set);
    if (set == nullptr) {
        return 0;
    }
    const CharaDataPart* data_part = set->GetPart(by);
    if (data_part == nullptr) {
        return 0;
    }
    const CharaDataPartLink* link = nullptr;
    const CharaDataPartVariant* data_variant = data_part->GetVariant(variant);
    if (data_variant != nullptr) {
        for (int i = 0; i < data_variant->link_count; ++i) {
            const CharaDataPartLink* entry = data_variant->GetLink(i);
            if (entry != nullptr && entry->part == part) {
                link = entry;
                break;
            }
        }
    } else {
        for (int i = 0; i < data_part->link_count; ++i) {
            const CharaDataPartLink* entry = data_part->GetLink(i);
            if (entry != nullptr && entry->part == part) {
                link = entry;
                break;
            }
        }
    }
    if (link == nullptr) {
        return 0;
    }
    for (int i = 0; i < link->set_count; ++i) {
        if (part_set == link->GetSet(i)) {
            return 1;
        }
    }
    return 0;
}

// How the toon shader draws a model into a sub buffer.
static __forceinline void ApplySubBufferFlags(ToonFlags* flags, int type) {
    switch (type) {
    case 1:
    case 4:
        flags->Set(3);
        flags->Set(5);
        flags->Set(6);
        break;
    case 2:
        flags->Set(0);
        flags->Set(1);
        flags->Set(4);
        flags->Set(5);
        flags->Set(6);
        break;
    case 3:
        flags->Set(0);
        flags->Set(1);
        flags->Set(4);
        flags->Set(5);
        flags->Set(6);
        flags->Set(7);
        break;
    case 5:
        flags->Set(8);
        flags->Set(9);
        flags->Set(10);
        flags->Set(11);
        flags->Set(12);
        break;
    case 6:
        flags->bits.reset();
        flags->Set(13);
        break;
    }
    flags->m_unk08 = 1;
}

// 0x1402895e0
void Chara::SetSubBufferFlags(ToonFlags* flags, int type) {
    switch (type) {
    case 1:
    case 4:
        flags->Set(3);
        flags->Set(5);
        flags->Set(6);
        flags->m_unk08 = 1;
        break;
    case 2:
        flags->Set(0);
        flags->Set(1);
        flags->Set(4);
        flags->Set(5);
        flags->Set(6);
        flags->m_unk08 = 1;
        break;
    case 3:
        flags->Set(0);
        flags->Set(1);
        flags->Set(4);
        flags->Set(5);
        flags->Set(6);
        flags->Set(7);
        flags->m_unk08 = 1;
        break;
    case 5:
        flags->Set(8);
        flags->Set(9);
        flags->Set(10);
        flags->Set(11);
        flags->Set(12);
        flags->m_unk08 = 1;
        break;
    case 6:
        flags->bits.reset();
        flags->Set(13);
        flags->m_unk08 = 1;
        break;
    }
}

// 0x1402887d0 Gives the models the flags of the sub buffer.
void Chara::UpdateToonFlags() {
    for (int i = 0; i < 10; ++i) {
        CharaSub370* body = m_arr370[i];
        if (body == nullptr) {
            continue;
        }
        ToonFlags flags = body->FuncDF70();
        ApplySubBufferFlags(&flags, m_sub7d8.m_unk18);
        body->vf07(&flags);
    }
}

// 0x140288930 Registers the models of the body with the skeleton, except the
// ones another part hides.
void Chara::RegisterModels() {
    for (int i = 0; i < 10; ++i) {
        CharaSub370* body = static_cast<unsigned int>(i) <= 9 ? m_arr370[i] : nullptr;
        if (body == nullptr) {
            m_skeleton->UnregisterModel(i);
            continue;
        }
        XG::Eva::Model* model = body->GetModel();
        int hidden = model == nullptr;
        for (int j = 0; j < 10; ++j) {
            if (i != j && m_arr370[j] != nullptr && (m_arr370[j]->FuncE000() & (1 << i))) {
                hidden = 1;
                break;
            }
        }
        if (hidden == 0) {
            for (int j = 0; j < 0x22; ++j) {
                CharaPolyObj* part = m_arr3c0[j];
                if (part != nullptr && part->m_unk12c != 0 && (GetHideMask(part) & (1 << i))) {
                    hidden = 1;
                    break;
                }
            }
        }
        XG::Eva::Skeleton* skeleton = m_skeleton;
        if (hidden == 0) {
            skeleton->RegisterModel(model, i, 0);
        } else {
            skeleton->UnregisterModel(i);
        }
    }
}

// The product of vf146 with the sums added into the products, as in
// PhysVarChar::MakeBody.
static __forceinline __m128 MultiplyRow(XG::Eva::EmVector row, __m128 x, __m128 y, __m128 z, __m128 w) {
    __m128 rw = _mm_mul_ps(w, _mm_set1_ps(row.w));
    __m128 rz = _mm_mul_ps(z, _mm_set1_ps(row.z));
    rz = _mm_add_ps(rz, rw);
    __m128 ry = _mm_mul_ps(y, _mm_set1_ps(row.y));
    __m128 rx = _mm_mul_ps(x, _mm_set1_ps(row.x));
    rx = _mm_add_ps(rx, ry);
    rx = _mm_add_ps(rx, rz);
    return rx;
}
static __forceinline XG::Eva::EmMatrix MultiplyRows(const XG::Eva::EmMatrix& a, const XG::Eva::EmMatrix& b) {
    const __m128 x = b.r[0];
    const __m128 y = b.r[1];
    const __m128 z = b.r[2];
    const __m128 w = b.r[3];
    const XG::Eva::EmVector a0 = a.Row(0);
    const XG::Eva::EmVector a1 = a.Row(1);
    const XG::Eva::EmVector a2 = a.Row(2);
    const XG::Eva::EmVector a3 = a.Row(3);
    XG::Eva::EmMatrix out;
    out.r[0] = MultiplyRow(a0, x, y, z, w);
    out.r[1] = MultiplyRow(a1, x, y, z, w);
    out.r[2] = MultiplyRow(a2, x, y, z, w);
    out.r[3] = MultiplyRow(a3, x, y, z, w);
    return out;
}
static inline XG::Eva::EmQuat Divided(const XG::Eva::EmQuat& q, float divisor) {
    const __m128 v = _mm_load_ps(&q.x);
    XG::Eva::EmQuat out;
    _mm_store_ps(&out.x, _mm_div_ps(v, _mm_set1_ps(divisor)));
    return out;
}

// 0x140288a40 Makes the body of an attachment in the physics world, between two
// steps of it. One that the node already has for the same attachment goes.
void Chara::OnCreateAttachBody(CharaWorld778* chara_world, int index, const CharaDataAttach* data) {
    if (chara_world != m_world778 || chara_world == nullptr || data == nullptr) {
        return;
    }
    const char* name = data->GetName();
    if (name == nullptr) {
        return;
    }
    const int node = m_skeleton->FindNodeIndex(name);
    if (node < 0) {
        return;
    }
    MapPhysicsWorld* physics = reinterpret_cast<MapPhysicsWorld*>(chara_world);
    for (std::list<CharaListEntry570>::iterator it = m_list570.begin(); it != m_list570.end(); ++it) {
        if (it->node == node && it->index == index) {
            if (it->id.IsValid()) {
                sub_140307ef0(physics, reinterpret_cast<const MapBodyId&>(it->id));
                sub_140303920(physics, reinterpret_cast<const MapBodyId&>(it->id));
            }
            m_list570.erase(it);
            break;
        }
    }

    // Turned about x first, then about y, then about z.
    __m128 axis_x = XG::Eva::EmMathConst::mIdentity.r[0];
    __m128 axis_y = XG::Eva::EmMathConst::mIdentity.r[1];
    __m128 axis_z = XG::Eva::EmMathConst::mIdentity.r[2];
    const float sx = sinf(data->rotation[0]);
    const float cx = cosf(data->rotation[0]);
    const float sy = sinf(data->rotation[1]);
    const float cy = cosf(data->rotation[1]);
    const float sz = sinf(data->rotation[2]);
    const float cz = cosf(data->rotation[2]);
    const float turn_xx = cz * cy;
    const float turn_xy = sz * cy;
    const float turn_xz = -sy;
    const float turn_yx = sy * sx * cz - sz * cx;
    const float turn_yy = sy * sx * sz + cz * cx;
    const float turn_yz = cy * sx;
    const float turn_zx = sy * cx * cz + sz * sx;
    const float turn_zy = sz * sy * cx - cz * sx;
    const float turn_zz = cy * cx;
    const XG::Eva::EmVector offset(data->offset[0], data->offset[1], data->offset[2], 1.0f);
    XG::Eva::EmMatrix local;
    local.r[3] = offset.v;

    // Where the node is in the world, without its scale.
    __m128 position, rotation;
    {
        XG::Eva::EmMatrix world = XG::Eva::EmMathConst::mIdentity;
        vf74(world);
        const XG::Eva::EmMatrix& node_matrix = m_skeleton->GetNodeGlobalMatrix(node);
        XG::Eva::EmMatrix matrix;
        axis_x.m128_f32[0] = turn_xx;
        axis_x.m128_f32[1] = turn_xy;
        axis_x.m128_f32[2] = turn_xz;
        local.r[0] = axis_x;
        matrix.r[0] = axis_x;
        axis_y.m128_f32[0] = turn_yx;
        axis_y.m128_f32[1] = turn_yy;
        axis_y.m128_f32[2] = turn_yz;
        local.r[1] = axis_y;
        matrix.r[1] = axis_y;
        axis_z.m128_f32[0] = turn_zx;
        axis_z.m128_f32[1] = turn_zy;
        axis_z.m128_f32[2] = turn_zz;
        local.r[2] = axis_z;
        matrix.r[2] = axis_z;
        matrix.r[3] = offset.v;
        matrix = MultiplyRows(*Battle::PostMultiplyMatrix(&matrix, &node_matrix), world);
        Battle::NormalizeVector(&matrix.Row(0));
        Battle::NormalizeVector(&matrix.Row(1));
        Battle::NormalizeVector(&matrix.Row(2));
        XG::Eva::EmQuat q;
        Battle::SetRotationFromBasis(reinterpret_cast<XG::Eva::EmVector*>(&q), &matrix);
        const float square = q.y * q.y + q.x * q.x + q.z * q.z + q.w * q.w;
        if (square == 0.0f) {
            q.v = XG::Eva::EmMathConst::qIdentity.v;
        } else {
            q = Divided(q, sqrtf(square));
        }
        position = _mm_setr_ps(matrix.m[3][0], matrix.m[3][1], matrix.m[3][2], 0.0f);
        rotation = _mm_setr_ps(q.x, q.y, q.z, q.w);
    }

    MapBodyInfo info;
    {
        // Where the body is on the node; replaced below.
        XG::Eva::EmQuat turn;
        Battle::SetRotationFromBasis(reinterpret_cast<XG::Eva::EmVector*>(&turn), &local);
        info.m_rotation.v = _mm_setr_ps(turn.x, turn.y, turn.z, turn.w);
        info.m_position.v = _mm_setr_ps(offset.x, offset.y, offset.z, 0.0f);
    }

    const XG::Eva::EmVector& scale = m_skeleton->GetNodeGlobalTransform(node).scale;
    const float scale_y = scale.y;
    const float scale_x = scale.x;
    const float scale_z = scale.z;
    const float average = (scale_y + scale_x + scale_z) * (1.0f / 3.0f);
    switch (data->shape) {
        case CharaDataAttach::SHAPE_BOX: {
            const XG::Eva::EmVector half_edges(data->size[0] * 0.5f * scale_x, data->size[1] * 0.5f * scale_y,
                                               data->size[2] * 0.5f * scale_z, 0.0f);
            info.m_shape = sub_140ca06d0(half_edges, 0.01f, MapShapeConfig());
            break;
        }
        case CharaDataAttach::SHAPE_SPHERE: {
            const XG::Eva::EmVector center(0.0f, 0.0f, 0.0f, 0.0f);
            const float radius = average * data->size[0];
            MapSphereShape* sphere = new MapSphereShape(center, radius);
            sphere->m_size = sizeof(MapSphereShape);
            info.m_shape = sphere;
            break;
        }
        case CharaDataAttach::SHAPE_CYLINDER: {
            const float radius = average * data->size[0];
            const XG::Eva::EmVector half_edges(radius, data->size[1] * 0.5f * average, radius, 0.0f);
            info.m_shape = sub_140ca0b10(half_edges, 8, 0.01f, MapShapeConfig());
            break;
        }
        case CharaDataAttach::SHAPE_CAPSULE: {
            const XG::Eva::EmVector top(0.0f, data->size[1] * 0.5f * average, 0.0f, 0.0f);
            const XG::Eva::EmVector bottom(0.0f, data->size[1] * -0.5f * average, 0.0f, 0.0f);
            const float radius = average * data->size[0];
            const int size = sub_140c899e0(8, 6, 0x18, 0x80);
            MapCapsuleShape* capsule = new (size) MapCapsuleShape(bottom, top, radius);
            capsule->m_size = static_cast<unsigned short>(size);
            info.m_shape = capsule;
            break;
        }
    }
    info.m_position.v = position;
    info.m_rotation.v = rotation;
    info.m_motion_type = 1;
    info.m_unknown16 = 5;
    info.m_mass = FLT_MAX;
    info.m_unknown10 = data->unk00;
    info.m_material = static_cast<MapNamedMaterials*>(physics)->GetMaterial("CommonChara").value;
    const MapBodyId id = physics->AddBody(info, 0, 0);
    if (id.IsValid()) {
        sub_140c80c50(physics, &id, 1, 1, 0);
        const __m128 rows[4] = {axis_x, axis_y, axis_z, offset.v};
        m_list570.push_back(CharaListEntry570(node, reinterpret_cast<const CharaBodyId&>(id), rows, index, data->unk00));
    }
    sub_140ab7e60(info.m_shape);
}

// 0x140289400 Creates the parts attached to a body part.
void Chara::CreateParts(int index) {
    if (static_cast<unsigned int>(index) > 9) {
        return;
    }
    CharaSub370* body = m_arr370[index];
    if (body != nullptr) {
        std::list<CharaSub370*> resources;
        body->FuncC000(&resources);
        std::list<CharaSub370*>::iterator it = resources.begin();
        std::list<CharaSub370*>::iterator end = resources.end();
        for (int i = 0; i < 3; ++i) {
            CharaPolyObj* part = m_arr3c0[index * 3 + i];
            if (part == nullptr) {
                continue;
            }
            if (it != end) {
                part->FuncDFC0(*it, m_world778);
                part->FuncC440();
                ++it;
            } else {
                part->FuncD9A0();
            }
        }
    } else {
        for (int i = 0; i < 3; ++i) {
            CharaPolyObj* part = m_arr3c0[index * 3 + i];
            if (part != nullptr) {
                part->FuncD9A0();
            }
        }
    }
}

// 0x140289560 The first 30 parts are compared by their number in the body
// part, not by the body part itself.
void Chara::RefreshPartMaterials(int group) {
    for (int i = 0; i < 0x22; ++i) {
        if (group != -1) {
            if (i < 30) {
                if (static_cast<int>(i % 3u) != group) {
                    continue;
                }
            } else if (m_group_id4d0[i - 30] != group) {
                continue;
            }
        }
        if (m_arr3c0[i] != nullptr) {
            m_arr3c0[i]->FuncE780();
        }
    }
}

// 0x140289850 Applies the light of the scene and tells the models which light they use.
void Chara::ApplyLight(XG::Eva::EmDrawContext* ctx, const XG::Eva::EmMatrix& world) {
    LightingInterface* lighting = LightingInterface::GetInstancePtr();
    XG::Eva::EmVector position;
    vf66(position, 1);
    lighting->Apply(ctx, 0, position, ctx->GetContextId(), m_unk5b0);
    vf38(lighting->GetCharaLightSourceID(ctx->GetContextId()));
    for (int i = 0; i < 10; ++i) {
        CharaSub370* body = m_arr370[i];
        if (body == nullptr) {
            continue;
        }
        XG::DynToon::DynToonLightApplyingMCbFunctor<14>* functor =
            reinterpret_cast<XG::DynToon::DynToonLightApplyingMCbFunctor<14>*>(body->FuncDFB0(0));
        if (functor == nullptr) {
            continue;
        }
        SceneDynToonLightManager* manager = SceneDynToonLightManager::GetInstancePtr();
        if (manager == nullptr) {
            continue;
        }
        const XG::DynToon::IDynToonLightSource* light = manager->GetLightSource(m_unk5b4);
        if (light == nullptr) {
            light = manager->GetUnlitLightSource();
        }
        functor->m_light = light;
        XG::Eva::EmMatrix inverse;
        Battle::InvertMatrix(&inverse, &world);
        if (light != nullptr) {
            light->GetPosition(functor->m_position);
        } else {
            functor->m_position.Set(0.0f, 0.0f, 0.0f, 1.0f);
        }
        functor->m_position.v = _mm_add_ps(Rotate(functor->m_position, inverse).v, inverse.r[3]);
    }
}

// Shows or hides the materials a costume part can cover. The ones named
// "hide_...from_<part>" depend on that part, the other "hide_" ones on any.
static __forceinline void HideMaterials(XG::Eva::EmMaterialContainer* materials, CharaSub370* const* bodies,
                                        const char* const (&part_names)[5], int covered, const int (&covered_by)[10]) {
    for (int i = 0; i < materials->GetSize(); ++i) {
        XG::Eva::EmMaterial* material = materials->GetMaterial(i);
        std::string name = material->GetMaterialName();
        if (name.find("hide_") == std::string::npos) {
            continue;
        }
        if (name.find("from_") == std::string::npos) {
            material->GetContextParameter()->SetHidden(covered);
        } else {
            for (int part = 5; part <= 9; ++part) {
                if (bodies[part] != nullptr && name.find(part_names[part - 5]) != std::string::npos) {
                    material->GetContextParameter()->SetHidden(covered_by[part]);
                    break;
                }
            }
        }
    }
}

// 0x140289ae0 Hides the materials that other costume parts cover.
void Chara::UpdateHiddenMaterials() {
    const char* part_names[5] = {"from_Hair", "from_Bust", "from_Pants", "from_Rist", "from_Boots"};
    int covered_by[10];
    for (int i = 0; i < 10; ++i) {
        XG::Eva::Model* model = m_skeleton->GetModel(i);
        if (model == nullptr) {
            continue;
        }
        XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
        if (materials == nullptr) {
            continue;
        }
        int covered = 0;
        for (int j = 0; j < 10; ++j) {
            covered_by[j] = 0;
            if (i != j && m_arr370[j] != nullptr && (m_arr370[j]->FuncDF90() & (1 << i)) && !IsCompatiblePart(i, j, -1)) {
                covered = 1;
                covered_by[j] = 1;
            }
        }
        if (covered == 0) {
            for (int j = 0; j < 30; ++j) {
                CharaPolyObj* part = m_arr3c0[j];
                if (part != nullptr && part->m_unk12c != 0 && (GetCoverMask(part) & (1 << i)) &&
                    !IsCompatiblePart(i, j / 3, -1)) {
                    covered_by[j / 3] = 1;
                    covered = 1;
                    break;
                }
            }
        }
        if (covered == 0) {
            for (int j = 0; j < 4; ++j) {
                CharaPolyObj* part = m_arr3c0[30 + j];
                if (part != nullptr && part->m_unk12c != 0 && (GetCoverMask(part) & (1 << i))) {
                    int group = m_group_id4d0[j];
                    if (group >= 0 && group < 10 && !IsCompatiblePart(i, group, part->GetNode())) {
                        covered_by[group] = 1;
                        covered = 1;
                        break;
                    }
                }
            }
        }
        HideMaterials(materials, m_arr370, part_names, covered, covered_by);
    }
    for (int i = 0; i < 0x22; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part == nullptr || part->m_unk12c == 0 || part->GetSkeleton() == nullptr) {
            continue;
        }
        XG::Eva::Model* model = part->GetSkeleton()->GetModel(0);
        if (model == nullptr) {
            continue;
        }
        XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
        if (materials == nullptr) {
            continue;
        }
        int body = i < 30 ? i / 3 : m_group_id4d0[i - 30];
        int covered = 0;
        for (int j = 0; j < 10; ++j) {
            covered_by[j] = 0;
            if (m_arr370[j] != nullptr && (m_arr370[j]->FuncDF90() & (1 << body)) && !IsCompatiblePart(body, j, -1)) {
                covered = 1;
                covered_by[j] = 1;
            }
        }
        if (covered == 0) {
            for (int j = 0; j < 0x22; ++j) {
                CharaPolyObj* other = m_arr3c0[j];
                if (other != nullptr && other->m_unk12c != 0 && (GetCoverMask(other) & (1 << body))) {
                    int group = j < 30 ? j / 3 : m_group_id4d0[j - 30];
                    if (!IsCompatiblePart(body, group, other->GetNode())) {
                        covered = 1;
                        covered_by[group] = 1;
                        break;
                    }
                }
            }
        }
        HideMaterials(materials, m_arr370, part_names, covered, covered_by);
    }

    // The hair (part 5) of a transformed character can come with its own one.
    if (!IsTransformedCode(m_unk30->m_chara_code)) {
        return;
    }
    const CharaDataFile* data = m_unk30->m_data;
    if (data == nullptr) {
        return;
    }
    CharaSub370* head = m_arr370[5];
    if (head == nullptr) {
        return;
    }
    unsigned int set_index = head->m_part_set218;
    const CharaDataPartSet* set = data->GetPartSet(set_index);
    if (set == nullptr) {
        return;
    }
    const CharaDataPart* hair = set->GetPart(5);
    if (hair != nullptr && (hair->model >= 0 || hair->variant_count > 0)) {
        const CharaDataPart* flags = set->GetPart(5);
        if (flags == nullptr || !(flags->flags & 0x80)) {
            return;
        }
        const XG::Eva::Model* model = head->GetModel();
        if (model == nullptr || model->GetId() == static_cast<int>(set_index)) {
            return;
        }
    }
    for (int i = 0; i < 0x22; ++i) {
        CharaPolyObj* part = m_arr3c0[i];
        if (part == nullptr || part->m_unk12c == 0 || part->GetSkeleton() == nullptr) {
            continue;
        }
        XG::Eva::Model* model = part->GetSkeleton()->GetModel(0);
        if (model == nullptr) {
            continue;
        }
        XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
        if (materials == nullptr) {
            continue;
        }
        int count = materials->GetSize();
        for (int j = 0; j < count; ++j) {
            XG::Eva::EmMaterial* material = materials->GetMaterial(j);
            if (material == nullptr) {
                continue;
            }
            std::string name = material->GetMaterialName();
            if (name.find("HAIR") != std::string::npos) {
                material->GetContextParameter()->SetHidden(1);
                continue;
            }
        }
    }
    CharaSub370* body = m_arr370[5];
    if (body == nullptr || !(body->FuncC0D0() & 4)) {
        return;
    }
    XG::Eva::Model* model = body->GetModel();
    if (model == nullptr) {
        return;
    }
    XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
    if (materials == nullptr) {
        return;
    }
    int count = materials->GetSize();
    for (int j = 0; j < count; ++j) {
        XG::Eva::EmMaterial* material = materials->GetMaterial(j);
        if (material == nullptr) {
            continue;
        }
        std::string name = material->GetMaterialName();
        if (name.find("HAIR") != std::string::npos) {
            material->GetContextParameter()->SetHidden(1);
        }
    }
}

// 0x14028ab50 Sorts the materials of the models by the passes that draw them.
void Chara::BuildMaterialGroups() {
    m_sub758.m_groups.clear();
    m_sub738.m_unk18 = 0;
    m_sub738.m_unk1c = 0;
    const char* afro_names[] = {"hair", "afro"};
    for (int i = 0; i < 10; ++i) {
        CharaSub370* body = m_arr370[i];
        if (body == nullptr) {
            CharaSub758::MaterialGroups none;
            m_sub758.m_groups.push_back(none);
            continue;
        }
        CharaSub758::MaterialGroups groups;
        ToonFlags flags = body->FuncDF70();
        if (m_sub7d8.m_unk18 != 0) {
            SetSubBufferFlags(&flags, m_sub7d8.m_unk18);
        }
        XG::Eva::Model* model = body->GetModel();
        if (model != nullptr) {
            const XG::Eva::EmMaterialContainer* materials = model->GetMaterial();
            if (materials != nullptr) {
                for (int j = 0; j < materials->GetSize(); ++j) {
                    const XG::Eva::EmMaterial* material = materials->GetMaterial(j);
                    if (material == nullptr) {
                        continue;
                    }
                    std::string name = material->GetMaterialName();
                    int group = CharaSub758::GROUP_DEPTH | CharaSub758::GROUP_COLOR;
                    if (body->FuncC0D0() & 0x100) {
                        for (int k = 0; k < sizeof(afro_names) / sizeof(afro_names[0]); ++k) {
                            if (name == afro_names[k]) {
                                group = (group & ~CharaSub758::GROUP_DEPTH) | CharaSub758::GROUP_DEPTH_AFRO;
                                m_sub738.m_unk18 = 1;
                            }
                        }
                    }
                    if (flags.bits[3]) {
                        group = (group & ~CharaSub758::GROUP_COLOR) | CharaSub758::GROUP_SUB_COLOR;
                        if (group & CharaSub758::GROUP_DEPTH_AFRO) {
                            group = (group & ~CharaSub758::GROUP_DEPTH_AFRO) | CharaSub758::GROUP_SUB_DEPTH_AFRO;
                        } else {
                            group = (group & ~CharaSub758::GROUP_DEPTH) | CharaSub758::GROUP_SUB_DEPTH;
                        }
                        m_sub738.m_unk1c = 1;
                    }
                    groups.insert(CharaSub758::MaterialGroups::value_type(j, group));
                }
            }
        }
        m_sub758.m_groups.push_back(groups);
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
