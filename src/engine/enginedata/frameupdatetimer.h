#ifndef REH2_FRAME_UPDATE_TIMER_H
#define REH2_FRAME_UPDATE_TIMER_H

#include "engine/system/syscom.h"
#include "engine/zstdlib/reftab.h"
#include <string.h>

class ZEventBase;
class ZGEOM;
class CConsoleCommand;

// Provisional Windows type. The "calls" command binds the float at +0x10.
class FrameUpdateTimer
{
public:
    FrameUpdateTimer();
    ~FrameUpdateTimer();
    void Register();
    // The Windows main loop brackets timed updates with these folded calls.
    void BeginFrame();
    void EndFrame();
    void Start(const char* label);
    void Stop(const char* label);
    void EventFrameUpdate(ZEventBase* event);
    void ClassFrameUpdate(ZGEOM* owner, ZEventBase* event);
    void EventTimeUpdate(ZEventBase* event);
    void ClassTimeUpdate(ZGEOM* owner);
    static void RecordClassTime(ZGEOM* owner, ZEventBase* event, int type, __int64 elapsed);

    static void AllocateTimeData(CTimeData*& timer)
    {
        // Add returns the word after the reference. The first field of
        // CTimeData occupies the reference slot itself.
        REF* payload = g_pSysCom->m_timeData->Add(0);
        timer = reinterpret_cast<CTimeData*>(payload - 1);
        memset(timer, 0, sizeof(CTimeData));
    }

private:
    unsigned int m_frame;
    unsigned int m_count;
    __int64 m_ticks;
    float m_mode;
    CConsoleCommand* m_command;
};

extern FrameUpdateTimer g_frameTimer;

#endif
