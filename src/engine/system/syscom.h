#ifndef REH2_Z_SYS_COM_H
#define REH2_Z_SYS_COM_H

#include "engine/target.h"
#include "engine/ref.h"

class REFTAB;
// PS2 zstdlib STABS type 302 and the Windows LINKREFTAB(128, 5) stride.
struct CTimeData
{
    int m_lCurTime;
    int m_lCurType;
    REF m_rGeom;
    REF m_rEvent;
    const char* m_pTimerName;
    int m_lTimeout;
};

#pragma pack(push, 1)
class ZSysCom
{
public:
    ZSysCom();
    virtual int __cdecl SPrintF(char* buffer, const char* format, ...) = 0;
    virtual ~ZSysCom();
    virtual void Free();
    virtual unsigned int GetZSystemID() { return m_systemID; }
    virtual unsigned int GetZSystemMessage() { return m_message; }
    virtual void Init(void* window) = 0;
    virtual void SendZSystemMessage(int first, int second, bool flags) = 0;
    virtual int DecodeZSystemMessage(unsigned int message, unsigned int first, long second) = 0;
    virtual ZSysCom* SetFileAndLine(char* file, int line) = 0;
    virtual void __cdecl MKeyExit(const char* format, ...) = 0;
    virtual void __cdecl DataToDebug(char* format, ...) = 0;
    virtual void __cdecl UPrintF(const char* format, ...) = 0;
    virtual void __cdecl UPrintFOnce(const char* format, ...) = 0;
    virtual void __cdecl UPrintFAlways(const char* format, ...) = 0;
    virtual void __cdecl UPrintC(const char* format, ...) = 0;
    virtual void SendTimeData() = 0;

protected:
    friend class ZEventBase;
    friend class FrameUpdateTimer;
    friend class ZEngineDataBase;
    unsigned int m_message;
    unsigned int m_systemID;
    REFTAB* m_timeData;
    bool m_initialized;
    bool m_collectTime;
};
#pragma pack(pop)

extern REH2_GAME_IMPORT ZSysCom* g_pSysCom;

#endif
