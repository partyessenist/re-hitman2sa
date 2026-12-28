#include "syscom.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/reftab.h"

ZSysCom::ZSysCom()
{
    m_systemID = 0x4d2;
    m_timeData = 0;
    m_collectTime = false;
}

ZSysCom::~ZSysCom()
{
}

void ZSysCom::Free()
{
    if (m_timeData)
        delete m_timeData;
    m_timeData = 0;
}
