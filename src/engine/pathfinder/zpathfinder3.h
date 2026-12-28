#ifndef REH2_ZPATHFINDER3_H
#define REH2_ZPATHFINDER3_H

#include "engine/geomsbase/zstdobj.h"

class ZPFOctree_packed;
class CChkPntLst;
class CDoorBlocker;
struct SPathQuad;
class CHelpers;
class CClassFrameUpdateContext;
class CFindPathContext;
class CRespondToRequestContext;
struct STimeSliceControl;

struct SPathResponse
{
    float m_from[3];
    float m_to[3];
    unsigned int m_requestId;
    CChkPntLst* m_path;
};

struct SPathRequest
{
    unsigned int m_requestId;
    unsigned int m_user;
    float m_from[3];
    float m_to[3];
    unsigned int m_transientA;
    unsigned int m_transientB;
    unsigned int m_transientC;
};

class CPathRequestQueue
{
public:
    explicit CPathRequestQueue(int capacity);
    ~CPathRequestQueue();
    int GetCurCount();
    bool Save(ZSaveGame* save);
    bool Load(ZLoadGame* load);
    SPathRequest* IterReset();
    SPathRequest* IterNext();
    bool AddRequest(const SPathRequest* request);
    bool GetRequest(SPathRequest* request);
    bool PeekRequest(SPathRequest* request);

private:
    SPathRequest* m_requests;
    int m_capacity;
    int m_head;
    int m_tail;
    int m_iterator;
};

#pragma pack(push, 1)
class ZPathfinder3 : public ZSTDOBJ
{
public:
    enum { TypeID = 0x200075 };
    ZPathfinder3(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZPathfinder3();
    virtual void CopyDataBlock(DBLK* block);
    virtual void Load2();
    virtual void ClassInit();
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void ClassFrameUpdate();
    void ProcessQueue(bool force);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual unsigned int RequestPath(unsigned int, const float*, const float*, bool);
    virtual bool CheckPosition(float* point);
    virtual bool CheckLine(float* start, float* end, bool adjustHeight);
    float FindPathLength(const float* from, const float* to);
    virtual CDoorBlocker* GetDoorBlockerPtr(int id);

private:
    void Setup();
    int SerializeData(char* buffer, int mode);
    int CalcDataLength();
    int LoadData(char* buffer);
    int SaveData(char* buffer);
    SPathQuad* CheckLineAgainstAdditionalDoors(float* from, float* to, float& t);
    SPathQuad* CheckLineAgainstGates(float* from, float* to, float& t);
    static bool IsPathGate(const ZGEOM* obj);
    void ProcessAdditionalDoors();
    CChkPntLst* FindPathInternal(float* from, float* to, CFindPathContext* context, CHelpers* helpers);
    CChkPntLst* PostProcessPath(CChkPntLst* path);
    void RespondToRequest(SPathRequest* request, CRespondToRequestContext* context);

    STimeSliceControl* m_time;
    CClassFrameUpdateContext* m_frame;
    float m_height;
    bool m_disabled;
    int m_unknown_0025;
    unsigned char m_unknown_0029[4];
    REFTAB* m_additionalDoors;
    bool m_ready;
    REFTAB* m_refs;
    int m_gateCount;
    SPathQuad* m_gates;
    int m_doorCount;
    SPathQuad* m_doorQuads;
    bool m_unknown_0046;
    bool m_hasExtra;
    CHelpers* m_helpers;
    int* m_values[3];
    int m_unknown_0058[3];
    ZPFOctree_packed* m_packed;
    unsigned int m_capacity;
    unsigned char m_unknown_006c[8];
    unsigned int m_nextRequest;
    CPathRequestQueue* m_queue;
    CDoorBlocker* m_doors;
    unsigned int m_unknown_0080;
    unsigned char m_unknown_0084[12];
    unsigned short m_editorCalcTable;
    unsigned short m_findPath;
    unsigned short m_pathResponse;
    unsigned short m_openBoxes;
};
#pragma pack(pop)

#endif
