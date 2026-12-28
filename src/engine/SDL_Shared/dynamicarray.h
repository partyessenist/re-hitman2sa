#ifndef REH2_DYNAMICARRAY_H
#define REH2_DYNAMICARRAY_H

#include "engine/target.h"
#include "engine/system/debugbreak.h"
#include <string.h>
#include "sdl_extendtypes.h"

template<class T> class DynamicStack_t
{
public:
    explicit DynamicStack_t(unsigned int count) : capacity(count), size(0)
    {
        data = new T[count];
    }

    ~DynamicStack_t() { delete[] data; }

    T& operator[](unsigned int i)
    {
        if (i >= size)
        {
            if (g_pInt3Handler)
                g_pInt3Handler();
            else
                ZDebugBreak();
        }
        return data[i];
    }

    T& peek()
    {
        if (size)
            return data[size - 1];
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }

    T& pop()
    {
        if (size)
            return data[--size];
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }

    void resetStorage(unsigned int newCapacity)
    {
        delete[] data;
        size = 0;
        capacity = newCapacity;
        data = new T[newCapacity];
    }

    void reset(unsigned int count = 0)
    {
        if (count && count < size)
        {
            for (unsigned int i = count; i < size; ++i)
                data[i - count] = data[i];
            size -= count;
        }
        else
            size = 0;
    }

    void removeRange(unsigned int start, unsigned int count)
    {
        if (count)
        {
            if (start + count < size)
            {
                // Both builds use the removed count as the copy length.
                memcpy(data + start, data + start + count, count * sizeof(T));
                size -= count;
            }
            else if (start + count == size)
                size -= count;
            else if (g_pInt3Handler)
                g_pInt3Handler();
            else
                ZDebugBreak();
        }
    }

    void reallocSize(unsigned int count)
    {
        capacity = count;
        size = 0;
        delete[] data;
        data = new T[capacity];
    }

    unsigned int pushUnique(T value)
    {
        for (unsigned int i = 0; i < size; ++i)
            if (value == data[i])
                return i;
        push(value);
        return size - 1;
    }

    int indexOf(T value)
    {
        for (unsigned int i = 0; i < size; ++i)
            if (value == data[i])
                return i;
        return -1;
    }

    void expandStack()
    {
        unsigned int newCapacity = capacity * 2;
        T* old = data;
        data = new T[newCapacity];
        for (unsigned int i = 0; i < capacity; ++i)
            data[i] = old[i];
        delete[] old;
        capacity = newCapacity;
    }

    T& push(T value)
    {
        if (size >= capacity)
            expandStack();
        data[size++] = value;
        return data[size - 1];
    }

    bool remove(T value)
    {
        for (unsigned int i = 0; i < size; ++i)
        {
            if (value == data[i])
            {
                if (i < size - 1)
                    memcpy(data + i, data + i + 1, (size - i) * sizeof(T));
                --size;
                return true;
            }
        }
        return false;
    }

    unsigned int getNumStacked() { return size; }
    T* data;
    unsigned int capacity;
    unsigned int size;
};

template<class T> struct DynamicStackIterator_t
{
    explicit DynamicStackIterator_t(DynamicStack_t<T>& stack) : stack(&stack), index(0) {}
    bool atEnd()
    {
        if (index < stack->size)
            return false;
        return true;
    }
    T value() { return stack->data[index]; }
    __forceinline void operator++(int)
    {
        if (index < stack->size)
            ++index;
    }
    void reset() { index = 0; }

    DynamicStack_t<T>* stack;
    unsigned int index;
};

struct DynamicStackData_t
{
    explicit DynamicStackData_t(unsigned int count) : capacity(count), size(0)
    {
        entries = new StackData_t[count];
    }
    ~DynamicStackData_t() { delete[] entries; }

    void popCount(const unsigned int&);
    void pop();
    void removeRange(const unsigned int& start, const unsigned int& count);

    void flushTo(const unsigned int& count)
    {
        while (size > count)
            discardTop();
    }

    void flush() { flushTo(0); }

    void flushAndReinit(const unsigned int& count)
    {
        flush();
        delete[] entries;
        size = 0;
        capacity = count;
        entries = new StackData_t[capacity];
    }

    void pop(StackData_t& dest);

    StackData_t& push() { return entries[size++]; }
    void pushCopies(StackData_t&, unsigned int count);
    StackData_t& pushAddress(const char*);
    StackData_t& pushInteger(const int&);
    StackData_t& pushReal(const float&);
    StackData_t& pushOpaque(OpaqueType_t*);
    StackData_t& push(StackData_t&);
    int popInteger();
    float popReal();
    StackData_t& peek(unsigned int);

    unsigned int getSize() const { return size; }
    StackData_t* entries;
    unsigned int capacity;
    unsigned int size;

private:
    void discardTop() { entries[--size].cleanup(); }
};

class FixedStack_t
{
public:
    unsigned int getStart() const { return start; }
    FixedStack_t(DynamicStackData_t& storage, unsigned int offset, unsigned int count);

    StackData_t& operator[](unsigned int i)
    {
        if (i < size)
        {
            unsigned int offset = start + i;
            return data->entries[offset];
        }
        else
        {
            if (g_pInt3Handler)
                g_pInt3Handler();
            else
                ZDebugBreak();
        }
    }

    unsigned int getSize() const { return size; }

    void reset()
    {
        start = 0;
        size = data->size;
    }

private:
    DynamicStackData_t* data;
    unsigned int start;
    unsigned int size;
};

class AppendStack_t
{
public:
    explicit AppendStack_t(DynamicStackData_t&);

    StackData_t& push()
    {
        ++size;
        return data->push();
    }

    DynamicStackData_t* data;
    unsigned int start;
    unsigned int size;
};

// VC6 inlines early uses in runProcess and emits the same operations
// out of line for later opcodes.
#ifndef REH2_STACK_EXTERNAL
inline void DynamicStackData_t::pop()
{
    discardTop();
}

inline void DynamicStackData_t::pop(StackData_t& dest)
{
    --size;
    StackData_t& top = entries[size];
    dest = top;
    top.cleanup();
}

inline void DynamicStackData_t::removeRange(const unsigned int& start, const unsigned int& count)
{
    for (unsigned int i = start; i < start + count; ++i)
        entries[i].cleanup();
    memcpy(entries + start, entries + start + count, (size - start - count) * sizeof(StackData_t));
    for (i = size - count; i < size; ++i)
        entries[i].cleanup(false);
    size -= count;
}

inline FixedStack_t::FixedStack_t(DynamicStackData_t& storage, unsigned int offset, unsigned int count)
    : data(&storage), start(offset), size(count)
{
    if (offset + count > storage.size)
    {
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
}

inline AppendStack_t::AppendStack_t(DynamicStackData_t& stack)
    : data(&stack), size(0)
{
    start = stack.getSize();
}

// The typed stack names are provisional except for push(StackData_t&).
inline void DynamicStackData_t::pushCopies(StackData_t& source, unsigned int count)
{
    while (count--)
        push() = source;
}

inline StackData_t& DynamicStackData_t::pushAddress(const char* address)
{
    StackData_t& item = entries[size++];
    item.address = address;
    item.type = StackData_t::CodeAddress;
    return item;
}

inline StackData_t& DynamicStackData_t::pushInteger(const int& n)
{
    StackData_t& item = entries[size++];
    item.setInt(n);
    return item;
}

inline StackData_t& DynamicStackData_t::pushReal(const float& n)
{
    StackData_t& item = entries[size++];
    item.setFloat(n);
    return item;
}

inline StackData_t& DynamicStackData_t::pushOpaque(OpaqueType_t* object)
{
    StackData_t& item = entries[size++];
    item.copyOpaque(object);
    return item;
}

inline StackData_t& DynamicStackData_t::push(StackData_t& value)
{
    if (size >= capacity)
    {
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
    entries[size] = value;
    ++size;
    return entries[size - 1];
}

inline int DynamicStackData_t::popInteger()
{
    StackData_t& item = entries[--size];
    item.cleanup(false);
    return item.value;
}

inline float DynamicStackData_t::popReal()
{
    StackData_t& item = entries[--size];
    item.cleanup(false);
    return item.number;
}

inline StackData_t& DynamicStackData_t::peek(unsigned int offset)
{
    return entries[size - offset - 1];
}

inline void DynamicStackData_t::popCount(const unsigned int& count)
{
    flushTo(size - count);
}
#endif

#endif
