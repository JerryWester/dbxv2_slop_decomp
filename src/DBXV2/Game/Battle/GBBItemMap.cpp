#include "Game/Battle/GBBItemMap.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Quest/Cast/CastViews.h"
#include "XG/Heap.h"
#include <cstring>

namespace XG { namespace Game { namespace Battle {

// Only the consumed deleting-destructor slot is known. This declaration does
// not identify the resource's nominal class, layout, other slots or ownership
// origin; no instance or implementation of this view is created here.
class GBBItemMapOwnedResource {
public:
    virtual ~GBBItemMapOwnedResource();
};

// Caller-only service boundaries. Full provider signatures and behavior remain
// unrecovered. The int-handle release is also consumed by QSTResourceManager.
void sub_140348520(int handle, int value);
void sub_140344520(void* resource, void* world, int a, int b, int c, int d);
void sub_140348b10(void* resource, int value);
void sub_14034aac0(void* resource, float value, int enabled);
void sub_14034a6b0(void* resource, float value, int a, int b);
void sub_14034aab0(void* resource, float value);

GBBItemMap::GBBItemMap()
    : m_word08(-1), m_file10(nullptr), m_resource18(nullptr),
      m_owned20(nullptr), m_word28(-1) {}

GBBItemMap::~GBBItemMap() {
    vf03();
    if (m_file10 != nullptr) {
        Common::ReleaseFile(m_file10);
        m_file10 = nullptr;
    }
    m_word08 = -1;
}

void GBBItemMap::vf01() {
    vf03();
    if (m_file10 != nullptr) {
        Common::ReleaseFile(m_file10);
        m_file10 = nullptr;
    }
    m_word08 = -1;
}

void GBBItemMap::vf02() {
    if (m_resource18 != nullptr && Quest::Cast::g_1415827e8 != nullptr) {
        void* world = nullptr;
        if (static_cast<int>(Quest::Cast::g_141587a58.size()) > 0) {
            Quest::Cast::CastStage* stage = Quest::Cast::g_141587a58[0];
            if (stage != nullptr) {
                // Shared stage view exposes this still-opaque region publicly.
                // Read only the caller-observed pointer, without a new layout.
                std::memcpy(&world, stage->m_unknown000 + 0x70, sizeof(world));
            }
        }
        sub_140344520(m_resource18, world, 0, 0, 0, 0);
    }
}

void GBBItemMap::vf03() {
    if (m_resource18 != nullptr) {
        int handle;
        std::memcpy(&handle, static_cast<const unsigned char*>(m_resource18) + 0x18,
                    sizeof(handle));
        sub_140348520(handle, 0);
        m_resource18 = nullptr;
    }
    if (m_owned20 != nullptr) {
        delete m_owned20;
        m_owned20 = nullptr;
    }
}

void GBBItemMap::vf04(float value) {
    if (m_resource18 != nullptr) {
        sub_140348b10(m_resource18, 0);
        sub_14034aac0(m_resource18, value, 1);
        sub_14034a6b0(m_resource18, value, 1, 1);
        sub_14034aab0(m_resource18, value);
    }
}

}}}
