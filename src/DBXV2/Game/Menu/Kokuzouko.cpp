#include "Game/Menu/Kokuzouko.h"


extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long milliseconds);

namespace std {
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG {
namespace Game {
namespace Menu {

int sub_14066d590(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066d850(OggyBase* self, int value);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, int value);
int sub_1402baa00(int arg);
unsigned int sub_140619700();
int sub_140858470(unsigned short table, unsigned short id, int which);
int sub_140859850(unsigned short table, unsigned short id, int which);
void sub_14085b750(unsigned char value);
extern int g_14158c198;  // dat_14158c198

Kokuzouko::Kokuzouko(int mode, int arg2, int value, int arg4, int arg5)
    : OggyBaseSe(2, 0x4c),
      m_mode1f0(mode),
      m_value1f4(value),
      m_unk1f8(arg4),
      m_unk1fc(arg2),
      m_unk200(arg5),
      m_proc208(nullptr),
      m_sub260(nullptr),
      m_char_files(1),
      m_unk518(arg4),
      m_obj560(nullptr),
      m_obj568(nullptr),
      m_dialog570(nullptr),
      m_unk578(0),
      m_obj580(nullptr),
      m_zeny_select588(nullptr),
      m_unk590(-1),
      m_zeny_window598(nullptr),
      m_obj5a0(nullptr),
      m_unk5a8(nullptr),
      m_unk5b0(nullptr),
      m_unk5b8(5) {
    m_vec218.clear();
    m_vec230.clear();
    m_vec248.clear();
    m_values508[0] = 0;
    m_values508[1] = 0;
    m_values508[2] = 0;
    m_values508[3] = 0;
    m_values508[mode] = value;
    Func54C150();
    vf03();
    m_sub260 = XG_NEW KokuzoukoSub260(0x20, 4, 1.0f, 0);
    if (sub_140619700()) {
        KokuzoukoGetService()->vf08();
    }
    m_proc208 = &Kokuzouko::Proc54FE10;
}

Kokuzouko::~Kokuzouko() {
    vf03();
    Func66DBD0();
    Func2C7810();

    if (m_sub260 != nullptr) { delete m_sub260; m_sub260 = nullptr; }
    if (m_obj568 != nullptr) { delete m_obj568; m_obj568 = nullptr; }
    if (m_obj560 != nullptr) { delete m_obj560; m_obj560 = nullptr; }
    if (m_dialog570 != nullptr) { delete m_dialog570; m_dialog570 = nullptr; }
    if (m_obj580 != nullptr) { delete m_obj580; m_obj580 = nullptr; }
    if (m_zeny_select588 != nullptr) { delete m_zeny_select588; m_zeny_select588 = nullptr; }
    if (m_zeny_window598 != nullptr) { delete m_zeny_window598; m_zeny_window598 = nullptr; }
    if (m_obj5a0 != nullptr) { delete m_obj5a0; m_obj5a0 = nullptr; }

    KokuzoukoGetSys()->vf04(1);

    std::vector<int> tmp_int;
    m_vec218.swap(tmp_int);
    m_vec230.swap(tmp_int);

    std::vector<KokuzoukoElem90> tmp_90;
    m_vec248.swap(tmp_90);

    Battle::ReleaseCharacterFiles(&m_char_files);
}

void Kokuzouko::vf15(const OggyEventPrefix*) {
    sub_14066d830(this, 4, 0);
    if (m_mode1f0 == 0 || m_mode1f0 == 3) {
        sub_14066d830(this, 2, 1);
        sub_14066d850(this, 0);
    }
}

void Kokuzouko::vf14(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4 && sub_14066d590(this) == 0) {
        int value = static_cast<int>(event->first_number);
        if (m_mode1f0 == 3 && value < 0) value = 0;
        m_value1f4 = value;
        m_values508[m_mode1f0] = value;
        g_14158c198 = (sub_1402baa00(0) && m_mode1f0 == 1) ? 1 : 0;
        sub_14066d830(this, 4, 1);
    }
}

void Kokuzouko::vf17(const OggyEventPrefix* event) {
    if (sub_14066d590(this) == 0 && event->value_count >= 1) {
        const auto* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
        int command = static_cast<int>(numbers->first.first_number);
        int arg = static_cast<int>(numbers->second_number);
        switch (command) {
        case 0:
            m_value1f4 = arg;
            break;
        case 1:
            m_unk1f8 = arg;
            Func54D0C0(m_mode1f0, arg);
            break;
        case 2: {
            int page;
            if (m_mode1f0 == 0) {
                page = 1;
                m_unk518 = m_unk1f8;
                m_unk1f8 = 0;
                m_values508[1] = 0;
            } else {
                page = 0;
                m_unk1f8 = m_unk518;
                m_values508[1] = 0;
                m_values508[2] = 0;
            }
            int index = m_value1f4;
            int id;
            if (index < 0) {
                id = m_vec230[0];
            } else {
                switch (m_mode1f0) {
                case 0:
                    id = m_vec230[index];
                    break;
                case 1:
                    id = m_vec218[index];
                    break;
                case 2:
                    id = m_vec248[index].m_id;
                    break;
                default:
                    id = m_vec230[index];
                    break;
                }
            }
            m_value1f4 = m_values508[page];
            Func54F2B0(page, m_unk1f8, id);
            Func54D0C0(page, m_unk1f8);
            break;
        }
        case 3: {
            int page = (m_mode1f0 == 1) + 1;
            m_value1f4 = m_values508[page];
            Func54F2B0(page, 0, m_unk1fc);
            switch (page) {
            case 0:
                Func54D100(0);
                break;
            case 1:
                Func54D9B0(0);
                break;
            case 2:
                Func54D360(0);
                break;
            case 3:
                Func54D660(0);
                break;
            }
            break;
        }
        case 4: {
            if (m_dialog570 != nullptr) {
                delete m_dialog570;
                m_dialog570 = nullptr;
            }
            m_dialog570 = XG_NEW CmnDialog();
            if (m_dialog570 != nullptr) {
                const wchar_t* found = sub_14066d170(this, L"data_downloading", 0, 0);
                m_dialog570->Open(1, found != nullptr ? found : L"data_downloading", 0, nullptr, nullptr, 0, -1, -1);
            }
            break;
        }
        case 5:
            sub_14085b750(static_cast<unsigned char>(arg));
            break;
        case 6:
            Func54C660(0);
            break;
        case 7:
            if (static_cast<size_t>(m_value1f4) < m_vec218.size()) {
                int id = m_vec218[m_value1f4];
                int first = sub_140859850(0, id, 0);
                int second = sub_140859850(0, id, 1);
                if (first == 0 && second == 0) {
                    Func54C660(2);
                } else if (sub_140619700()) {
                    if (m_zeny_select588 != nullptr) {
                        delete m_zeny_select588;
                        m_zeny_select588 = nullptr;
                    }
                    int item = m_vec218[m_value1f4];
                    ZenySelectRange buy;
                    buy.kind = 1;
                    buy.low = sub_140858470(0, item, 0);
                    buy.high = sub_140859850(0, item, 0);
                    ZenySelectRange sell;
                    sell.kind = 2;
                    sell.low = sub_140858470(0, item, 1);
                    sell.high = sub_140859850(0, item, 1);
                    m_zeny_select588 = XG_NEW ZenySelect(4, &buy, &sell);
                    if (m_zeny_window598 != nullptr) {
                        delete m_zeny_window598;
                        m_zeny_window598 = nullptr;
                    }
                    m_zeny_window598 = XG_NEW CSZenyWindow(1, 1, 2);
                } else {
                    Func54C660(1);
                }
            } else {
                sub_1402c82a0(this, 0x4b, 0);
            }
            break;
        }
    }
}

void Kokuzouko::vf11(Eva::EmDrawContext* ctx) {
    OggyBase::vf11(ctx);
    if (m_dialog570 != nullptr) m_dialog570->vf11(ctx);
    if (m_obj580 != nullptr) m_obj580->vf11(ctx);
    if (m_zeny_select588 != nullptr) m_zeny_select588->vf11(ctx);
    if (m_zeny_window598 != nullptr) m_zeny_window598->vf11(ctx);
    if (m_obj5a0 != nullptr) m_obj5a0->vf11(ctx);
}

void Kokuzouko::vf03() {
    for (int i = 0; i < 7; ++i) {
        m_arr2a8[i].clear();
        m_arr388[i].clear();
    }
    m_str520.clear();
    m_str288.clear();
    m_str540.clear();
}

void Kokuzouko::vf09(float elapsed) {
    Sleep(5);
    Proc proc = m_proc208;
    if (proc != nullptr) (this->*proc)();
    Func54FBD0(elapsed);
    if (m_obj5a0 != nullptr) m_obj5a0->vf09(elapsed);
    OggyBase::vf09(elapsed);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
