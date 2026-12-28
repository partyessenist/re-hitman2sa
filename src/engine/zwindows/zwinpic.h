#ifndef REH2_ZWINPIC_H
#define REH2_ZWINPIC_H

#include "engine/zwindows/interface.h"

class ZWINPIC : public ZWINOBJ
{
public:
    enum { TypeID = 0x200046 };

    ZWINPIC(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void CopyDataBlock(DBLK* block);
    void ConvertIndicesToPtrs();
    virtual void SaveGeometry(ZSaveGame* save);
    virtual void LoadGeometry(ZLoadGame* load);
};

#endif
