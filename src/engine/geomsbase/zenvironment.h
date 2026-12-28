#ifndef REH2_ZENVIRONMENT_H
#define REH2_ZENVIRONMENT_H

#include "zlight.h"

class ZENVIRONMENT : public ZLIGHT
{
public:
    enum { TypeID = 0x80000d };

    // Names from ZEnvironmentParameters, values from CopyDataBlock.
    enum
    {
        AmbientEnable = 0x1000,
        FogEnable = 0x2000,
        CharacterLight = 0x4000,
        CharacterShadow = 0x8000
    };

    ZENVIRONMENT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZENVIRONMENT();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void ClassInit();
    virtual bool DisableParentBoundAdjust();
    virtual void CalcCenSize();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void SetMultiplier(float value);

    ZENVIRONMENT* m_characterLight;
    ZENVIRONMENT* m_characterShadow;
};

#endif
