#ifndef REH2_SAVECOLI_H
#define REH2_SAVECOLI_H

#include "engine/zstdlib/extpolymath.h"

class ZSaveGame;
class ZLoadGame;

#pragma pack(push, 1)
class CSaveColi
{
public:
    CSaveColi();
    bool Save(ZSaveGame* game);
    bool Load(ZLoadGame* game);
    void Load2();
    bool CheckCollision();

    // The first record is passed as a COLI*. Its original declaration
    // as a member or base is unresolved.
    COLI m_coli;
    bool m_flag;
};
#pragma pack(pop)

#endif
