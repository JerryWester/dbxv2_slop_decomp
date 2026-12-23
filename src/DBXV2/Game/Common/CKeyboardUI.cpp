#include "XG/Heap.h"
#include "Game/Common/CKeyboardUI.h"
#include "Game/Common/Textfield/InputTextField.h"
#include <cstring>
#include <cwchar>

namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);  // 0x1400bcc50
}

namespace XG { namespace Game { namespace Common {

int sub_1402aaf50(wchar_t* dst, int count, const char* src, int size);  // UTF-8 to wide

namespace {
template <class T>
inline T* AllocBuffer(std::size_t count) {
    return static_cast<T*>(HeapAlloc(nullptr, -1, nullptr, sizeof(T) * count, 16));
}
}  // namespace

KeyboardUI* KeyboardUI::s_instance;

void KeyboardUI::Create() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = XG_NEW CKeyboardUI();
}

void KeyboardUI::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

KeyboardUI* KeyboardUI::GetInstance() {
    if (s_instance == nullptr) {
        Create();
    }
    return s_instance;
}

void CKeyboardUI::Open(const wchar_t* title, const char* text, unsigned int max_length) {
    wchar_t* wide = nullptr;
    if (text != nullptr) {
        const int length = static_cast<int>(std::strlen(text));
        wide = AllocBuffer<wchar_t>(length + 1);
        sub_1402aaf50(wide, length + 1, text, 0);
    }
    Open(title, wide, max_length);
    if (wide != nullptr) HeapFree(wide);
}

void CKeyboardUI::Open(const wchar_t* title, const wchar_t* text, unsigned int max_length) {
    Clear();
    m_is_open94 = 1;
    m_result90 = 0;
    if (title != nullptr) {
        const int length = static_cast<int>(std::wcslen(title));
        m_title68 = AllocBuffer<wchar_t>(length + 1);
        std::memcpy(m_title68, title, sizeof(wchar_t) * length);
        m_title68[length] = 0;
    }
    if (text != nullptr) {
        const unsigned int length = static_cast<unsigned int>(std::wcslen(text));
        unsigned int size = length;
        if (size < max_length) size = max_length;
        m_text70 = AllocBuffer<wchar_t>(size + 1);
        std::memcpy(m_text70, text, sizeof(wchar_t) * length);
        m_text70[length] = 0;
    } else {
        m_text70 = AllocBuffer<wchar_t>(max_length + 1);
        m_text70[0] = 0;
    }
    m_max_length78 = max_length;
    m_unknown7c = 0;
    m_input80 = AllocBuffer<char>(max_length + 1);
    std::memset(m_input80, 0, max_length + 1);
    m_wide_input88 = AllocBuffer<wchar_t>(max_length + 1);
    std::memset(m_wide_input88, 0, sizeof(wchar_t) * (max_length + 1));
    SetProc(&CKeyboardUI::sub_1402ecfc0);
}

int CKeyboardUI::IsClosed() {
    return m_is_open94 == 0;
}

int CKeyboardUI::HasNoText() {
    return m_wide_input88 == nullptr;
}

int CKeyboardUI::GetResult() {
    return m_result90;
}

std::string CKeyboardUI::GetText() {
    return m_input80 != nullptr ? m_input80 : "";
}

std::wstring CKeyboardUI::GetWideText() {
    return m_wide_input88;
}

void CKeyboardUI::Close() {
    Clear();
}

void CKeyboardUI::Clear() {
    if (m_field98 != nullptr) {
        delete m_field98;
        m_field98 = nullptr;
    }
    if (m_title68 != nullptr) {
        HeapFree(m_title68);
        m_title68 = nullptr;
    }
    if (m_text70 != nullptr) {
        HeapFree(m_text70);
        m_text70 = nullptr;
    }
    m_max_length78 = 0;
    m_unknown7c = 0;
    if (m_input80 != nullptr) {
        HeapFree(m_input80);
        m_input80 = nullptr;
    }
    if (m_wide_input88 != nullptr) {
        HeapFree(m_wide_input88);
        m_wide_input88 = nullptr;
    }
    m_is_open94 = 0;
}

}}}  // namespace XG::Game::Common
