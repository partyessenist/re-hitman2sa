#include "engine/shared/vehicles/messagefilter.h"
#include "engine/system/sysmemnew.h"
#include "engine/system/sysinterface.h"

MessageFilter::MessageFilter(int capacity, float duration)
    : capacity(capacity), duration(duration)
{
    entries = new Data[capacity];
    Clear();
}

MessageFilter::~MessageFilter()
{
    delete[] entries;
}

bool MessageFilter::IsExpired(void* object)
{
    TIMETYPE now = g_pSysInterface->m_frameTime;
    Data* entry = first;
    for (int i = 0; i < count; ++i, Next(entry))
    {
        if (TIMETYPE::FromSeconds(entry->expires).secs >= now.secs)
            break;
        Pop();
    }

    entry = first;
    for (i = 0; i < count; ++i, Next(entry))
    {
        if (entry->object == object)
            return false;
    }

    Push(object, (now + duration).secs / 1024.0f);
    return true;
}

void MessageFilter::Push(void* object, float expires)
{
    if (count < capacity)
    {
        Data* entry = first + count;
        if (entry >= entries + capacity)
            entry = entries + (entry - (entries + capacity));
        entry->object = object;
        entry->expires = expires;
        ++count;
    }
    else
    {
        first->object = object;
        first->expires = expires;
        Next(first);
    }
}

void MessageFilter::Pop()
{
    Next(first);
    --count;
}

void MessageFilter::Clear()
{
    first = entries;
    count = 0;
}

void MessageFilter::Next(Data*& entry)
{
    if (++entry == entries + capacity)
        entry = entries;
}

inline void MessageFilter::Prev(Data*& entry)
{
    // SLUS 0x390c50 compares with entries - 1 after the decrement.
    if (entry == entries)
        entry = entries + capacity;
    --entry;
}
