#include "XG/Heap.h"
#include "Game/Menu/LicenseList.h"
#include "Game/Common/FileSystemAccess.h"

int sub_1402b9920();  // current text language
int sub_1402b9ad0();  // meaning open; MenuOption uses it as an index of its menus

namespace XG { namespace Game { namespace Menu {

// Caller's view of the window with a legal text. RTTI names Single<Eula> and
// Job::Helper as the parents. GUESS: method names.
class Eula : public Common::Procedure::Single<Eula> {
public:
    Eula(int kind, int language, int p3, int p4, int p5);  // 0x14050db10
    ~Eula() override;
    void sub_14050eba0();  // GUESS: updates the window
    int IsFinished();      // folded: 0x14034ec90

private:
    unsigned char m_unknown48[0x1f8];
};
static_assert(sizeof(Eula) == 0x240, "allocation size");

inline LicenseList::~LicenseList() {
    if (m_window50) {
        delete m_window50;
        m_window50 = nullptr;
    }
    if (m_file48) {
        Common::ReleaseFile(m_file48);
        m_file48 = nullptr;
    }
}

LicenseList::LicenseList() : m_file48(nullptr), m_window50(nullptr), m_isFinished58(0) {
    SetState(&LicenseList::StateOpen);
}

void LicenseList::StateShow() {
    m_window50->sub_14050eba0();
    if (m_window50->IsFinished()) {
        if (m_window50) {
            delete m_window50;
            m_window50 = nullptr;
        }
        if (m_file48) {
            Common::ReleaseFile(m_file48);
            m_file48 = nullptr;
        }
        m_isFinished58 = 1;
        SetState(nullptr);
    }
}

void LicenseList::StateOpen() {
    enum { TEXT_LICENSES = 4 };  // GUESS
    const int language = sub_1402b9ad0() || sub_1402b9920();
    m_window50 = XG_NEW Eula(TEXT_LICENSES, language, 1, 0, 1);
    SetState(&LicenseList::StateShow);
}
} } }
