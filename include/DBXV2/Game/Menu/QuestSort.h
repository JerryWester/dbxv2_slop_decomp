#pragma once

namespace XG { namespace Game { namespace Menu {

// GUESS: name. Entry of the quest tables the sort file refers to; opaque here.
class QuestSortEntry;

// Abstract interface of the quest order. Method names are GUESSes from the
// section names of data/system/QuestSort.qsf that fill the lists returned.
class QuestSort {
public:
    virtual void Load() = 0;
    virtual int IsLoading() const = 0;
    virtual int IsLoaded() const = 0;
    virtual void Setup() = 0;
    virtual void Clear() = 0;
    virtual void Update() = 0;
    virtual unsigned int GetTpqNum() const = 0;
    virtual QuestSortEntry* GetTpq(unsigned int index) const = 0;
    virtual unsigned int GetTmqNum() const = 0;
    virtual QuestSortEntry* GetTmq(unsigned int index) const = 0;
    // Quest kinds 2 and 3 are kept as groups of lists.
    virtual unsigned int GetKind2Num(unsigned int group) const = 0;
    virtual QuestSortEntry* GetKind2(unsigned int group, unsigned int index) const = 0;
    virtual unsigned int GetKind3Num(unsigned int group) const = 0;
    virtual QuestSortEntry* GetKind3(unsigned int group, unsigned int index) const = 0;
    virtual unsigned int GetHlqNum() const = 0;
    virtual QuestSortEntry* GetHlq(unsigned int index) const = 0;
    virtual unsigned int GetRbqNum() const = 0;
    virtual QuestSortEntry* GetRbq(unsigned int index) const = 0;
    virtual unsigned int GetChqNum() const = 0;
    virtual QuestSortEntry* GetChq(unsigned int index) const = 0;
    virtual unsigned int GetTfbNum() const = 0;
    virtual QuestSortEntry* GetTfb(unsigned int index) const = 0;
    virtual unsigned int GetOsqNum() const = 0;
    virtual QuestSortEntry* GetOsq(unsigned int index) const = 0;
    virtual unsigned int GetTpqExNum() const = 0;
    virtual QuestSortEntry* GetTpqEx(unsigned int index) const = 0;
    virtual unsigned int GetTpqAddNum() const = 0;
    virtual QuestSortEntry* GetTpqAdd(unsigned int index) const = 0;
    virtual unsigned int GetRbdNum() const = 0;
    virtual QuestSortEntry* GetRbd(unsigned int index) const = 0;
    virtual unsigned int GetTpqFmNum() const = 0;
    virtual QuestSortEntry* GetTpqFm(unsigned int index) const = 0;
    virtual unsigned int FindTpqFm(const QuestSortEntry* entry) const = 0;
    virtual unsigned int GetRbsNum() const = 0;
    virtual QuestSortEntry* GetRbs(unsigned int index) const = 0;
    virtual unsigned int GetGbbNum() const = 0;
    virtual QuestSortEntry* GetGbb(unsigned int index) const = 0;
    virtual unsigned int GetEvtNum() const = 0;
    virtual QuestSortEntry* GetEvt(unsigned int index) const = 0;
    virtual unsigned int GetTpqFutureNum() const = 0;
    virtual QuestSortEntry* GetTpqFuture(unsigned int index) const = 0;
    virtual unsigned int GetKind18GroupNum() const = 0;
    virtual unsigned int GetKind18Num(unsigned int group) const = 0;
    virtual QuestSortEntry* GetKind18(unsigned int group, unsigned int index) const = 0;
    virtual unsigned int Find(const QuestSortEntry* entry) const = 0;
    virtual ~QuestSort() {}
};

}}}
