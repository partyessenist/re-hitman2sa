#ifndef REH2_ZPROJECTMARKS_H
#define REH2_ZPROJECTMARKS_H

#include "zstdobj.h"
#include <string.h>

class ZProjectMarks : public ZSTDOBJ
{
public:
    ZProjectMarks(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZProjectMarks();
    virtual void SaveCleanup(bool);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void CopyDataBlock(DBLK*);
    virtual void ClassInit();
    virtual void ClassFrameUpdate();
    virtual void CreateMarkLookupRemap();
    virtual void FadeMark(unsigned int, float);
    virtual void NotifyMarkUV(unsigned int, const float*, unsigned int);
    virtual void RunMark(int) {}
    void CreateMark(const COLI*, unsigned int, float, float);
    void CreateMark(const COLI*, unsigned int, float, float, const float*);
    void RemoveMark(unsigned int);
    void UpdateActiveMarks();
    unsigned int GetRemovePrimIndex();
    void RemoveActive(unsigned int);
    unsigned int AddActive();
    void PlotStatus();

    // Packed PreCalcPrims use one independent triangle per three vertices.
    enum { MaxTriangles = 32, MaxVertices = MaxTriangles * 3 };
    typedef float MarkUV[MaxVertices * 2];

    // The ring retains the newest m_keep marks. Older marks acquire a frame stamp.
    int m_keep;
    unsigned int m_capacity;
    unsigned int m_lookupCount;
    int m_lFrameCount;
    float m_fadeStart;
    float m_lifetime;
    unsigned int m_NrRemove;
    unsigned int m_nextIndex;
    unsigned int m_head;
    unsigned int m_tail;
    ZBaseGeom** m_owners;
    unsigned char* m_active;
    unsigned int* m_free;
    unsigned int* m_prims;
    int* m_frames;
    unsigned int* m_lookup;
};

// All three classes bind storage with the same array order and different counts.
template<int Count, int LookupCount>
struct SMarkStorage
{
    enum { Capacity = Count, NumTextures = LookupCount };
    ZBaseGeom* owners[Count];
    unsigned char active[Count];
    unsigned int freeList[Count];
    unsigned int prims[Count];
    int frames[Count];
    unsigned int lookup[LookupCount];
};

class ZBulletMarks : public ZProjectMarks
{
public:
    ZBulletMarks(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZBulletMarks();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void ClassInit();
    virtual void CreateMarkLookupRemap();
    void CreateBulletMark(const COLI*, unsigned int, float);

    SMarkStorage<128, 32> m_storage;
};

class ZBloodSplatters : public ZProjectMarks
{
public:
    ZBloodSplatters(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZBloodSplatters();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void ClassInit();
    virtual void ClassFrameUpdate();
    virtual void NotifyMarkUV(unsigned int, const float*, unsigned int);
    virtual void RunMark(int);
    virtual void FadeMark(unsigned int, float);
    void CreateBloodSplatter(const COLI*, unsigned int, float, bool);

    enum { MarkCount = 32 };
    float m_strength[MarkCount];
    float m_spread[MarkCount];
    SMarkStorage<MarkCount, 4> m_storage;
    MarkUV m_uv[MarkCount];
    float m_damping;
};

class ZBloodStains : public ZProjectMarks
{
public:
    ZBloodStains(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZBloodStains();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void ClassInit();
    virtual void ClassFrameUpdate();
    virtual void NotifyMarkUV(unsigned int, const float*, unsigned int);
    virtual void RunMark(int);
    void CreateBloodStain(const COLI*, unsigned int, float);

    enum { MarkCount = 32 };
    SMarkStorage<MarkCount, 1> m_storage;
    MarkUV m_uv[MarkCount];
    float m_time[MarkCount];
    float m_damping;
};

#endif
