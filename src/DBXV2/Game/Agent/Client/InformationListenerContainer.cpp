#include "Game/Agent/Client/InformationListenerContainer.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Agent {
namespace Client {

InformationListenerContainer::InformationListenerContainer() {}

InformationListenerContainer::~InformationListenerContainer() {}

void InformationListenerContainer::vf09(const std::string& text) {
    std::string copy;
    copy = text;
    m_slot09.Notify(&text);
}

void InformationListenerContainer::vf17(const void* arg) {
    m_slot17.Notify(arg);
}

void InformationListenerContainer::vf18(const void* arg) {
    m_slot18.Notify(arg);
}

void InformationListenerContainer::vf19(const void* arg) {
    m_slot19.Notify(arg);
}

void InformationListenerContainer::vf20(const void* arg) {
    m_slot20.Notify(arg);
}

void InformationListenerContainer::vf21(const void* arg) {
    m_slot21.Notify(arg);
}

void InformationListenerContainer::vf22(const void* arg) {
    m_slot22.Notify(arg);
}

void InformationListenerContainer::vf23(const void* arg) {
    m_slot23.Notify(arg);
}

void InformationListenerContainer::vf24(const void* arg) {
    m_slot24.Notify(arg);
}

void InformationListenerContainer::vf25(const void* arg) {
    m_slot25.Notify(arg);
}

void InformationListenerContainer::vf26(const void* arg) {
    m_slot26.Notify(arg);
}

void InformationListenerContainer::vf27(const void* arg) {
    m_slot27.Notify(arg);
}

void InformationListenerContainer::vf28(const void* arg) {
    m_slot28.Notify(arg);
}

void InformationListenerContainer::vf29(const void* arg) {
    m_slot29.Notify(arg);
}

void InformationListenerContainer::vf30(const void* arg) {
    m_slot30.Notify(arg);
}

void InformationListenerContainer::vf31(const void* arg) {
    m_slot31.Notify(arg);
}

void InformationListenerContainer::vf32(const void* arg) {
    m_slot32.Notify(arg);
}

void InformationListenerContainer::vf33(const void* arg) {
    m_slot33.Notify(arg);
}

void InformationListenerContainer::vf34(const void* arg) {
    m_slot34.Notify(arg);
}

void InformationListenerContainer::vf35(const void* arg) {
    m_slot35.Notify(arg);
}

void InformationListenerContainer::vf36(const void* arg) {
    m_slot36.Notify(arg);
}

void InformationListenerContainer::vf37(const void* arg) {
    m_slot37.Notify(arg);
}

void InformationListenerContainer::vf38(const void* arg) {
    m_slot38.Notify(arg);
}

void InformationListenerContainer::vf39(const void* arg) {
    m_slot39.Notify(arg);
}

void InformationListenerContainer::vf40(const void* arg) {
    m_slot40.Notify(arg);
}

void InformationListenerContainer::vf41(const void* arg) {
    m_slot41.Notify(arg);
}

void InformationListenerContainer::vf42(const void* arg) {
    m_slot42.Notify(arg);
}

void InformationListenerContainer::vf43(const void* arg) {
    m_slot43.Notify(arg);
}

void InformationListenerContainer::vf44(const void* arg) {
    m_slot44.Notify(arg);
}

void InformationListenerContainer::vf45(const void* arg) {
    m_slot45.Notify(arg);
}

void InformationListenerContainer::vf46(const void* arg, const std::string& text) {
    std::string copy(text);
    m_slot46.Notify(arg, &copy);
}

void InformationListenerContainer::vf47(const void* arg) {
    m_slot47.Notify(arg);
}

void InformationListenerContainer::vf48(const void* arg) {
    m_slot48.Notify(arg);
}

void InformationListenerContainer::vf49(const void* arg) {
    m_slot49.Notify(arg);
}

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG
