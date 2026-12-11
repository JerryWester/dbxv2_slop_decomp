#pragma once
#include "Game/Menu/CmnDialog.h"
#include <list>

namespace XG {
namespace ao {

class SysMsgData {
public:
    int GetStatus();
    unsigned int GetCount() const;
    const char* GetEntry(unsigned int index, int lang);
    const char* ResolveText(const char* text, int lang);
};

class ISysMsgExternal {
public:
    virtual ~ISysMsgExternal() {}
    virtual void Open(const wchar_t* text, unsigned int type) = 0;
    virtual void Close() = 0;
    virtual int IsClosed() const = 0;
    virtual int GetResult() const = 0;
};

class SysMsgCallback {
public:
    virtual ~SysMsgCallback() {}
    virtual void vf01() = 0;
    virtual void OnClose() = 0;  // [2] +0x10
};

class SysMsgListener {
public:
    virtual ~SysMsgListener() {}
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void OnDetach() = 0;  // [5] +0x28
};

class SysMsg {
public:
    virtual ~SysMsg() {}

    virtual void SetMsgData(SysMsgData* data) = 0;                                       // [1] +0x08
    virtual SysMsgData* GetMsgData() const = 0;                                          // [2] +0x10
    virtual void ShowText(const char* text, unsigned int type) = 0;                      // [3] +0x18
    virtual void ShowFromData(SysMsgData* data, unsigned int id, unsigned int type) = 0; // [4] +0x20
    virtual void ShowById(unsigned int id, unsigned int type) = 0;                       // [5] +0x28
    virtual void vf06() = 0;                                                             // [6] +0x30
    virtual void ShowPreset(int id) = 0;                                                 // [7] +0x38
    virtual void vf08() = 0;                                                             // [8] +0x40
    virtual void Close() = 0;                                                            // [9] +0x48
    virtual int IsClosed() const = 0;                                                    // [10] +0x50
    virtual int GetResult() const = 0;                                                   // [11] +0x58
    virtual int IsShowing() const = 0;                                                   // [12] +0x60
    virtual void Update() = 0;                                                           // [13] +0x68
    virtual const char* GetMessage(unsigned int index) const = 0;                        // [14] +0x70
    virtual void SetCallback(SysMsgCallback* cb) = 0;                                    // [15] +0x78

    static void Create();
    static void Destroy();
    static SysMsg* GetInstance();
    static int IsValid();

private:
    static SysMsg* s_instance;
};

class CSysMsgListenerList {
public:
    std::list<SysMsgListener*> m_list;  // +0x00
    int m_flag;                         // +0x10

    CSysMsgListenerList() : m_flag(1) {}
    ~CSysMsgListenerList();
};

class CSysMsg : public SysMsg, public CSysMsgListenerList {
public:
    CSysMsg();
    virtual ~CSysMsg();

    virtual void SetMsgData(SysMsgData* data);
    virtual SysMsgData* GetMsgData() const { return m_msg_data; }
    virtual void ShowText(const char* text, unsigned int type);
    virtual void ShowFromData(SysMsgData* data, unsigned int id, unsigned int type);
    virtual void ShowById(unsigned int id, unsigned int type);
    virtual void vf06() {}
    virtual void ShowPreset(int id);
    virtual void vf08() {}
    virtual void Close();
    virtual int IsClosed() const;
    virtual int GetResult() const;
    virtual int IsShowing() const;
    virtual void Update();
    virtual const char* GetMessage(unsigned int index) const;
    virtual void SetCallback(SysMsgCallback* cb);

private:
    SysMsgData* m_msg_data;           // +0x20
    int m_result;                     // +0x28
    int m_unk2c;                      // +0x2c
    SysMsgCallback* m_callback;       // +0x30
    int m_is_open;                    // +0x38
    unsigned int m_type;              // +0x3c
    Game::Menu::CmnDialog* m_dialog;  // +0x40
    int m_dialog_opened;              // +0x48
    const char* m_text;               // +0x50
};

}  // namespace ao
}  // namespace XG
