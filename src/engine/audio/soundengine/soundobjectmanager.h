#ifndef REH2_SOUND_OBJECT_MANAGER_H
#define REH2_SOUND_OBJECT_MANAGER_H

#include "engine/ref.h"

class ALLOCREF;
class ZSoundObject;
class ZSaveGame;
class ZLoadGame;

#pragma pack(push, 1)
class ZSoundObjectManager
{
public:
    ZSoundObjectManager();
    ~ZSoundObjectManager();
    void Initialize();
    void Load(ZLoadGame&);
    void Save(ZSaveGame&);
    void PopScene();
    void Reset();
    ZSoundObject* ConvRefToPtr(SREF);
    SREF AllocateObject();
    void FreeObject(SREF);
    void CheckAndInitRefs();
    void CheckAndRemoveRefs();

    enum { Capacity = 512 };
    ALLOCREF* m_refs;
    int* m_indices;
    ZSoundObject* m_pool;
    int m_next[Capacity];
    int m_count;
    int m_free;
};
#pragma pack(pop)

#pragma pack(push, 1)
class ZRefAlloc
{
public:
    ZRefAlloc();
    void Initialize();
    unsigned int AllocRef();
    void FreeRef(unsigned int);
    unsigned int AddToChain(unsigned int, REF);
    void FreeChain(unsigned int);
    int GetChainLength(unsigned int);
    void SaveRefChain(ZSaveGame&, unsigned int);
    unsigned int LoadRefChain(ZLoadGame&);

    struct Entry
    {
        REF value;
        unsigned int next;
    };

    enum { Capacity = 2048 };
    enum { End = 0x80000000 };
    Entry* GetEntry(unsigned int index)
    {
        return index && index != End ? &m_entries[index] : 0;
    }

    int m_count;
    unsigned int m_free;
    Entry m_entries[Capacity];
};
#pragma pack(pop)

#endif
