#include "timeslicing.h"

bool STimeSliceControl::Enable(bool enabled)
{
    bool previous = m_enabled;
    m_enabled = enabled;
    return previous;
}

STimeSliceControl::STimeSliceControl(unsigned int duration, unsigned int limit)
{
    m_duration = duration;
    m_limit = limit;
    Reset();
    m_enabled = true;
}

void STimeSliceControl::Reset()
{
    m_count = 0;
    SetStartTime();
}

void STimeSliceControl::SetStartTime()
{
    m_start = (unsigned int)g_pSysInterface->TimeStampCounter("Z:\\code\\engine\\pathfinder\\timeslicing.cpp", 35);
}

CContext::CContext(STimeSliceControl* control)
{
    m_control = control;
    m_step = 0;
    m_done = false;
}

const char* CContext::szDefaultTimeSliceName = "DefaultTimeSliceName";
