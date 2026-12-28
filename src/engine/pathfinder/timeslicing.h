#ifndef REH2_TIMESLICING_H
#define REH2_TIMESLICING_H

#include "engine/system/sysinterface.h"

#pragma pack(push, 1)
struct STimeSliceControl
{
    STimeSliceControl(unsigned int duration, unsigned int limit);
    bool Enable(bool enabled);
    void Reset();
    void SetStartTime();

    unsigned int m_start;
    unsigned int m_duration;
    unsigned int m_limit;
    unsigned int m_count;
    bool m_enabled;
};

class CContext
{
public:
    static const char* szDefaultTimeSliceName;

    explicit CContext(STimeSliceControl* control);

    void End();

    void Begin()
    {
        m_next = 0;
        if (m_done)
        {
            m_done = false;
            m_step = 0;
        }
    }

    bool BeginTimeSlice()
    {
        unsigned int next = m_next++;
        return !m_control || !m_control->m_enabled || (!m_done && next == m_step);
    }

    bool isTimeUp()
    {
        if (!m_control || !m_control->m_enabled)
            return false;
        unsigned int now = (unsigned int)g_pSysInterface->TimeStampCounter("Z:\\code\\engine\\pathfinder\\timeslicing.h", 61);
        unsigned int elapsed = now - m_control->m_start;
        bool expired = elapsed > m_control->m_duration;
        if (expired)
            m_control->m_start = now;
        if (m_control->m_count >= m_control->m_limit)
            return false;
        return expired;
    }

    bool EndTimeSlice();

    char m_name[0x44];
    STimeSliceControl* m_control;
    bool m_done;
    unsigned int m_step;
    unsigned int m_next;
};
#pragma pack(pop)

// A direct finish inlines the timer. Wrapped checks inside the fine
// search keep an out-of-line call to isTimeUp.
#pragma inline_depth(2)
inline bool CContext::EndTimeSlice()
{
    bool expired = isTimeUp();
    if (expired)
        ++m_control->m_count;
    ++m_step;
    return expired;
}

inline void CContext::End()
{
    isTimeUp();
    m_done = true;
}
#pragma inline_depth()

#endif
