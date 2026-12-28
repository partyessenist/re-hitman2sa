#ifndef REH2_ZMATERIALDESCRIPTOR_H
#define REH2_ZMATERIALDESCRIPTOR_H

#include "zstdobj.h"

class ZMaterialDesc : public ZSTDOBJ
{
public:
    enum { TypeID = 0x2000f0 };
    enum { Water = 180 }; // Texture type ID in the packed Water descriptor.

    ZMaterialDesc(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZMaterialDesc();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void RegisterDescriptor();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    // The earlier descriptor names the first eight DBLK fields. Release
    // adds optional foot dust and its rate. BulletHole is a geometry
    // reference, distinct from the mark index assigned by ZProjectMarks.
    REF m_debrisEnter;
    REF m_debrisExit;
    REF m_bulletHole;
    REF m_footPrint; // Asphalt_Foot_Dust on Asphalt, otherwise null.
    REF m_footDust;
    unsigned int m_dustRate;
    unsigned int m_groundMaterial;
    int m_solidType; // Earlier selector runs from SOLID_IMPENETRATABLE to SOLID_HARD.
    float m_holeSize;
    unsigned int m_textureTypeId;
    unsigned int m_bulletMark;
};

#endif
