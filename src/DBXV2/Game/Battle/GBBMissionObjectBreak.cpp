#include "Game/Battle/GBBMissionObjectBreak.h"
#include "Game/Battle/NeGbbMsCommonCommand.h"
#include "Eva/EmRandom.h"

// Address-named caller declarations only. Original provider signatures/names,
// ownership and cleanup/throw contracts are not recovered from these calls.
void sub_1401a7b90(XG::Game::Battle::GBBMissionObjectBreak* self, unsigned char id);
void sub_1401a3de0(XG::Game::Battle::GBBMissionCommon* self, int arg1, int arg2,
                  unsigned char arg3, unsigned char arg4, unsigned char id,
                  int value, void* context);
void sub_1401a8b70(XG::Game::Battle::GBBMsObjectBreakObject* self, unsigned char arg1,
                  const void* data, unsigned short arg3, int arg4);
void sub_1401a9510(XG::Game::Battle::GBBMsObjectBreakObject* self);
void sub_1401a9540(XG::Game::Battle::GBBMsObjectBreakObject* self);
void sub_1401a96f0(XG::Game::Battle::GBBMsObjectBreakObject* self, int arg);
void sub_1401a9820(XG::Game::Battle::GBBMsObjectBreakObject* self, int arg);
void sub_1401a9680(XG::Game::Battle::GBBMsObjectBreakObject* self, float arg);
void sub_1401a96a0(XG::Game::Battle::GBBMsObjectBreakObject* self, int arg);
void sub_1401a95d0(XG::Game::Battle::GBBMsObjectBreakObject* self);
void sub_1401a9010(XG::Game::Battle::GBBMsObjectBreakObject* self);
void sub_1401a9bb0(XG::Game::Battle::GBBMsObjectBreakObject* self);
void sub_1401a9c20(XG::Game::Battle::GBBMsObjectBreakObject* self, int arg);

namespace XG { namespace Game { namespace Battle {

GBBMissionObjectBreak::GBBMissionObjectBreak(void* context, const ObjectBreakConfig* config)
    : m_data40(nullptr), m_descriptor48(nullptr), m_object50(nullptr) {
    if (config != nullptr && config->m_byte0a == 1) {
        sub_1401a7b90(this, config->m_byte0b);
        int value = -1;
        if (m_data40 != nullptr) value = m_data40->m_word00;
        sub_1401a3de0(this, config->m_byte08, config->m_byte0a, config->m_byte09,
                     0, config->m_byte0b, value, context);
        vf17();
        if (m_data40 != nullptr) {
            m_object50 = XG_NEW GBBMsObjectBreakObject(this);
            const void* data = m_data40->m_block28;
            if (m_descriptor48->m_byte02 == 1) data = m_data40->m_block8c;
            sub_1401a8b70(m_object50, m_data40->m_byte24, data, config->m_word10,
                         m_data40->m_byte02 != 0);
            m_word1c = 1;
        }
    }
}

GBBMissionObjectBreak::GBBMissionObjectBreak(int arg1, unsigned char arg2,
    unsigned char arg3, unsigned char id, void* context)
    : m_data40(nullptr), m_descriptor48(nullptr), m_object50(nullptr) {
    sub_1401a7b90(this, id);
    int value = -1;
    if (m_data40 != nullptr) value = m_data40->m_word00;
    sub_1401a3de0(this, arg1, 1, arg2, arg3, id, value, context);
    vf17();
    if (m_data40 != nullptr) {
        m_object50 = XG_NEW GBBMsObjectBreakObject(this);
        // Existing EmRandom supplies the consumed slot-3 uint caller ABI only.
        // The native embedded +0x30 object's nominal type/ownership is unproved.
        const Eva::EmRandom* selector =
            reinterpret_cast<const Eva::EmRandom*>(m_opaque24 + 0x0c);
        const void* data;
        unsigned short selected;
        if (m_descriptor48->m_byte02 == 1) {
            unsigned int index = selector->GetInt() % m_data40->m_byteec;
            data = m_data40->m_block8c;
            selected = m_data40->m_wordsac[index];
        } else {
            unsigned int index = selector->GetInt() % m_data40->m_byte88;
            data = m_data40->m_block28;
            selected = m_data40->m_words48[index];
        }
        sub_1401a8b70(m_object50, m_data40->m_byte24, data, selected,
                     m_data40->m_byte02 != 0);
        m_word1c = 1;
    }
}

inline GBBMissionObjectBreak::~GBBMissionObjectBreak() {
    if (m_object50 != nullptr) {
        delete m_object50;
        m_object50 = nullptr;
    }
}

void GBBMissionObjectBreak::vf17() {
    if (m_object50 != nullptr) {
        delete m_object50;
        m_object50 = nullptr;
    }
}

bool GBBMissionObjectBreak::vf18(const void* config) {
    const ObjectBreakConfig* view = static_cast<const ObjectBreakConfig*>(config);
    vf17();
    if (m_data40 == nullptr) return false;
    m_object50 = XG_NEW GBBMsObjectBreakObject(this);
    const void* data = m_data40->m_block28;
    if (m_descriptor48->m_byte02 == 1) data = m_data40->m_block8c;
    sub_1401a8b70(m_object50, m_data40->m_byte24, data, view->m_word10,
                 m_data40->m_byte02 != 0);
    m_word1c = 1;
    return true;
}

void GBBMissionObjectBreak::vf14(int, unsigned char command, const GbbMsCommandArgs* args) {
    switch (command) {
    case 1:
        if (m_word1c == 1) {
            m_word1c = 2;
            sub_1401a9bb0(m_object50);
            sub_1401a9c20(m_object50, 8);
        }
        break;
    case 2:
        if (m_word1c == 2) {
            m_word20 = 1;
            m_word1c = 3;
        }
        break;
    case 4:
        if (m_object50 != nullptr) sub_1401a9010(m_object50);
        m_word20 = 2;
        m_word1c = 3;
        break;
    case 5:
        switch (args->m_kind00) {
        case 0: sub_1401a9510(m_object50); break;
        case 1: sub_1401a9540(m_object50); break;
        case 2: sub_1401a96f0(m_object50, args->m_unknown01); break;
        case 3: sub_1401a9820(m_object50, args->m_unknown01); break;
        case 4: sub_1401a9680(m_object50, args->m_unknown0c); break;
        case 5:
            sub_1401a95d0(m_object50);
            if (g_14157f0b0->IsHost())
                XG::Singleton<NeGbbMsCommonCommand>::GetInstancePtr()->Broadcast(this, 2, nullptr);
            break;
        case 6: sub_1401a96a0(m_object50, args->m_unknown08); break;
        }
        break;
    }
}

}}}
