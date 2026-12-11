#include "Game/Common/Chara.h"
#include "Eva/Skeleton.h"

namespace XG {
namespace Game {
namespace Common {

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

}  // namespace Common
}  // namespace Game
}  // namespace XG
