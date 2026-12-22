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

void InformationListenerContainer::vf00(const void* arg) {
    m_slot00.Notify(arg);
}

void InformationListenerContainer::vf01(const void* arg) {
    m_slot01.Notify(arg);
}

void InformationListenerContainer::vf04(const void* arg) {
    m_slot04.Notify(arg);
}

void InformationListenerContainer::vf06(const void* arg) {
    m_slot06.Notify(arg);
}

void InformationListenerContainer::vf07(const void* arg) {
    m_slot07.Notify(arg);
}

void InformationListenerContainer::vf08(const void* arg) {
    m_slot08.Notify(arg);
}

void InformationListenerContainer::vf10(const void* arg) {
    m_slot10.Notify(arg);
}

void InformationListenerContainer::vf11(const void* arg) {
    m_slot11.Notify(arg);
}

void InformationListenerContainer::vf12(const void* arg) {
    m_slot12.Notify(arg);
}

void InformationListenerContainer::vf13(const void* arg) {
    m_slot13.Notify(arg);
}

void InformationListenerContainer::vf14(const void* arg) {
    m_slot14.Notify(arg);
}

void InformationListenerContainer::vf15(const void* arg) {
    m_slot15.Notify(arg);
}

void InformationListenerContainer::vf16(const void* arg) {
    m_slot16.Notify(arg);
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
    m_slot46.NotifyText(arg, text);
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

DuelListenerContainer::DuelListenerContainer() {}

inline DuelListenerContainer::~DuelListenerContainer() {}

void DuelListenerContainer::vf00(const void* arg1, bool arg2, int arg3) {
    m_slot00.Notify(arg1, arg2, arg3);
}

void DuelListenerContainer::vf01(int arg) {
    m_slot01.Notify(arg);
}

void DuelListenerContainer::vf02(const void* arg) {
    m_slot02.Notify(arg);
}

void DuelListenerContainer::vf03(int arg) {
    m_slot03.Notify(arg);
}

void DuelListenerContainer::vf04(const void* arg) {
    m_slot04.Notify(arg);
}

void DuelListenerContainer::vf05(int arg1, int arg2) {
    m_slot05.Notify(arg1, arg2);
}

void DuelListenerContainer::vf06(int arg1, int arg2, unsigned short arg3) {
    m_slot06.Notify(arg1, arg2, arg3);
}

void DuelListenerContainer::vf07(int arg1, int arg2) {
    m_slot07.Notify(arg1, arg2);
}

void DuelListenerContainer::vf08(int arg1, bool arg2, int arg3) {
    m_slot08.Notify(arg1, arg2, arg3);
}

void DuelListenerContainer::vf09(const void* arg1, bool arg2) {
    m_slot09.Notify(arg1, arg2);
}

void DuelListenerContainer::vf10(int arg) {
    m_slot10.Notify(arg);
}

void DuelListenerContainer::vf11(const void* arg) {
    m_slot11.Notify(arg);
}

void DuelListenerContainer::vf12(int arg) {
    m_slot12.Notify(arg);
}

void DuelListenerContainer::vf13(const void* arg) {
    m_slot13.Notify(arg);
}

EventListenerContainer::EventListenerContainer() {}

inline EventListenerContainer::~EventListenerContainer() {}

void EventListenerContainer::vf00(int arg1, const void* arg2) {
    m_slot00.Notify(arg1, arg2);
}

void EventListenerContainer::vf01(int arg) {
    m_slot01.Notify(arg);
}

void EventListenerContainer::vf02() {
    m_slot02.Notify();
}

void EventListenerContainer::vf03() {
    m_slot03.Notify();
}

void EventListenerContainer::vf04(const void* arg) {
    m_slot04.Notify(arg);
}

void EventListenerContainer::vf05(const void* arg) {
    m_slot05.Notify(arg);
}

void EventListenerContainer::vf06(const void* arg) {
    m_slot06.Notify(arg);
}

void EventListenerContainer::vf07(const void* arg) {
    m_slot07.Notify(arg);
}

void EventListenerContainer::vf08(const void* arg) {
    m_slot11.Notify(arg);
}

void EventListenerContainer::vf09(const void* arg) {
    m_slot12.Notify(arg);
}

void EventListenerContainer::vf10(const void* arg) {
    m_slot08.Notify(arg);
}

void EventListenerContainer::vf11(const void* arg1, int arg2) {
    m_slot09.Notify(arg1, arg2);
}

void EventListenerContainer::vf12(unsigned short arg) {
    m_slot10.Notify(arg);
}

GimmickListenerContainer::GimmickListenerContainer() {}

inline GimmickListenerContainer::~GimmickListenerContainer() {}

void GimmickListenerContainer::vf00(const void* arg1, const void* arg2, int arg3) {
    m_slot00.Notify(arg1, arg2, arg3);
}

void GimmickListenerContainer::vf01() {
    m_slot01.Notify();
}

SearchListenerContainer::SearchListenerContainer() {}

inline SearchListenerContainer::~SearchListenerContainer() {}

void SearchListenerContainer::vf00(const void* arg1, int arg2) {
    m_slot00.Notify(arg1, arg2);
}

void SearchListenerContainer::vf01(const void* arg) {
    m_slot01.Notify(arg);
}

void SearchListenerContainer::vf02(const void* arg) {
    m_slot02.Notify(arg);
}

void SearchListenerContainer::vf03(const void* arg) {
    m_slot03.Notify(arg);
}

void SearchListenerContainer::vf04(const void* arg) {
    m_slot04.Notify(arg);
}

void SearchListenerContainer::vf05(const void* arg) {
    m_slot05.Notify(arg);
}

void SearchListenerContainer::vf06(int arg) {
    m_slot06.Notify(arg);
}

void SearchListenerContainer::vf07(int arg) {
    m_slot07.Notify(arg);
}

SynQuestListenerContainer::SynQuestListenerContainer() {}

inline SynQuestListenerContainer::~SynQuestListenerContainer() {}

void SynQuestListenerContainer::vf00(int arg1, int arg2, const void* arg3) {
    m_slot00.Notify(arg1, arg2, arg3);
}

void SynQuestListenerContainer::vf01(int arg1, const void* arg2, const void* arg3) {
    m_slot01.Notify(arg1, arg2, arg3);
}

void SynQuestListenerContainer::vf02(const void* arg) {
    m_slot02.Notify(arg);
}

void SynQuestListenerContainer::vf03(int arg1, const void* arg2) {
    m_slot03.Notify(arg1, arg2);
}

void SynQuestListenerContainer::vf04(int arg1, const void* arg2) {
    m_slot04.Notify(arg1, arg2);
}

void SynQuestListenerContainer::vf05(const void* arg) {
    m_slot05.Notify(arg);
}

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG
