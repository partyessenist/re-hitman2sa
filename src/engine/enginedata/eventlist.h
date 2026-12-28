#ifndef REH2_EVENT_LIST_H
#define REH2_EVENT_LIST_H

class ZEventBase;

#pragma pack(push, 1)
class ZEventList
{
public:
    ZEventList(unsigned int capacity, unsigned int addCapacity, unsigned int limit);
    ~ZEventList();
    virtual void AddEvent(ZEventBase* event);
    virtual void RemoveEvent(ZEventBase* event);
    virtual unsigned int NrEvents();
    virtual unsigned int GetSortVal(ZEventBase* event);
    void Update();
    void DumpFrameUpdate();

private:
    friend class ZEngineDataBase;
    void AppendPending(unsigned int ref, unsigned int& count);
    void SortAddList();
    void RemoveAddEvents();
    void RemoveEvents();

    unsigned int* m_events;
    unsigned int* m_add;
    unsigned int m_unknown_000c;
    unsigned int m_count;
    unsigned int m_addCount;
    unsigned int m_removeCount;
    unsigned int m_capacity;
    unsigned int m_addCapacity;
    unsigned int m_limit;
    bool m_updating;
};
#pragma pack(pop)

#endif
