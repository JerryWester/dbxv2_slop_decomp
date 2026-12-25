// XG::Game::Vfx::TtlVfxUtil
#include "XG/Heap.h"
#include "Game/Vfx/TtlVfxUtil.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Vfx/Manager.h"

namespace XG {
namespace Game {
namespace Vfx {

TtlVfxUtil::TtlVfxUtil()
    : m_default_group(-1),
      m_default_sub_id(4),
      m_vec50(Eva::EmMathConst::vW) {}

void TtlVfxUtil::Stop(int index, int force_id) {
    TtlVfxEntry& entry = m_entries[index];
    if (entry.m_vfx_id == -1) {
        return;
    }

    MobVfxParam param;
    if (entry.m_use_owner != 0 && force_id != 1) {
        param.m_effectId00 = -1;
    } else {
        param.m_effectId00 = entry.m_vfx_id;
    }
    if (entry.m_use_owner != 0) {
        param.m_owner08 = &entry.m_owner;
    }
    Manager::GetInstancePtr()->Play(&param, entry.m_group, entry.m_sub_id, 1, -1, -1);
}

void TtlVfxUtil::Finalize() {
    for (int i = 0; static_cast<size_t>(i) < m_entries.size(); ++i) {
        if (m_entries[i].m_vfx_id >= 0 && m_entries[i].m_use_owner == 0) {
            if (m_entries[i].m_vfx_id != -1) {
                MobVfxParam param;
                param.m_effectId00 = m_entries[i].m_vfx_id;
                Manager::GetInstancePtr()->Play(&param, m_entries[i].m_group, m_entries[i].m_sub_id, 1, -1, -1);
            }
        }
    }
    m_entries.clear();
    m_vfx_ids.clear();
    m_vec50 = Eva::EmMathConst::vW;
}

TtlVfxOwner* TtlVfxUtil::GetOwner(int index) {
    return &m_entries[index].m_owner;
}

Eva::EmVector TtlVfxUtil::GetPosition(int index) {
    if (m_entries[index].m_use_owner == 0) {
        return Eva::EmMathConst::vZero;
    }
    return m_entries[index].m_owner.GetPosition();
}

void TtlVfxUtil::Init(int count, int group, int sub_id, const int* vfx_ids) {
    Finalize();
    m_default_group = group;
    m_default_sub_id = sub_id;
    m_entries.resize(count);
    m_vfx_ids.resize(count);
    if (vfx_ids != nullptr) {
        for (int i = 0; static_cast<size_t>(i) < m_vfx_ids.size(); ++i) {
            m_vfx_ids[i] = vfx_ids[i];
        }
    } else {
        for (int i = 0; static_cast<size_t>(i) < m_vfx_ids.size(); ++i) {
            m_vfx_ids[i] = -1;
        }
    }
}

int TtlVfxUtil::IsInitialized() const {
    return !m_entries.empty();
}

void TtlVfxUtil::SetFlag0C(int index) {
    if (m_entries[index].m_use_owner != 0) {
        m_entries[index].m_owner.SetFlag0C();
    }
}

void TtlVfxUtil::SetVisible(int index, int visible) {
    if (m_entries[index].m_use_owner != 0) {
        m_entries[index].m_owner.SetVisible(visible);
    }
}

void TtlVfxUtil::SetReverse(int index, int reverse) {
    if (m_entries[index].m_use_owner != 0) {
        m_entries[index].m_owner.SetReverse(reverse);
    }
}

void TtlVfxUtil::SetCharaIndex(int index, int chara_index) {
    m_entries[index].m_owner.SetCharaIndex(chara_index);
}

void TtlVfxUtil::SetMotionSync(int index, int enable, short start_frame, short max_frame) {
    if (m_entries[index].m_use_owner != 0) {
        m_entries[index].m_owner.SetMotionSync(enable);
        m_entries[index].m_owner.SetMotionFrames(start_frame, max_frame);
    }
}

void TtlVfxUtil::SetPosition(int index, const Eva::EmVector& pos) {
    if (m_entries[index].m_use_owner != 0) {
        m_entries[index].m_owner.SetPosition(pos.x, pos.y, pos.z);
    }
}

void TtlVfxUtil::SetRotation(int index, float x, float y, float z) {
    if (m_entries[index].m_use_owner != 0) {
        m_entries[index].m_owner.SetRotation(x, y, z);
    }
}

void TtlVfxUtil::SetRotationY(int index, float y) {
    if (m_entries[index].m_use_owner != 0) {
        m_entries[index].m_owner.SetRotationY(y);
    }
}

void TtlVfxUtil::SetScale(int index, float s) {
    if (m_entries[index].m_use_owner != 0) {
        m_entries[index].m_owner.SetScale(s, s, s);
    }
}

void TtlVfxUtil::SetScale(int index, float x, float y, float z) {
    if (m_entries[index].m_use_owner != 0) {
        m_entries[index].m_owner.SetScale(x, y, z);
    }
}

void TtlVfxUtil::SetScaleSafe(int index, float s) {
    if (static_cast<size_t>(index) < m_entries.size()) {
        m_entries[index].m_owner.SetScale(s, s, s);
    }
}

void TtlVfxUtil::Play(int index, int use_owner) {
    Play(index, m_default_group, m_default_sub_id, m_vfx_ids[index], use_owner);
}

void TtlVfxUtil::Play(int index, int sub_id, int use_owner) {
    Play(index, m_default_group, sub_id, m_vfx_ids[index], use_owner);
}

void TtlVfxUtil::PlayWithId(int index, int vfx_id, int use_owner) {
    Play(index, m_default_group, m_default_sub_id, vfx_id, use_owner);
}

void TtlVfxUtil::Play(int index, int group, int sub_id, int vfx_id, int use_owner) {
    TtlVfxEntry& entry = m_entries[index];
    m_entries[index].m_group = group;
    m_entries[index].m_sub_id = sub_id;
    m_entries[index].m_vfx_id = vfx_id;
    m_entries[index].m_use_owner = use_owner;

    MobVfxParam param;
    if (use_owner != 0) {
        param.m_owner08 = &entry.m_owner;
    }
    param.m_effectId00 = entry.m_vfx_id;
    Manager::GetInstancePtr()->Play(&param, group, sub_id, 0, -1, -1);
}

void TtlVfxUtil::Update() {
    for (int i = 0; static_cast<size_t>(i) < m_entries.size(); ++i) {
        if (m_entries[i].m_vfx_id >= 0 && m_entries[i].m_use_owner != 0) {
            m_entries[i].m_owner.Update();
        }
    }
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
