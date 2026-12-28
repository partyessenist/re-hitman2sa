#ifndef REH2_CCONFIGURATIONWINTEL_H
#define REH2_CCONFIGURATIONWINTEL_H

#include "engine/system/cconfiguration.h"

// Provisional Windows counterpart of the platform configuration subclass.
#pragma pack(push, 1)
class CConfigurationWin : public CConfiguration
{
public:
    CConfigurationWin();
    virtual void Load();
    virtual bool Save();
    void SetUseEAX(bool use);
    void SetNumSoundBuffers(int count);

    int m_numSoundBuffers;
    bool m_useEAX;
};
#pragma pack(pop)

#endif
