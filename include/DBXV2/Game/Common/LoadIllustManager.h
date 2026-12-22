#pragma once
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {

// The illustrations picked for the loading screens (vtable 0x140fdbac8).
// GUESS: all names besides the class.
class LoadIllustManager : public Singleton<LoadIllustManager> {
public:
    enum { CHOICE_NUM = 5, ILLUST_NUM = 0x800 };

    // -1: no illustration.
    struct Choices {
        int ids[CHOICE_NUM];
    };

    LoadIllustManager();
    virtual ~LoadIllustManager();

    void Clear();
    static int GetIllustNum();
    void GetChoices(Choices& out) const;
    void SetChoices(const Choices& choices);
    // The ranges of the ids; what they stand for is unknown.
    static int IsRange900(int id);   // 900 to 1199
    static int IsRange1200(int id);  // 1200 to 1299
    static int IsRange1300(int id);  // 1300 to 2048

private:
    Choices m_choices;  // +0x08
};
static_assert(sizeof(LoadIllustManager) == 0x20, "allocation size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
