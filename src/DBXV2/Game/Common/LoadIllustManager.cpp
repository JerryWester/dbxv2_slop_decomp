#include "Game/Common/LoadIllustManager.h"
#include <cstring>
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

LoadIllustManager::LoadIllustManager() {
    Clear();
}

LoadIllustManager::~LoadIllustManager() {
    Clear();
}

void LoadIllustManager::Clear() {
    std::memset(&m_choices, -1, sizeof(m_choices));
}

int LoadIllustManager::GetIllustNum() {
    return ILLUST_NUM;
}

void LoadIllustManager::GetChoices(Choices& out) const {
    out = m_choices;
}

void LoadIllustManager::SetChoices(const Choices& choices) {
    m_choices = choices;
}

int LoadIllustManager::IsRange1200(int id) {
    return id >= 1200 && id < 1300;
}

int LoadIllustManager::IsRange900(int id) {
    return id >= 900 && id < 1200;
}

int LoadIllustManager::IsRange1300(int id) {
    return id >= 1300 && id <= 2048;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
