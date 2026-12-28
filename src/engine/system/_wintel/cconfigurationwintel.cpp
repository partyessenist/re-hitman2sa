#include "cconfigurationwintel.h"
#include "engine/system/_wintel/sysinterfacewintel.h"

#include <stdlib.h>

CConfigurationWin::CConfigurationWin()
{
    m_newline = "\r\n";
}

void CConfigurationWin::Load()
{
    CConfiguration::Load();
    m_numSoundBuffers = 16;
    m_useEAX = true;
    char* value;
    if (g_pSysInterface->GetOption("UseEAX", &value))
        m_useEAX = atoi(value) != 0;
    if (g_pSysInterface->GetOption("NumSoundBuffers", &value))
        m_numSoundBuffers = atoi(value);
}

bool CConfigurationWin::Save()
{
    bool saved = CConfiguration::Save();
    saved &= static_cast<ZSysInterfaceWin*>(g_pSysInterface)->SaveOptions();
    return saved;
}

void CConfigurationWin::SetUseEAX(bool use)
{
    if (m_useEAX != use)
    {
        m_useEAX = use;
        SetGenericOptionValue("UseEAX", use);
    }
}

void CConfigurationWin::SetNumSoundBuffers(int count)
{
    if (m_numSoundBuffers != count)
    {
        m_numSoundBuffers = count;
        SetGenericOptionValue("NumSoundBuffers", count);
    }
}
