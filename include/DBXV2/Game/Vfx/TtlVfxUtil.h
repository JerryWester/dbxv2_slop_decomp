#pragma once
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Vfx/TtlVfxOwner.h"

namespace XG {
namespace Game {
namespace Vfx {

struct TtlVfxEntry {
    TtlVfxEntry() : m_group(0), m_sub_id(0), m_vfx_id(-1), m_use_owner(0) {}

    int m_group;          // 0x00
    int m_sub_id;         // 0x04
    int m_vfx_id;         // 0x08
    int m_use_owner;      // 0x0c
    TtlVfxOwner m_owner;  // 0x10..0xa0
};

static_assert(sizeof(TtlVfxEntry) == 0xa0, "TtlVfxEntry size");

class TtlVfxUtil {
public:
    TtlVfxUtil();
    virtual ~TtlVfxUtil() { Finalize(); }

    void Stop(int index, int force_id);
    void Finalize();
    TtlVfxOwner* GetOwner(int index);
    Eva::EmVector GetPosition(int index);
    void Init(int count, int group, int sub_id, const int* vfx_ids);
    int IsInitialized() const;
    void SetFlag0C(int index);
    void SetVisible(int index, int visible);
    void SetReverse(int index, int reverse);
    void SetCharaIndex(int index, int chara_index);
    void SetMotionSync(int index, int enable, short start_frame, short max_frame);
    void SetPosition(int index, const Eva::EmVector& pos);
    void SetRotation(int index, float x, float y, float z);
    void SetRotationY(int index, float y);
    void SetScale(int index, float s);
    void SetScale(int index, float x, float y, float z);
    void SetScaleSafe(int index, float s);
    void Play(int index, int use_owner);
    void Play(int index, int sub_id, int use_owner);
    void PlayWithId(int index, int vfx_id, int use_owner);
    void Play(int index, int group, int sub_id, int vfx_id, int use_owner);
    void Update();

    int m_default_group;               // 0x10
    int m_default_sub_id;              // 0x14
    std::vector<TtlVfxEntry> m_entries; // 0x18..0x30
    std::vector<int> m_vfx_ids;        // 0x30..0x48
    Eva::EmVector m_vec50;             // 0x50..0x60
};

static_assert(sizeof(TtlVfxUtil) == 0x60, "TtlVfxUtil size");

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
