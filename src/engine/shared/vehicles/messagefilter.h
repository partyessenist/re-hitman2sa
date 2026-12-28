#ifndef REH2_MESSAGEFILTER_H
#define REH2_MESSAGEFILTER_H

class MessageFilter
{
public:
    MessageFilter(int capacity, float duration);
    ~MessageFilter();
    bool IsExpired(void* object);

private:
    struct Data
    {
        void* object;
        float expires;
    };

    void Push(void* object, float expires);
    void Pop();
    void Clear();
    void Next(Data*& entry);
    void Prev(Data*& entry);

    Data* entries;
    Data* first;
    int capacity;
    int count;
    float duration;
};

#endif
