#include "XG/Heap.h"
#include "Game/Battle/QTEActionFactory.h"
#include "Game/Battle/QTECommandAction.h"
#include "Game/Battle/QTELongPushAction.h"
#include "Game/Battle/QTEReleaseAction.h"
#include "Game/Battle/QTERepeatedAction.h"

namespace XG { namespace Game { namespace Battle {

QTEActionBase* QTEActionFactory::CreateCommand(const QTEActionParam& param) {
    QTECommandActionDesc desc(param);
    return XG_NEW QTECommandAction(desc);
}

QTEActionBase* QTEActionFactory::CreateLongPush(const QTEActionParam& param) {
    QTELongPushActionDesc desc(param);
    return XG_NEW QTELongPushAction(desc);
}

QTEActionBase* QTEActionFactory::CreateRelease(const QTEActionParam& param) {
    QTEReleaseActionDesc desc(param);
    return XG_NEW QTEReleaseAction(desc);
}

QTEActionBase* QTEActionFactory::CreateRepeated(const QTEActionParam& param) {
    QTERepeatedActionDesc desc(param);
    return XG_NEW QTERepeatedAction(desc);
}

QTEActionFactory::QTEActionFactory() {
}

inline QTEActionFactory::~QTEActionFactory() {
}

QTEActionBase* QTEActionFactory::Create(const QTEActionParam& param) {
    QTEActionBase* (*const table[])(const QTEActionParam&) = {
        CreateCommand, CreateRepeated, CreateLongPush, CreateRelease,
    };
    int type = param.m_type00;
    if (static_cast<unsigned int>(type) <= 3 && table[type]) {
        return table[type](param);
    }
    return nullptr;
}

}}}  // namespace XG::Game::Battle
