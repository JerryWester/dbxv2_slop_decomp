#pragma once
#include "ao/CProcBase.h"
#include "ao/CThreadBase.h"

namespace XG {
namespace ao {

class Storage {
public:
    virtual ~Storage() {}

    virtual void Initialize() = 0;                                                                 // [1] +0x08
    virtual void Finalize() = 0;                                                                   // [2] +0x10
    virtual void Update() = 0;                                                                     // [3] +0x18
    virtual void SetBaseName(const char* name) = 0;                                                // [4] +0x20
    virtual int HasError() const = 0;                                                              // [5] +0x28
    virtual int GetError() const = 0;                                                              // [6] +0x30
    virtual void ClearError() = 0;                                                                 // [7] +0x38
    virtual void Check(int mode, void* buf, int p2, int p3, int p4, int p5) = 0;                   // [8] +0x40
    virtual int IsCheckComplete() const = 0;                                                       // [9] +0x48
    virtual int GetCheckResult() const = 0;                                                        // [10] +0x50
    virtual void CheckAlt(int mode, void* buf, int p2, int p3, int p4, int p5) = 0;                // [11] +0x58
    virtual void Load(int slot, void* buf, int size, int s1, int s2, int s3,
                      const void* p5, const void* p6, const void* p7) = 0;                         // [12] +0x60
    virtual void LoadWithSub(int slot, void* buf, int size, const void* p5, const void* p6,
                             const void* p7, int p8, const void* p10) = 0;                         // [13] +0x68
    virtual void UnsupportedOp14() = 0;                                                            // [14] +0x70
    virtual void UnsupportedOp15() = 0;                                                            // [15] +0x78
    virtual void Save(int slot, void* buf, int size, const void* p5, const void* p6,
                      const void* p7, int p8) = 0;                                                 // [16] +0x80
    virtual void SaveAlt(int slot, void* buf, int size, const void* p5, const void* p6,
                         const void* p7, int p8) = 0;                                              // [17] +0x88
    virtual void UnsupportedOp18() = 0;                                                            // [18] +0x90
    virtual int IsIoComplete() const = 0;                                                          // [19] +0x98
    virtual int IsOk() const = 0;                                                                  // [20] +0xa0
    virtual int GetUnkE8() const = 0;                                                              // [21] +0xa8
    virtual int GetLoadedSize() const = 0;                                                         // [22] +0xb0
    virtual int GetUnkEC() const = 0;                                                              // [23] +0xb8
    virtual void vf24() {}                                                                         // [24] +0xc0

    static void Create();
    static void Destroy();
    static Storage* GetInstance();
    static int IsValid();

private:
    static Storage* s_instance;
};

class CStorage : public Storage, public CProc<CStorage>, public CThread<CStorage> {
public:
    struct ScopeGuard {
        CStorage* storage;
        void** file_handle;
        void Finish(int status);
    };

    CStorage();
    virtual ~CStorage();

    virtual void Initialize();
    virtual void Finalize();
    virtual void Update();
    virtual void SetBaseName(const char* name);
    virtual int HasError() const;
    virtual int GetError() const;
    virtual void ClearError();
    virtual void Check(int mode, void* buf, int p2, int p3, int p4, int p5);
    virtual int IsCheckComplete() const;
    virtual int GetCheckResult() const;
    virtual void CheckAlt(int mode, void* buf, int p2, int p3, int p4, int p5);
    virtual void Load(int slot, void* buf, int size, int s1, int s2, int s3,
                      const void* p5, const void* p6, const void* p7);
    virtual void LoadWithSub(int slot, void* buf, int size, const void* p5, const void* p6,
                             const void* p7, int p8, const void* p10);
    virtual void UnsupportedOp14();
    virtual void UnsupportedOp15();
    virtual void Save(int slot, void* buf, int size, const void* p5, const void* p6,
                      const void* p7, int p8);
    virtual void SaveAlt(int slot, void* buf, int size, const void* p5, const void* p6,
                         const void* p7, int p8);
    virtual void UnsupportedOp18();
    virtual int IsIoComplete() const;
    virtual int IsOk() const;
    virtual int GetUnkE8() const { return m_unk_e8; }
    virtual int GetLoadedSize() const;
    virtual int GetUnkEC() const;
    virtual void vf24() {}

    const char* GetSlotFileName(int slot, int is_alt) const;

private:
    void threadLoad();
    void threadSave();
    void threadSaveAlt();
    void threadCheck();
    void threadCheckAlt();

    void resetProc();

    int m_initialized;           // +0x0d0
    int m_error;                 // +0x0d4
    int m_busy;                  // +0x0d8
    int m_unk_dc;                // +0x0dc
    int m_ok;                    // +0x0e0
    int m_loaded_size;           // +0x0e4
    int m_unk_e8;                // +0x0e8
    int m_unk_ec;                // +0x0ec
    void* m_unk_f0;              // +0x0f0
    char m_slot_names[2][32];    // +0x0f8
    char m_backup_name[32];      // +0x138
    char m_alt_name[32];         // +0x158

    struct CheckWork {
        int mode;                // +0x178
        void* buf;               // +0x180
        int p2;                  // +0x188
        int p3;                  // +0x18c
        int p4;                  // +0x190
        int p5;                  // +0x194
        int unk198[2];           // +0x198
        int is_alt;              // +0x1a0
        int pad1a4;              // +0x1a4
    } m_check;

    struct IoWork {
        int slot;                // +0x1a8
        void* buf;               // +0x1b0
        int size;                // +0x1b8
        int sub_size1;           // +0x1bc
        int sub_size2;           // +0x1c0
        int sub_size3;           // +0x1c4
        int sub_size4;           // +0x1c8
        const void* p5;          // +0x1d0
        const void* p6;          // +0x1d8
        const void* p7;          // +0x1e0
        int p8;                  // +0x1e8
        int p9;                  // +0x1ec
        const void* p10;         // +0x1f0
        int unk1f8;              // +0x1f8
        int unk1fc;              // +0x1fc
        int unk200;              // +0x200
        int pad204;              // +0x204
    } m_io;
};

}  // namespace ao
}  // namespace XG
