#ifndef REH2_ZCUBEGRID_H
#define REH2_ZCUBEGRID_H

#include "engine/geomsbase/zstdobj.h"

// PS2 zcubegrid.cpp identifies ZSubBox. Field names are provisional.
class ZCubeGrid : public ZSTDOBJ
{
public:
    ZCubeGrid(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZCubeGrid();
    virtual void CalcCenSize();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);

    struct ZSubBox
    {
        enum { Disabled = 0x80 };
        enum { NegativeX, PositiveX, NegativeY, PositiveY, NegativeZ, PositiveZ };

        unsigned short index;
        unsigned short flags;
        unsigned short neighbors[6];
        V3 center;
        V3 corners[8];
    };

    void GetBoxTriangles(float* output, const ZSubBox* box) const;
    unsigned int GetOneWayDisabledBoxTriangles(float* output, const ZSubBox* box) const;
    void GetThetrasFromSubBox(float* output, const ZSubBox* box) const;
    bool CheckPointInsideThetra(const float* point, const float* tetra) const;
    bool CheckPointInsideSubBox(const float* point, const ZSubBox* box) const;
    unsigned int GetDisabledTrianglesWithinDistance(float* output, unsigned int capacity,
        float* value, const float* point, float distance) const;
    void Draw3Lines(ZRender* render, const float* a, const float* b, const float* c,
        const float* d, const float* matrix, const float* position);
    void DrawLine(ZRender* render, const float* a, const float* b, const float* matrix, const float* position);
    void CopyTriangle(float* output, const float* a, const float* b, const float* c) const;
    ZSubBox* GetSubBoxFromIndex(unsigned int index) const;

protected:
    V3 m_size;
    V3 m_center;
    V3 m_step;
    ZSubBox* m_boxes;
    unsigned int m_count;
};

#endif
