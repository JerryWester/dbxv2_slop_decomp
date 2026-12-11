#include "Game/Common/Chara.h"
#include "Eva/Skeleton.h"
#include "Eva/Animation.h"
#include "Eva/Model.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "DynToon/DynToonRUController.h"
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
      m_unk710(nullptr),
      m_unk718(1.0f),
      m_unk71c(1.0f),
      m_unk720(1.0f),
      m_unk724(0.0f),
      m_unk728(nullptr),
      m_unk730(1),
      m_unk734(0),
      m_world778(nullptr),
      m_unk780(0),
      m_color_fade_engine(nullptr),
      m_unk790(0),
      m_unk794(0),
      m_unk7d0(0.99f),
      m_attach7f8(attach),
      m_unk810(nullptr),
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
    for (int i = 0; i < 5; ++i) {
        m_unk7a8[i] = nullptr;
    }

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
                                new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<Chara>(this, &Chara::FuncHavok8A40),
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

    Func99F0();
    Func96B0();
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

    for (unsigned int i = 0; i < 2; ++i) {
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
        m_arr58[index]->Func8B690();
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
    // The constructor clears this block as five pointers, but vf128 indexes it
    // in 0x14-byte steps; the real element type is not recovered.
    return reinterpret_cast<CharaRange7a8*>(m_unk7a8) + index;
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
            anim->FuncBA70(rate);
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
    XG::Eva::EmVector pos;
    pos.v = _mm_add_ps(m_world_matrix.r[3],
                       _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(l.x), m_world_matrix.r[0]),
                                             _mm_mul_ps(_mm_set1_ps(l.y), m_world_matrix.r[1])),
                                  _mm_mul_ps(_mm_set1_ps(l.z), m_world_matrix.r[2])));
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
    typedef std::reverse_iterator<CharaMaterialParam*> Iterator;
    for (Iterator it(m_sub800.m_end); it != Iterator(m_sub800.m_begin); ++it) {
        CharaMaterialParam& entry = *it;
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
        material->SetParameter(static_cast<XG::Eva::EmShaderParamId>(entry.param), entry.values.data(),
                               static_cast<int>(entry.values.size()));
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
                               new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<Chara>(this, &Chara::FuncHavok8A40),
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
        Func9400(i);
    }
    Func8930();
    Func9AE0();
    FuncAB50();
    for (int i = 0; i < 0x22; ++i) {
        if (m_arr3c0[i] != nullptr) {
            m_arr3c0[i]->FuncE780();
        }
    }
    vf130(1, 0);
    vf131(1, 0);
    Func99F0();
    Func87D0();
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
