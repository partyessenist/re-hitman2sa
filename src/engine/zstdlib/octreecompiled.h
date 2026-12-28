#ifndef REH2_OCTREECOMPILED_H
#define REH2_OCTREECOMPILED_H

#include "octree2.h"
#include "engine/target.h"

// The node array immediately follows this header. iObjectOffset is relative to its start.
struct SCompiledTreeHeader
{
    unsigned int iObjectOffset;
    V3 vOrigin;
    float fScale;
};

struct SRecurseInfoRemap
{
    void* pxBasePtrNodes;
    void* pxBasePtrObjects;
    ZOctreeCallback pfRemap;
};

struct ZNodeCompiled
{
private:
    unsigned short m_iInfo;
    unsigned short m_iFirstChild;
    unsigned short m_iFirstObject;

public:
    int GetNumObjects() { return (m_iInfo >> 3) & 0xfff; }
    int GetNodeID() { return m_iInfo & 7; }
    int IsLast() { return m_iInfo & 0x8000; }
    CObjectInfo* GetFirstObjectPtr(const void* base)
    {
        return static_cast<CObjectInfo*>(const_cast<void*>(base)) + m_iFirstObject;
    }
    ZNodeCompiled* GetChildPtr(const void* pxBasePtrNodes, int iNode);
    ZNodeCompiled* GetFirstChildPtr(const void* base);
    void RemapObjects(SRecurseInfoRemap*);
    void CheckCube(SRecurseInfoCompiled*, int iDepth, int iNodeCenterX, int iNodeCenterY, int iNodeCenterZ);
    bool CheckLinesegment2(SRecurseInfoCompiled*, int iNodeDim, int iCenX, int iCenY, int iCenZ);
    void CheckPoint(SRecurseInfoCompiled*, int iNodeCenterX, int iNodeCenterY, int iNodeCenterZ);

private:
    friend class ZOctreeCompiled;
    void GetObjects(SRecurseInfoCompiled*);
};

class ZOctreeCompiled : public ZOctree
{
public:
    virtual ~ZOctreeCompiled() {}
    void Init(void* pxTree);
    void* GetTreeDataPtr();
    virtual bool CheckLinesegment(SRecurseInfoCompiled*, V3p, V3p);
    virtual void CheckCube(SRecurseInfoCompiled*, float*, float*);
    virtual void GetEverything(SRecurseInfoCompiled*);
    virtual void RemapObjects(ZOctreeCallback);
    virtual void CheckPoint(SRecurseInfoCompiled*, const float*);

private:
    void CheckCube(SRecurseInfoCompiled*,
        int iMinX, int iMinY, int iMinZ, int iMaxX, int iMaxY, int iMaxZ);
    bool CheckLinesegment1(SRecurseInfoCompiled*, V3p, V3p);
    bool CheckLinesegment2(SRecurseInfoCompiled*, V3p, V3p);
    void* GetBasePtrNodes();
    void* GetBasePtrObjects();

protected:
    void* m_pxTree;
};

#endif
