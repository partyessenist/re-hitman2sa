#ifndef REH2_ZGATE_H
#define REH2_ZGATE_H

#include "zstdobj.h"

#pragma pack(push, 1)
class ZGATE : public ZSTDOBJ
{
public:
    enum { TypeID = 0x200015 };
    ZGATE(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZGATE();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Draw(ZRender* render, ZCAMERA*, const float* matrix, const float* position);
    virtual void CopyData(const ZGEOM* source);
    virtual void CopyDataBlock(DBLK* block);
    virtual eGlobalTreeType GetBoundTreeType();
    virtual void CalcCenSize();

    virtual float CalcGateSize();
    virtual void LinkToOtherGates();
    virtual void LinkGate(unsigned int ref);
    virtual void RemoveGate(unsigned int ref);
    virtual void Close();
    virtual void Open();
    virtual REFTAB* GetGates();
    virtual bool IsOpen();
    virtual void PFEnableGate(bool enable) { m_pfEnabled = enable; }
    virtual bool IsPFEnabled() { return m_pfEnabled; }
    virtual bool IsPFExtendFloor() { return m_pfExtendFloor; }
    virtual const float* GetVertices() const { return m_vertices; }
    virtual void SetSoundGraphId(unsigned int id);

    void GetVerticesFromPrim();
    void GetRootNormal(float* normal);

private:
    friend class ZFastBoxColi1;
    friend class CDoorBase;
    friend class ZOpeningBase;
    friend class ZSoundGraph;
    friend class ZCAMERA;
    friend class ZPathfinder3;
    void SetOpen(bool open);

    bool m_useSphereTest;
    float m_vertices[12]; // Four XYZ triples.
    REFTAB* m_gates;
    float m_linkHalfExtent;
    bool m_open;
    bool m_useCollisionQuad;
    unsigned int m_soundGraphId;
    bool m_pfEnabled;
    bool m_pfExtendFloor;
};
#pragma pack(pop)

#endif
