// The call of HeapAlloc in the constructor sits in a terminate region (#1626).
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/SecondaryAction.h"
#include "XG/HavokCommand.h"
#include "XG/HeapManager.h"

namespace XG {

SecondaryAction::SecondaryAction(MapPhysicsWorld* world, void* arg1, void* arg2, const SecondaryActionParam* param,
                                 int deferred)
    : m_action(nullptr), m_world(world), m_created(0), m_added(0) {
    const int kind = param->kind;
    if (deferred) {
        CreateData* data = new CreateData;
        data->action = m_action;
        data->arg1 = arg1;
        data->arg2 = arg2;
        data->param = *param;
        MapPhysicsWorld* target = m_world;
        HavokCallbackCommand command(target, 0,
                                     new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<SecondaryAction>(
                                         this, &SecondaryAction::OnCreate, &SecondaryAction::FreeCommandData),
                                     data);
        HavokTaggedCommand* slot = static_cast<HavokTaggedCommand*>(target->AllocCommand(9));
        if (slot) {
            slot->tag = 0x80000008;
            slot->body = command;
        }
        m_created = 1;
        m_added = 0;
        m_action = nullptr;
    } else {
        if (kind >= 0 && kind < 1 && s_create[kind]) {
            s_create[kind](this, arg1, arg2, param, 0);
            m_created = 1;
        } else {
            m_created = 1;
        }
    }
}

void SecondaryAction::OnRemoved(void* action) {
    if (m_action == action) m_world = nullptr;
}

void SecondaryAction::Add(int deferred) {
    if (!m_created || m_added) return;
    if (deferred) {
        QueueHavokCallback(m_world, 0, this, &SecondaryAction::OnAdd, m_action);
        m_added = 1;
    } else if (m_action) {
        m_world->m_actions->Add(m_action);
        m_added = 1;
    }
}

void SecondaryAction::OnAdd(MapPhysicsWorld* world, int, void* user) {
    SecondaryHavokAction* action = static_cast<SecondaryHavokAction*>(user);
    if (!action) action = m_action;
    if (action) world->m_actions->Add(action);
}

void SecondaryAction::OnCreate(MapPhysicsWorld* world, int, void* user) {
    CreateData* data = static_cast<CreateData*>(user);
    SecondaryHavokAction* action = data->action;
    const int kind = data->param.kind;
    if (!action) {
        action = m_action;
        m_action = nullptr;
    }
    if (action) {
        world->m_actions->Remove(action);
        action->RemoveReference();
    }
    if (kind >= 0 && kind < 1 && s_create[kind]) {
        s_create[kind](this, data->arg1, data->arg2, &data->param, 0);
    }
}

void SecondaryAction::FreeCommandData(MapPhysicsWorld*, int, void* data) {
    delete static_cast<CreateData*>(data);
}

void SecondaryAction::Destroy(int deferred) {
    if (deferred && m_created) {
        QueueHavokCallback(m_world, 0, this, &SecondaryAction::OnDestroy, m_action, &SecondaryAction::DeleteSelf);
        m_action = nullptr;
        m_created = 0;
        m_added = 0;
    } else {
        delete this;
    }
}

void SecondaryAction::OnDestroy(MapPhysicsWorld* world, int, void* user) {
    SecondaryHavokAction* action = static_cast<SecondaryHavokAction*>(user);
    if (!action) action = m_action;
    if (action) {
        world->m_actions->Remove(action);
        action->RemoveReference();
    }
}

void SecondaryAction::Remove(int deferred) {
    if (!m_added) return;
    if (deferred) {
        QueueHavokCallback(m_world, 0, this, &SecondaryAction::OnRemove, m_action);
        m_added = 0;
    } else if (m_action) {
        m_world->m_actions->Remove(m_action);
        m_added = 0;
    }
}

void SecondaryAction::OnRemove(MapPhysicsWorld* world, int, void* user) {
    SecondaryHavokAction* action = static_cast<SecondaryHavokAction*>(user);
    if (!action) action = m_action;
    if (action) world->m_actions->Remove(action);
}

void SecondaryAction::DeleteSelf(MapPhysicsWorld*, int, void*) {
    delete this;
}

}  // namespace XG
