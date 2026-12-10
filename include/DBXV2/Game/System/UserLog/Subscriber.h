#pragma once
#include <vector>
#include "ao/CThreadBase.h"

namespace XG {
namespace Game {
namespace System {
namespace UserLog {

struct Record {
    unsigned short category;
    unsigned short action;
    unsigned int label;
    __int64 value;
};

class Broker {
public:
    virtual ~Broker();

    bool IsEmpty() const { return m_records.empty(); }
    std::size_t GetRecordCount() const { return m_records.size(); }
    const Record& GetRecord(int index) const { return m_records[index]; }

protected:
    std::vector<Record> m_records;  // +0x08
    ao::CMutex m_mutex;             // +0x20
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
