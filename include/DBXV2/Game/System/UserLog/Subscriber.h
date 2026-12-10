#pragma once
#include <vector>
#include "XG/Singleton.h"
#include "ao/CThreadBase.h"

namespace XG {
namespace Game {
namespace System {
namespace UserLog {

class Subscriber;

struct Record {
    unsigned short category;
    unsigned short action;
    unsigned int label;
    __int64 value;
};

class Broker : public Singleton<Broker> {
public:
    Broker() { m_records.reserve(0x100); }
    virtual ~Broker() {}

    static void Initialize();
    static void Finalize();

    void BeginFlush();
    void Push(const Record& record);
    void Update();

    bool IsEmpty() const { return m_records.empty(); }
    std::size_t GetRecordCount() const { return m_records.size(); }
    const Record& GetRecord(int index) const { return m_records[index]; }

protected:
    std::vector<Record> m_records;          // +0x08
    ao::CMutex m_mutex;                     // +0x20
    std::vector<Subscriber*> m_subscribers; // +0x50
};

class Subscriber : public ao::CThread<Subscriber> {
public:
    Subscriber();
    virtual ~Subscriber();

    virtual void OnLog(const Record& record) { (void)record; }
    virtual void OnBeginFlush() {}
    virtual void OnEndFlush() {}

    void BeginFlush();
    void AttachBroker(Broker* broker);
    void EndFlush();

private:
    void threadMain();

    Broker* m_broker;            // +0x68
    int m_state;                 // +0x70
    unsigned __int64 m_cursor;   // +0x78
    ao::CMutex m_mutex;          // +0x80
};

}  // namespace UserLog
}  // namespace System
}  // namespace Game
}  // namespace XG
