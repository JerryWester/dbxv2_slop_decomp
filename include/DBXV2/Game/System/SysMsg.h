#pragma once
#include "ao/SysMsg.h"
#include "Game/Menu/CmnDialog.h"
#include <string>

namespace XG {
namespace Game {
namespace System {

class SysMsg : public ao::ISysMsgExternal {
public:
    static void Create();
    static void Destroy();
    static SysMsg* GetInstance();

    SysMsg();
    virtual ~SysMsg();

    virtual void Open(const wchar_t* text, unsigned int type);
    virtual void Close();
    virtual int IsClosed() const { return m_is_closed; }
    virtual int GetResult() const { return m_result; }

    void Update();

private:
    std::wstring m_text;           // +0x08
    unsigned int m_type;           // +0x28
    int m_result;                  // +0x2c
    int m_is_closed;               // +0x30
    Menu::CmnDialog* m_dialog;     // +0x38

    static SysMsg* s_instance;
};

}  // namespace System
}  // namespace Game
}  // namespace XG
