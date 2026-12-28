#ifndef REH2_ZGROUP_H
#define REH2_ZGROUP_H

#include "engine/ref.h"
#include "zgeom.h"

class ZHELPER;

enum eGroupReset
{
    GRNoReset,
    GRReset,
    GRNoResetRecursive
};

// Unsigned IDs for lines, triangles and boxes follow the Modify and Remove
// arguments. The earlier AddMat, AddSphere and AddText return helper pointers.
#pragma pack(push, 1)
class ZGROUP : public ZGEOM
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x100001 };

    // Independent of ZBaseGeom::Control. Names are provisional apart
    // from the two LightShines parameters in ZGroupParameters.
    enum
    {
        MasterGroup = 2,
        OverrideNearFar = 0x200,
        SkipParentTraversal = 0x400,
        LoadWorld = 0x800,
        BoundsQueued = 0x4000,
        BoundsInvalid = 0x8000,
        ContainsLight = 0x10000,
        LightShinesIn = 0x1000000,
        LightShinesOut = 0x2000000,
        WorldGroup = 0x4000000,
        PositionReset = 0x40000000,

        MasterOrLoadWorld = MasterGroup | LoadWorld,
        LightPropagation = LightShinesIn | LightShinesOut
    };

    ZGROUP(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZGROUP();
    virtual void RecurGetNext(const ZBaseGeom** p) const;
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void DrawHelpers(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void ClassInit();
    virtual ZGEOM* DuplicateInit(ZGROUP* parent, const float* matrix, const float* position, DBLK* block, char* name, char* type, bool recursive);
    virtual ZGEOM* DuplicateToResourceInit(ZGROUP* parent, unsigned int id, const float* matrix, const float* position, DBLK* block, char* name, bool recursive);
    virtual void PrintStatus(int indent, int flags) const;
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual ZGEOM* Duplicate(ZGROUP* parent, DBLK* block, char* name, char* type, bool recursive);
    virtual ZGEOM* DuplicateToResource(ZGROUP* parent, unsigned int id, DBLK* block, char* name, bool recursive);
    virtual void CalcCenSize();
    virtual eGlobalTreeType GetBoundTreeType();
    virtual bool CheckPointInside(const float* point, float margin) const;
    virtual float GetPointInsideDistance(const float* point);
    virtual void GetMembers(REFTAB* members, int mask);
    virtual void SendCommandRecursive(unsigned short command, void* data, ZGEOM* sender);
    virtual void Freeze(bool OnOff);

    // PS2 names and slot order. The default methods fold with other false and zero returns.
    virtual bool DynamicGroupOnScreen() { return false; }
    virtual unsigned int AddLine(const float*, const float*, unsigned int);
    virtual bool ModifyLine(unsigned int, const float*, const float*, unsigned int);
    virtual bool RemoveLine(unsigned int);
    virtual unsigned int AddTriangle(const float*, const float*, const float*, unsigned int);
    virtual bool ModifyTriangle(unsigned int, const float*, const float*, const float*, unsigned int);
    virtual bool RemoveTriangle(unsigned int);
    virtual unsigned int AddBox(const float*, const float*, const float*, int, bool);
    virtual bool ModifyBox(unsigned int, const float*, const float*, const float*, int, bool);
    virtual bool RemoveBox(unsigned int);
    virtual ZHELPER* AddMat(const float*, const float*, const char*);
    virtual ZHELPER* AddSphere(const float*, const float*, const float*, int, const char*);
    virtual ZHELPER* AddText(const float*, const char*, int, const char*);
    virtual bool CheckBoxInside(const float* matrix, const float* center, const float* size) const;
    virtual ZGEOM* FindLoadWorldGeom(const char* name) const;
    virtual ZGEOM* FindMasterGeom(const char* name) const;
    virtual ZGEOM* FindGeom(const char* name, ZBaseGeom* start);
    virtual int GroupDepth();
    virtual float GetPFResMultiplier() const;
    virtual void LinkBound(unsigned int ref);
    virtual void RemoveBound(unsigned int ref);
    virtual bool GetAmbientSettings(const float*, float*, float*, float*) const;
    virtual void CreateParentsRecur(ZGROUP* source, ZGROUP** parent, bool recursive);
    virtual void SetOverRideNearFar(float* values);
    virtual void CorrectCenSizeRecur();
    virtual void CorrectCenSize();
    virtual void InvalidateBounds();
    void GroupContainsLight();
    SREF AddSound2d(int wave);
    SREF AddSound3d(float* direction, float* pos, int wave, int event, REF source, unsigned int data);
    SREF AddSound3d(float* direction, float* pos, int a, int b, int event, REF source, unsigned int data);
    virtual void AttachGeom(ZBaseGeom* geom, bool update, bool adjust);
    virtual void AttachGeom(ZGEOM* geom, bool update, bool adjust);
    virtual void DetachGeom(ZBaseGeom* geom, bool update);
    virtual ZGEOM* CreateGeom(const char* name, const char* type, bool update, bool adjust);
    virtual ZGEOM* CreateResourceGeom(const char* name, unsigned int id, unsigned int type, bool update, bool adjust);
    virtual void RecurGetNextGroup(const ZBaseGeom** p) const;
    virtual void RecurGetNextExclRoom(const ZBaseGeom**) const;
    virtual void SetGroupControl(unsigned int lAddBits, unsigned int lRemBits);
    virtual unsigned int GroupControl() const;
    virtual void ResetGroupPosition(bool reset);
    virtual ZBaseGeom** GetStaticLights(ZBaseGeom**, ZBaseGeom**);
    virtual bool CopyResetGroupData(DBLK* block);
    virtual void CalcCenSizeRecur();
    virtual void GetCenSizeRecur(float* center, float* size, bool visibleOnly);
    virtual ZGEOM* FindMaskGeom(const char* name, int mask) const;

    float m_size[3];
    float m_center[3];
    unsigned int m_groupControl;
    int m_unknown_0034;
    // CreateGeoms copies SCompiledGeom::lWorldFileId. SLUS uses
    // signed stream operators for the corresponding group field.
    int m_worldFileId;
    float m_overrideNearFar[2];
    REFTAB* m_bounds;
    unsigned int m_lightList;
    unsigned int m_count;
    ZBaseGeom* m_first;
    ZBaseGeom* m_last;
    float m_pfResMultiplier;
};
#pragma pack(pop)

#endif
