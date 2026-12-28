#ifndef REH2_ZTREEGROUP_H
#define REH2_ZTREEGROUP_H

#include "zgroup.h"

// Partial Windows layout. Unidentified slots retain their byte offsets.
#pragma pack(push, 1)
class CQuadtree;
class ZOctree;
class COctreeObj;
class CHUNK;
class ZTreeGroup;
struct SExtendedImpactInfo;

// Provisional name. The allocation spans two counts and both pointer arrays.
struct TreeGroupLists
{
    unsigned short staticCount;
    unsigned short dynamicCount;
    ZTreeGroup* staticList[256];
    ZTreeGroup* dynamicList[32];
};

class ZTreeGroup : public ZGROUP
{
public:
    enum { TypeID = 0x100020 };
    ZTreeGroup(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZTreeGroup();
    virtual eGlobalTreeType GetBoundTreeType();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void ClassInit();
    virtual void MakePrivate(bool enable);
    virtual void AddChildTreeGroup(ZTreeGroup* child);
    virtual void RemoveChildTreeGroup(ZTreeGroup* child);
    virtual REFTAB* GetChildTreeGroupList() const;
    virtual unsigned short GetStaticChildTreeGroupList(ZTreeGroup*** list) const;
    virtual unsigned short GetDynamicChildTreeGroupList(ZTreeGroup*** list) const;
    virtual void AddZGEOMBoxLst(eGlobalTreeType type, REFTAB* list, const float* matrix,
        const float* position, const float* size, int mask, int typeMask, bool dynamic) const;
    virtual bool ChkLineColi(COLI*, eGlobalTreeType, int, int, bool, bool) const;
    virtual bool CheckDynamicLineColi(eGlobalTreeType, float*, float*, bool, int, int) const;
    virtual bool CalcDynamicLineColiRecur(SExtendedImpactInfo*, eGlobalTreeType,
        float*, float*, bool, int, int) const;
    virtual bool CalcDynamicLineColi(SExtendedImpactInfo*, eGlobalTreeType,
        float*, float*, bool, int, int) const;
    virtual void AttachDynamicGeoms(ZBaseGeom* geom);
    virtual void DetachDynamicGeoms(ZBaseGeom* geom);
    virtual void AttachTreeGroupChilds(ZBaseGeom* geom);
    virtual void DetachTreeGroupChilds(ZBaseGeom* geom);
    virtual void MakeStaticContainer(bool enable);
    virtual void MakeDynamicContainer(bool enable);
    virtual bool IsStaticContainer() const;
    virtual bool IsDynamicContainer() const;
    virtual bool IsPrivate() const;
    virtual CQuadtree* GetDynamicTreePtr() const;
    virtual CQuadtreeObj* AddDynamicGeom(ZBaseGeom* geom);
    virtual void MoveDynamicGeom(ZBaseGeom* geom);
    virtual void RemoveDynamicGeom(ZBaseGeom* geom);
    virtual void CreateDynamicTrees();
    virtual unsigned int SaveBoundTrees(CHUNK* chunk, unsigned int offset);
    virtual char* LoadBoundTrees(char* data);
    virtual void FreeGlobalBounds();
    virtual void FreeDynamicTrees();
    virtual void RemoveGlobalBound(eGlobalTreeType type, ZBaseGeom*, COctreeObj* object);
    virtual void MoveGlobalBound(eGlobalTreeType type, ZBaseGeom*, COctreeObj* object, float* low, float* high);
    virtual ZOctree* GetGlobalTreePtr(eGlobalTreeType type) const;
    virtual unsigned int GetStaticGeomsInBound(ZBaseGeom**, ZBaseGeom**, eGlobalTreeType,
        const float*, const float*, const float*, unsigned int, bool) const;

    float GetOriginAndSize(float* origin);
    void InitGlobalBounds();
    void AddStaticChildTreeGroup(ZTreeGroup* child);
    void RemoveStaticChildTreeGroup(ZTreeGroup* child);
    void AddDynamicChildTreeGroup(ZTreeGroup* child);
    void RemoveDynamicChildTreeGroup(ZTreeGroup* child);

    bool m_private;
    ZOctree* m_globalTrees[GT_SIZE];
    CQuadtree* m_dynamicTree;
    bool m_staticContainer;
    bool m_dynamicContainer;
    REFTAB* m_children;
    TreeGroupLists* m_lists;
    unsigned int m_treeOffset;
};
#pragma pack(pop)

#endif
