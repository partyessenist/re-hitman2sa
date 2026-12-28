#ifndef REH2_OCTREE2_H
#define REH2_OCTREE2_H

#include "treecommon.h"

class COctreeObj;

typedef unsigned int (__fastcall *ZOctreeCallback)(unsigned int);

class ZOctreeFuskeBaseKlasse
{
    virtual void lort() {}
};

class ZOctree : public ZOctreeFuskeBaseKlasse
{
public:
    virtual COctreeObj* AddMinMax(float* vMin, float* vMax, unsigned int iID, COctreeObj* pObject);
    virtual void Move(COctreeObj* pObject, float* vMin, float* vMax);
    virtual void Delete(COctreeObj* pObject, bool isKeep);
    virtual void* Compile(int& iTreeSize);
    virtual void RemapObjects(ZOctreeCallback) = 0;
    virtual bool CheckLinesegment(SRecurseInfoCompiled*, V3p, V3p) = 0;
    virtual void CheckCube(SRecurseInfoCompiled*, float*, float*) = 0;
    virtual void GetEverything(SRecurseInfoCompiled*) = 0;
    virtual void CheckPoint(SRecurseInfoCompiled*, const float*) = 0;
    virtual ~ZOctree() {}

    void SetScale(float scale) { m_fScale = scale; }
    float GetScale() { return m_fScale; }
    void SetOrigin(float* vOrigin);
    void GetOrigin(V3p vOrigin);
    int ConvToOCS(float value, float origin)
    {
        return TreeCell(value, origin, m_fScale);
    }
    void ConvToOCS(int* vPos, float* pPos)
    {
        ConvertTreePosition(*this, vPos, pPos, m_vOrigin);
    }
    void ConvToOCS_NoAssert(int* vPos, const float* pPos)
    {
        ConvertTreePosition(*this, vPos, pPos, m_vOrigin);
    }

protected:
    V3 m_vOrigin;
    float m_fScale;
};

#endif
