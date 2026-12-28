#ifndef REH2_SYS_COM_WINTEL_H
#define REH2_SYS_COM_WINTEL_H

#include "engine/system/syscom.h"

class STRREFTAB;
struct HWND__;

// The Windows subclass name and final formatting slot are provisional.
#pragma pack(push, 1)
class ZSysComWin : public ZSysCom
{
public:
    ZSysComWin();
    virtual ~ZSysComWin();
    virtual int __cdecl SPrintF(char* buffer, const char* format, ...);
    virtual void Free();
    virtual void Init(void* window);
    virtual void SendZSystemMessage(int first, int second, bool flags);
    virtual int DecodeZSystemMessage(unsigned int message, unsigned int first, long second);
    virtual ZSysCom* SetFileAndLine(char* file, int line);
    virtual void __cdecl MKeyExit(const char* format, ...);
    virtual void __cdecl DataToDebug(char* format, ...);
    virtual void __cdecl UPrintF(const char* format, ...);
    virtual void __cdecl UPrintFOnce(const char* format, ...);
    virtual void __cdecl UPrintFAlways(const char* format, ...);
    virtual void __cdecl UPrintC(const char* format, ...);
    virtual void SendTimeData();
    virtual void RemoveTimeData();
    void ResetPrinting() { m_printing = false; }
    virtual int Format(char* buffer, const char* format, char* args);

private:
    // UPrintF reloads this flag on each iteration of its wait loop.
    volatile bool m_printing;
    bool m_studioDebug;
    int m_optionTries;
    char* m_file;
    int m_line;
    HWND__* m_window;
    HWND__* m_debugWindow;
    STRREFTAB* m_printed;
};
#pragma pack(pop)

#endif
