#ifndef REH2_ZHASH_H
#define REH2_ZHASH_H

#include <string.h>

class ZHashBase
{
protected:
    explicit ZHashBase(unsigned int size);
    virtual void SetSize(unsigned int size) = 0;
    virtual ~ZHashBase();
    virtual void* GetArray() const = 0;
    virtual unsigned int NodeSize() = 0;
    void Grow();
    void Shrink();
    void SetMinSize(unsigned int size);

    unsigned int hf1(unsigned int value) const;
    unsigned int hf2(unsigned int value) const;

    // SetSize must scan the old bitmap after replacing m_aTaken.
    static unsigned int OccupiedBit(const unsigned int* used, unsigned int index)
    {
        return used[index >> 5] & (1u << (index & 31));
    }

    unsigned int IsTaken(unsigned int index) const
    {
        return OccupiedBit(m_aTaken, index);
    }

    void SetTaken(unsigned int index)
    {
        m_aTaken[index >> 5] |= 1u << (index & 31);
    }

    unsigned int TakenBytes() const
    {
        return (m_lSize >> 5) * sizeof(unsigned int);
    }

    unsigned int* m_aTaken;
    unsigned int m_lSize;
    unsigned int m_lMinSize;
    unsigned int m_lCount;
    unsigned int m_lLongestSequence;

public:
    unsigned int Count() const { return m_lCount; }
    unsigned int LongestSeq() const { return m_lLongestSequence; }
    void Copy(const ZHashBase* source);
};

void __fastcall StrToI64(const char* const& key, unsigned int& first, unsigned int& second);

template<class K, class V>
class ZHash : public ZHashBase
{
public:
    struct Node
    {
        K key;
        V value;
    };

    explicit ZHash(unsigned int size);

    void Clear()
    {
        if (m_lSize != m_lMinSize)
        {
            if (m_lSize)
            {
                delete[] m_nodes;
                delete[] m_aTaken;
            }
            m_nodes = new Node[m_lMinSize];
            m_aTaken = new unsigned int[m_lMinSize >> 5];
            m_lSize = m_lMinSize;
        }
        m_lCount = 0;
        m_lLongestSequence = 0;
        memset(m_nodes, 0, m_lSize * sizeof(Node));
        memset(m_aTaken, 0, TakenBytes());
    }

    Node* Find(const K& key) const
    {
        unsigned int a, b;
        IntValue(key, a, b);
        unsigned int index = hf1(a);
        unsigned int step = hf2(b);
        unsigned int probes = 0;
        while (!IsTaken(index) || !Equals(m_nodes[index].key, key))
        {
            index = (index + step) & (m_lSize - 1);
            if (probes > m_lLongestSequence)
                return 0;
            ++probes;
        }
        if (!IsTaken(index))
            return 0;
        m_average = 0.9f * m_average + 0.1f * probes;
        return m_nodes + index;
    }

    V* Get(const K& key) const
    {
        Node* node = Find(key);
        return node ? &node->value : 0;
    }

    virtual ~ZHash();
    virtual unsigned int NodeSize() { return sizeof(Node); }
    virtual void SetSize(unsigned int size);
    virtual void IntValue(const K& key, unsigned int& a, unsigned int& b) const = 0;
    virtual bool Equals(const K& a, const K& b) const { return a == b; }
    virtual void* GetArray() const { return m_nodes; }
    bool Put(const K& key, V value, bool grow = true);

private:
    Node* m_nodes;
    mutable float m_average;
};

template<class V>
class ZPStrHash : public ZHash<const char*, V>
{
public:
    explicit ZPStrHash(unsigned int size) : ZHash<const char*, V>(size) {}

    virtual void IntValue(const char* const& key, unsigned int& a, unsigned int& b) const;

    virtual bool Equals(const char* const& a, const char* const& b) const
    {
        return strcmp(a, b) == 0;
    }
};

template<class K, class V>
inline bool ZHash<K, V>::Put(const K& key, V value, bool grow)
{
    if (grow && m_lCount >= m_lSize)
        Grow();
    unsigned int a, b;
    IntValue(key, a, b);
    unsigned int index = hf1(a);
    unsigned int step = hf2(b);
    unsigned int probes = 0;
    while (IsTaken(index) && !Equals(m_nodes[index].key, key))
    {
        index = (index + step) & (m_lSize - 1);
        if (++probes > m_lSize)
        {
            if (!grow)
                return false;
            Grow();
            // Both builds resume probing after the recursive insertion.
            Put(key, value, true);
        }
    }
    if (probes > m_lLongestSequence)
        m_lLongestSequence = probes;
    m_average = 0.9f * m_average + 0.1f * probes;
    m_nodes[index].key = key;
    m_nodes[index].value = value;
    if (!IsTaken(index))
    {
        SetTaken(index);
        ++m_lCount;
    }
    return true;
}

template<class K, class V>
void ZHash<K, V>::SetSize(unsigned int size)
{
    unsigned int count = Count();
    if (size < count)
        return;
    Node* nodes = m_nodes;
    unsigned int* used = m_aTaken;
    m_average = 0;
    m_lSize = size;
    m_lCount = 0;
    m_lLongestSequence = 0;
    m_nodes = new Node[m_lSize];
    memset(m_nodes, 0, m_lSize * sizeof(Node));
    m_aTaken = new unsigned int[m_lSize >> 5];
    memset(m_aTaken, 0, TakenBytes());
    unsigned int index = 0;
    for (unsigned int i = 0; i != count; ++i)
    {
        while (!OccupiedBit(used, index))
            ++index;
        Put(nodes[index].key, nodes[index].value, false);
        ++index;
    }
    delete[] nodes;
    delete[] used;
}

template<class V>
inline void ZPStrHash<V>::IntValue(const char* const& key, unsigned int& a, unsigned int& b) const
{
    StrToI64(key, a, b);
}

template<class K, class V>
inline ZHash<K, V>::ZHash(unsigned int size) : ZHashBase(size)
{
    m_average = 0;
    m_nodes = 0;
    Clear();
}

template<class K, class V>
inline ZHash<K, V>::~ZHash()
{
    delete[] m_nodes;
}

#endif
