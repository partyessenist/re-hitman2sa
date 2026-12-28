#ifndef REH2_ZPICOBJ_H
#define REH2_ZPICOBJ_H

#include "zstdobj.h"

#pragma pack(push, 1)
class ZPICOBJ : public ZSTDOBJ
{
public:
    enum { TypeID = 0x200011 };

    ZPICOBJ(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZPICOBJ();
    virtual void CopyDataBlock(DBLK*);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    // Pixel return types are provisional. ReadPixel folds with zero returns.
    virtual int ReadPixel(const float*, int*);
    virtual int ReadGlobalPixel(const float*, int*);
    virtual void SetDrawScale(const float*);
    virtual unsigned int InterpolateColor32(unsigned int, unsigned int, float);
    virtual int GetSysMemPixInterpolated(const float*, int, int*);
    virtual void ReadIndex4(unsigned char*, int, int, int, unsigned char*, unsigned char*, unsigned char*, unsigned char*);

    float m_drawScale[3];
    int m_unknown_0024;
    int m_unknown_0028;
    bool m_flagA;
    bool m_flagB;
    bool m_packed;
    int m_maxColor;
    REFTAB* m_sysMem;
};
#pragma pack(pop)

#endif
