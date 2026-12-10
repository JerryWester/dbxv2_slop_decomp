#include "Game/System/UserLog.h"
#include "Game/System/UserLog/Subscriber.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace System {
namespace UserLog {

namespace Detail {

class TrophyServer : public Singleton<TrophyServer>, public Subscriber {
public:
    static void Create();
    static void Destroy();
};

class RichPresenceServer : public Singleton<RichPresenceServer>, public Subscriber {
public:
    static void Create();
    static void Destroy();
};

}  // namespace Detail

void Send(unsigned short category, unsigned short action, unsigned int label, __int64 value) {
    struct Key {
        unsigned short category;
        unsigned short action;
        unsigned int label;
    };
    Key key;
    key.category = category;
    key.action = action;
    key.label = label;
    Broker* broker = Broker::GetInstancePtr();
    if (broker) {
        Record rec;
        *reinterpret_cast<Key*>(&rec) = key;
        rec.value = value;
        broker->Push(rec);
    }
}

void Broker::BeginFlush() {
    for (std::vector<Subscriber*>::iterator it = m_subscribers.begin(); it != m_subscribers.end(); ++it) {
        if (*it) {
            (*it)->BeginFlush();
        }
    }
}

void Broker::Finalize() {
    Detail::RichPresenceServer::Destroy();
    Detail::TrophyServer::Destroy();
    Broker* broker = GetInstancePtr();
    if (broker) {
        delete broker;
    }
}

void Broker::Initialize() {
    if (!GetInstancePtr()) {
        Broker* broker = XG_NEW Broker();
        Detail::TrophyServer::Create();
        Subscriber* trophy = Detail::TrophyServer::GetInstancePtr();
        if (trophy) {
            broker->m_subscribers.push_back(trophy);
            trophy->AttachBroker(broker);
        }
        Detail::RichPresenceServer::Create();
        Subscriber* rp = Detail::RichPresenceServer::GetInstancePtr();
        if (rp) {
            broker->m_subscribers.push_back(rp);
            rp->AttachBroker(broker);
        }
    }
}

void Broker::Push(const Record& record) {
    m_mutex.Lock();
    m_records.push_back(record);
    m_mutex.Unlock();
}

void Broker::Update() {
    m_mutex.Lock();
    for (std::vector<Subscriber*>::iterator it = m_subscribers.begin(); it != m_subscribers.end(); ++it) {
        if (*it) {
            (*it)->EndFlush();
        }
    }
    m_records.clear();
    m_mutex.Unlock();
}

}  // namespace UserLog
}  // namespace System
}  // namespace Game
}  // namespace XG
