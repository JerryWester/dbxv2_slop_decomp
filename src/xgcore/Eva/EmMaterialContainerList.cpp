#include "Eva/EmMaterialContainerList.h"

namespace XG {
namespace Eva {

EmMaterialContainerList::Internal* EmMaterialContainerList::GetInternal() const { return m_internal; }

unsigned int EmMaterialContainerList::GetNum() { return m_table.m_count; }

EmMaterialContainerList* EmMaterialContainerList::GetInstance() { return m_pInstance; }

void EmMaterialContainerList::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

unsigned int EmMaterialContainerList::AddMaterialContainer(EmMaterialContainer* container) {
    unsigned int handle = m_table.Add();
    EmMaterialContainerData* data = GetMaterial(handle);
    data->container = container;
    data->handle = handle;
    return handle;
}

void EmMaterialContainerList::Remove(unsigned int handle) { m_table.Remove(handle); }

EmMaterialContainerData* EmMaterialContainerList::GetMaterial(unsigned int handle) {
    return &m_table.Find(handle)->data;
}

EmMaterialContainerData* EmMaterialContainerList::GetFirst() {
    if (m_table.m_count == 0) {
        m_table.m_iterator = nullptr;
        return nullptr;
    }
    m_table.m_iterator = m_table.m_head;
    return &m_table.m_head->data;
}

EmMaterialContainerData* EmMaterialContainerList::GetNext() {
    if (!m_table.m_iterator) return nullptr;
    m_table.m_iterator = m_table.m_iterator->next;
    if (!m_table.m_iterator) return nullptr;
    return &m_table.m_iterator->data;
}

}  // namespace Eva
}  // namespace XG
