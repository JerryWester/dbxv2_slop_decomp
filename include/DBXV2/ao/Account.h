#pragma once

namespace XG {
namespace ao {

class Account {
public:
    virtual ~Account() {}

    virtual void Initialize() = 0;          // [1] +0x08
    virtual void vf02() = 0;                // [2] +0x10
    virtual void vf03() = 0;                // [3] +0x18
    virtual void ClearUser() = 0;           // [4] +0x20
    virtual void SetUserId(int id) = 0;     // [5] +0x28
    virtual int vf06() = 0;                 // [6] +0x30
    virtual int GetUserId() const = 0;      // [7] +0x38
    virtual int vf08() = 0;                 // [8] +0x40
    virtual int IsSignedIn() const = 0;     // [9] +0x48
    virtual int vf10() const = 0;           // [10] +0x50
    virtual void ClearPad() = 0;            // [11] +0x58
    virtual void SetPadIndex(int idx) = 0;  // [12] +0x60
    virtual int GetActivePadIndex() const = 0;  // [13] +0x68
    virtual void ResetPad() = 0;            // [14] +0x70
    virtual int vf15() = 0;                 // [15] +0x78
    virtual int IsFlag14() const = 0;       // [16] +0x80
    virtual int GetUserId2() const = 0;     // [17] +0x88
    virtual int GetPadIndex() const = 0;    // [18] +0x90
    virtual int IsOnline() const;           // [19] +0x98
    virtual int vf20() { return 0; }        // [20] +0xa0
    virtual void vf21() {}                  // [21] +0xa8

    static void Create();
    static void Destroy();
    static Account* GetInstance();
    static int IsValid();

private:
    static Account* s_instance;
};

class CAccount : public Account {
public:
    CAccount();
    virtual ~CAccount() {}

    virtual void Initialize();
    virtual void vf02() {}
    virtual void vf03() {}
    virtual void ClearUser();
    virtual void SetUserId(int id);
    virtual int vf06() { return 1; }
    virtual int GetUserId() const;
    virtual int vf08() { return 1; }
    virtual int IsSignedIn() const;
    virtual int vf10() const { return 1; }
    virtual void ClearPad();
    virtual void SetPadIndex(int idx);
    virtual int GetActivePadIndex() const;
    virtual void ResetPad();
    virtual int vf15() { return 1; }
    virtual int IsFlag14() const;
    virtual int GetUserId2() const { return m_user_id; }
    virtual int GetPadIndex() const;
    virtual int IsOnline() const { return 1; }
    virtual int vf22() { return 0; }

private:
    int m_user_id;     // +0x08
    int m_pad_index;   // +0x0c
    int m_active_pad;  // +0x10
    int m_flag14;      // +0x14
};

}  // namespace ao
}  // namespace XG
