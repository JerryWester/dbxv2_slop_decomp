#include "Game/Lobby/CLobbyBgObjManager.h"

#include "Game/Vfx/Manager.h"

namespace XG {
namespace Game {

// Methods of the effect manager for one owner; the names carry the address.
void sub_1409641b0(Vfx::Manager* manager, Vfx::IVfxOwner* owner);  // 0x1409641b0
void sub_140964f70(Vfx::Manager* manager, Vfx::IVfxOwner* owner);  // 0x140964f70

namespace Lobby {

CLobbyBgObjManager::CLobbyBgObjManager() {}

int CLobbyBgObjManager::Add(const LobbyBGObjectEntry* entry) {
    CLobbyBGObject* object = XG_NEW CLobbyBGObject();
    int id = m_objects.Add(object);
    if (id != -1) {
        object->sub_140385160(entry->m_param28.m_id);
        object->sub_14017ab80(entry->m_unk00);
        object->Start(&entry->m_param28, entry->m_name30);
        return id;
    }
    delete object;
    return -1;
}

int CLobbyBgObjManager::Find(const LobbyBGObjectEntry* entry) {
    int result = -1;
    unsigned int count = m_objects.GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        int id = m_objects.GetId(i);
        CLobbyBGObject* object = m_objects.Get(id);
        if (object->IsName(entry->m_name30) && entry->m_param28.m_id == *object->GetMapId()) {
            result = id;
            break;
        }
    }
    return result;
}

void CLobbyBgObjManager::sub_1404851e0() {
    Vfx::Manager* manager = Vfx::Manager::GetInstancePtr();
    for (unsigned int i = 0; i < m_objects.GetCount(); ++i) {
        CLobbyBGObject* object = m_objects.Get(m_objects.GetId(i));
        if (object != nullptr && object->GetVfxOwner() != nullptr) {
            sub_1409641b0(manager, object->GetVfxOwner());
        }
    }
}

void CLobbyBgObjManager::Initialize(unsigned int capacity) {
    m_objects.Initialize(capacity);
}

void CLobbyBgObjManager::Remove(unsigned int id) {
    CLobbyBGObject* object = m_objects.Get(id);
    m_objects.Remove(id);
    delete object;
}

void CLobbyBgObjManager::Show() {
    for (unsigned int i = 0; i < m_objects.GetCount(); ++i) {
        CLobbyBGObject* object = m_objects.Get(m_objects.GetId(i));
        if (object->sub_1400431e0() != 2) {
            object->Show();
        }
    }
}

void CLobbyBgObjManager::sub_140485490() {
    Vfx::Manager* manager = Vfx::Manager::GetInstancePtr();
    for (unsigned int i = 0; i < m_objects.GetCount(); ++i) {
        CLobbyBGObject* object = m_objects.Get(m_objects.GetId(i));
        if (object != nullptr && object->GetVfxOwner() != nullptr) {
            sub_140964f70(manager, object->GetVfxOwner());
        }
    }
}

void CLobbyBgObjManager::Hide() {
    for (unsigned int i = 0; i < m_objects.GetCount(); ++i) {
        CLobbyBGObject* object = m_objects.Get(m_objects.GetId(i));
        if (object->sub_1400431e0() != 2) {
            object->Hide();
        }
    }
}

void CLobbyBgObjManager::RemoveFinished() {
    for (unsigned int i = 0; i < m_objects.GetCount();) {
        int id = m_objects.GetId(i);
        CLobbyBGObject* object = m_objects.Get(id);
        if (object->sub_1400431e0() == 2 && object->vf08() != 0) {
            Remove(id);
        } else {
            ++i;
        }
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
