#ifndef REH2_ZTREFTAB_H
#define REH2_ZTREFTAB_H

#include "engine/target.h"
#include <string.h>
#include "engine/system/module_debug.h"

template<int Capacity, class T>
class ZStackArray
{
public:
    ZStackArray() { Clear(); }

    void Clear() { count = 0; }
    unsigned int Count() const { return count; }

    int Find(const T& value) const
    {
        for (unsigned int i = 0; i != count; ++i)
            if (entries[i] == value)
                return i;
        return -1;
    }

    bool Exists(const T& value) const
    {
        return Find(value) != -1;
    }

    void RemoveAt(unsigned int index)
    {
        entries[index] = entries[--count];
    }

    ZStackArray& operator=(const ZStackArray& other)
    {
        count = other.count;
        for (unsigned int i = 0; i != count; ++i)
            entries[i] = other.entries[i];
        return *this;
    }

    unsigned int Add(const T& value)
    {
        if (count + 1 > Capacity)
            ModuleDebugBreak();
        entries[count] = value;
        return count++;
    }

    unsigned int count;
    T entries[Capacity];
};

template<int Capacity, class T, class Key>
class ZStackArrayInsert : public ZStackArray<Capacity, T>
{
public:
    void Add(const T& entry, Key key)
    {
        if (count == Capacity)
            ModuleDebugBreak();
        unsigned int i;
        for (i = 0; i != count; ++i)
        {
            if (keys[i] < key)
            {
                // Both binaries shift through i itself, even though it is
                // overwritten below. At i == 0 this reads before the arrays.
                for (unsigned int j = count; j != i - 1; --j)
                {
                    keys[j] = keys[j - 1];
                    entries[j] = entries[j - 1];
                }
                break;
            }
        }
        keys[i] = key;
        entries[i] = entry;
        ++count;
    }

    void RemoveOrdered(unsigned int index)
    {
        unsigned int n = count - index - 1;
        if (n)
        {
            memcpy(entries + index, entries + index + 1, n * sizeof(T));
            memcpy(keys + index, keys + index + 1, n * sizeof(Key));
        }
        --count;
    }

    Key keys[Capacity];
};

// The entry links and the zero sentinel are common to the SLUS geometry
// and primitive sorters. Both leave one-based indices in the head table.
template<class T>
class ZEntryIndexSort
{
public:
    struct Entry
    {
        T* entry;
        unsigned short tail;
        unsigned short next;
    };

    ZEntryIndexSort()
    {
        count = 1;
        highest = 0;
        lowest = 255;
    }

    void Add(T* entry, unsigned char key)
    {
        if (count == 128)
            return;
        if (count == 1)
            memset(heads, 0, sizeof(heads));
        if (lowest > key)
            lowest = key;
        if (highest < key)
            highest = key;
        sorted[count].entry = entry;
        sorted[count].next = 0;
        if (heads[key] == 0)
            heads[key] = static_cast<unsigned char>(count);
        else
            sorted[sorted[heads[key]].tail].next = static_cast<unsigned short>(count);
        sorted[heads[key]].tail = static_cast<unsigned short>(count);
        ++count;
    }

    int lowest;
    int highest;
    unsigned char heads[256];
    Entry sorted[129];
    unsigned int count;
};
#endif
