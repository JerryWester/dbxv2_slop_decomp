#include "Game/Battle/ShenronErodeBreak.h"

namespace XG {
namespace Game {
namespace Battle {

ShenronErodeBreak::ShenronErodeBreak(unsigned char id, int maxHp, float unk1c, const char* name)
    : ShenronErode(id, 1),
      m_param18(nullptr),
      m_object20(nullptr),
      m_barrierObserver28(nullptr) {
    m_param18 = new (nullptr, -1, nullptr) ShenronErodeBreakParam(maxHp, unk1c, name);
}

ShenronErodeBreak::~ShenronErodeBreak() {
    End();
    if (m_object20 != nullptr) {
        delete m_object20;
        m_object20 = nullptr;
    }
    if (m_param18 != nullptr) {
        delete m_param18;
        m_param18 = nullptr;
    }
    if (m_barrierObserver28 != nullptr) {
        delete m_barrierObserver28;
        m_barrierObserver28 = nullptr;
    }
}

void ShenronErodeBreak::End() {
    if (m_object20 == nullptr) {
        return;
    }
    m_object20->End();
    NotifyEvent(0, 1);
    ShenronErodeSubject* subject = GetSubject();
    if (subject != nullptr) {
        ShenronErodeCommand cmd(0);
        cmd.m_id04 = GetType();
        subject->Notify(cmd);
    }
}

void ShenronErodeBreak::Start() {
    if (m_object20 != nullptr) {
        delete m_object20;
        m_object20 = nullptr;
    }
    m_object20 = new (nullptr, -1, nullptr) ShenronErodeBreakObject(this, m_param18);
    m_object20->Initialize();
}

void ShenronErodeBreak::vf01() {
    End();
}

int ShenronErodeBreak::vf07() const {
    if (m_object20 != nullptr) {
        return m_object20->IsActive();
    }
    return 0;
}

void ShenronErodeBreak::BindBarrier(ShenronBarrierSubject* subject) {
    if (m_barrierObserver28 != nullptr) {
        delete m_barrierObserver28;
        m_barrierObserver28 = nullptr;
    }
    m_barrierObserver28 = new (nullptr, -1, nullptr) ShenronBarrierObserver();
    m_barrierObserver28->Attach(subject);
    m_barrierObserver28->SetCallback([this](const ShenronBarrierCommand& cmd) {
        if (cmd.m_type00 == 0) {
            vf04(1);
        } else if (cmd.m_type00 == 1) {
            vf04(2);
        }
    });
}

void ShenronErodeBreak::vf03() {
    m_object20->Reset();
}

void ShenronErodeBreak::vf04(unsigned char mode) {
    switch (mode) {
    case 0:
        End();
        break;
    case 1:
        if (m_object20 != nullptr) {
            m_object20->OnBarrierOn();
        }
        break;
    case 2:
        if (m_object20 != nullptr) {
            m_object20->OnBarrierOff();
        }
        break;
    }
}

void ShenronErodeBreak::vf05(unsigned char mode, const ShenronErodeArg* arg2, void* arg3) {
    if (m_object20 == nullptr) {
        return;
    }
    switch (mode) {
    case 1:
        m_object20->ApplyMode1(arg2, arg3);
        break;
    case 2:
        m_object20->ApplyMode2(arg2->m_unk0c, arg3);
        break;
    }
}

void ShenronErodeBreak::NotifyEvent(int arg1, int arg2) {
    if (m_object20 == nullptr) {
        return;
    }
    ShenronErodeSubject* subject = GetSubject();
    if (subject != nullptr) {
        ShenronErodeCommand cmd(1);
        cmd.m_id04 = GetType();
        cmd.m_unk08 = arg1;
        cmd.m_unk0c = arg2;
        subject->Notify(cmd);
    }
}

void ShenronErodeBreak::vf02(float dt) {
    if (m_object20 != nullptr && m_object20->IsUpdating()) {
        m_object20->Update(dt);
    }
}

ShenronErodeBreakCreateParam::ShenronErodeBreakCreateParam()
    : ShenronErodeCreateParam(1) {}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
