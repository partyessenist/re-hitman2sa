#include "syscomwintel.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/console.h"
#include "engine/zstdlib/strreftab.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zgeom.h"
#include <windows.h>
#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>

static inline void AppendNewline(char* buffer)
{
    if (!buffer[0])
        strcat(buffer, "\n");
    else if (buffer[strlen(buffer) - 1] != '\n')
        strcat(buffer, "\n");
}

ZSysComWin::ZSysComWin()
{
    m_printed = 0;
    m_printing = false;
    m_file = 0;
    m_line = 0;
    m_initialized = false;
    m_studioDebug = false;
    m_optionTries = 10;
    m_debugWindow = 0;
    m_message = RegisterWindowMessageA("ZSystemMessage");
    g_pSysCom = this;
}

ZSysComWin::~ZSysComWin()
{
    SendZSystemMessage(10, 0, false);
    g_pSysCom = 0;
}

void ZSysComWin::Free()
{
    if (m_printed)
        delete m_printed;
    ZSysCom::Free();
}

void ZSysComWin::Init(void* window)
{
    HWND hwnd = static_cast<HWND>(window);
    m_window = hwnd;
    SendZSystemMessage(9, reinterpret_cast<int>(hwnd), false);
    static const char debugWindow[] = "ZDebug";
    if (FindWindowA(0, debugWindow))
    {
        MSG msg;
        for (int i = 0; i < 200; ++i)
        {
            while (PeekMessageA(&msg, hwnd, 0, 0, PM_NOREMOVE) && GetMessageA(&msg, hwnd, 0, 0))
            {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
            if (m_debugWindow)
                break;
            Sleep(5);
        }
    }
    m_initialized = true;
}

ZSysCom* ZSysComWin::SetFileAndLine(char* file, int line)
{
    m_file = file;
    m_line = line;
    return this;
}

void __cdecl ZSysComWin::MKeyExit(const char* format, ...)
{
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);
    g_pSysInterface->CloseAllWindows();
    MessageBoxA(0, buffer, "Fatal error", MB_ICONERROR | MB_TOPMOST);
    exit(-1);
}

int ZSysComWin::Format(char* buffer, const char* format, char* args)
{
    char* out = buffer;
    const char* p = format;
    const char* start = format;
    int count = 0;
    while (*p)
    {
        if (*p == '%')
        {
            if (p[1] == '%')
            {
                p += 2;
                continue;
            }
            bool reading = true;
            const char* next = p + 1;
            bool dot = false;
            int rows = 0;
            int cols = 0;
            while (reading)
            {
                switch (*next)
                {
                case '0':
                case '1':
                case '2':
                case '3':
                case '4':
                case '5':
                case '6':
                case '7':
                case '8':
                case '9':
                    if (dot)
                        rows = rows * 10 + *next - '0';
                    else
                        cols = cols * 10 + *next - '0';
                    break;
                case '.':
                    if (dot)
                        reading = false;
                    else
                        dot = true;
                    break;
                // %v defaults to one three-component vector. %r.cv prints r rows of c floats.
                case 'v':
                {
                    if (dot)
                    {
                        int temp = rows;
                        rows = cols;
                        cols = temp;
                    }
                    char* text = static_cast<char*>(_alloca(p - start + 1));
                    memcpy(text, start, p - start);
                    text[p - start] = 0;
                    out += vsprintf(out, text, args);
                    const float* values = reinterpret_cast<const float**>(args)[count];
                    args += (count + 1) * 4;
                    if (!rows)
                        rows = 1;
                    if (!cols)
                        cols = 3;
                    for (; rows > 0; --rows)
                    {
                        *out++ = '[';
                        for (int j = cols; j > 0; --j)
                        {
                            out += sprintf(out, "% 8f", *values++);
                            if (j > 1)
                                *out++ = ',';
                        }
                        *out++ = ']';
                    }
                    *out = 0;
                    start = next + 1;
                    count = -1;
                    p = next;
                    reading = false;
                    break;
                }
                case 'f':
                    ++count; // A promoted float takes a second argument word.
                    // Fall through.
                default:
                    reading = false;
                    break;
                }
                ++next;
            }
            ++count;
        }
        ++p;
    }
    return out - buffer + vsprintf(out, start, args);
}

int __cdecl ZSysComWin::SPrintF(char* buffer, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    int result = Format(buffer, format, args);
    va_end(args);
    return result;
}

static inline void PrintStandardOutput(char* buffer)
{
    printf(buffer);
    fflush(stdout);
}

static inline void SendPrintWindow(HWND window, char* buffer)
{
    COPYDATASTRUCT data;
    data.dwData = 0;
    data.cbData = strlen(buffer) + 1;
    data.lpData = buffer;
    SendMessageA(window, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&data));
}

void __cdecl ZSysComWin::UPrintF(const char* format, ...)
{
    if (!m_initialized)
        return;

    if (m_optionTries)
    {
        --m_optionTries;
        m_studioDebug = false;
        char* value;
        if (g_pSysInterface && g_pSysInterface->GetOption("VStudioDebug", &value))
        {
            m_studioDebug = true;
            m_optionTries = 0;
        }
    }

    while (m_printing)
        ;
    m_printing = true;
    char buffer[8192];
    SPrintF(buffer, "(%s:%d)", m_file, m_line);
    int length = strlen(buffer);
    if (length + strlen(format) < sizeof(buffer))
    {
        va_list args;
        va_start(args, format);
        Format(buffer + length, format, args);
        va_end(args);
    }
    else
        strcpy(buffer + length, "[Message too long]");
    if (buffer[length] == '(')
        strcpy(buffer, buffer + length);
    AppendNewline(buffer);
    if (g_pSysMem && g_pSysMem->m_printToOverlay &&
        g_pSysInterface && g_pSysInterface->GetConsole())
        g_pSysInterface->GetConsole()->Print(buffer);
    if (m_debugWindow)
    {
        SendPrintWindow(m_debugWindow, buffer);
    }
    else if (m_studioDebug)
        OutputDebugStringA(buffer + length);
    else
    {
        PrintStandardOutput(buffer);
    }
    m_printing = false;
}

void __cdecl ZSysComWin::UPrintFOnce(const char* format, ...)
{
    if (m_initialized)
    {
        if (!m_printed)
            m_printed = new STRREFTAB(32, 0);
        char buffer[4096];
        SPrintF(buffer, "(%s:%d)", m_file, m_line);
        int length = strlen(buffer);
        va_list args;
        va_start(args, format);
        vsprintf(buffer + length, format, args);
        va_end(args);
        if (buffer[length] == '(')
            strcpy(buffer, buffer + length);
        if (m_printed->AddStr(buffer))
            UPrintF(buffer);
    }
}

void __cdecl ZSysComWin::UPrintC(const char* format, ...)
{
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);
    AppendNewline(buffer);
    if (g_pSysInterface && g_pSysInterface->GetConsole())
        g_pSysInterface->GetConsole()->Print(buffer);
}

#if defined(REH2_PROBE_PRINT_WINDOW) || defined(REH2_PROBE_PRINT_ALWAYS)
void __cdecl ZSysComWin::UPrintFAlways(const char* format, ...)
{
    if (m_printing)
        return;
    while (m_printing)
        ;
    m_printing = true;
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);
    AppendNewline(buffer);
    // The retail build always sends WM_COPYDATA, even for a null window.
#ifdef REH2_PROBE_PRINT_WINDOW
    // The earlier Windows build tests the handle here. Retail has two NOPs.
    if (m_debugWindow)
#endif
    {
        SendPrintWindow(m_debugWindow, buffer);
        m_printing = false;
        return;
    }

    // Unreachable in retail. The continuation at 0x40d2c3 survives in the EXE.
    PrintStandardOutput(buffer);
    static char title[] = "ZSystem Default Output";
    MessageBoxA(0, buffer, title, MB_TOPMOST);
    m_printing = false;
}
#else
// The symbol names the same pooled "\n" that AppendNewline uses.
// VC6 cannot spell a compiler-generated string name in inline assembly.
extern "C" const char g_sysComNewline[];

// The two C++ controls above give the Windows delivery behavior or
// the two-path layout. Only the latter keeps the fallback and the
// common busy return. Check all nine operands against that build.

// Inline gives the writable title its own COMDAT beside the other messages.
inline __declspec(naked) void __cdecl ZSysComWin::UPrintFAlways(const char* format, ...)
{
    static char title[] = "ZSystem Default Output";
    enum { MessageSize = 1024, WorkSize = MessageSize + sizeof(COPYDATASTRUCT),
           Packet = 2 * sizeof(void*), Message = Packet + sizeof(COPYDATASTRUCT) };
    __asm {
        sub esp, WorkSize
        push esi
        mov esi, [esp + WorkSize + 8]
        mov al, [esi]ZSysComWin.m_printing
        test al, al
        push edi
        jnz done
        align 16
    waitForPrint:
        mov al, [esi]ZSysComWin.m_printing
        test al, al
        jnz waitForPrint

        // cdecl stack after both saves: return, this, format, arguments.
        mov ecx, [esp + WorkSize + 16]
        lea eax, [esp + WorkSize + 20]
        push eax
        push ecx
        lea edx, [esp + Message + 8]
        push edx
        mov [esi]ZSysComWin.m_printing, 1
        call vsprintf

        // AppendNewline, including the empty-message case.
        mov al, [esp + Message + 12]
        add esp, 12
        or ecx, -1
        test al, al
        lea edi, [esp + Message]
        jnz checkNewline
        xor eax, eax
        repne scasb
        mov ax, word ptr [g_sysComNewline]
        mov [edi - 1], ax
        jmp sendWindow
    checkNewline:
        xor eax, eax
        repne scasb
        not ecx
        mov al, [esp + ecx + Message - 2]
        dec ecx
        cmp al, 10
        je sendWindow
        or ecx, -1
        lea edi, [esp + Message]
        xor eax, eax
        repne scasb
        mov cx, word ptr [g_sysComNewline]
        mov [edi - 1], cx
    sendWindow:
        mov edx, [esi]ZSysComWin.m_debugWindow
        test edx, edx
        // Windows falls through here even with a null HWND. These
        // two instructions occupy the JE in the C++ window control.
        nop
        nop
        xor eax, eax
        lea edi, [esp + Message]
        mov ecx, -1
        repne scasb
        not ecx
        mov [esp + Packet]COPYDATASTRUCT.cbData, ecx
        lea ecx, [esp + Packet]
        push ecx
        push 0
        push WM_COPYDATA
        lea eax, [esp + Message + 12]
        push edx
        mov [esp + Packet + 16]COPYDATASTRUCT.dwData, 0
        mov [esp + Packet + 16]COPYDATASTRUCT.lpData, eax
        call dword ptr [SendMessageA]
        pop edi
        mov [esi]ZSysComWin.m_printing, 0
        pop esi
        add esp, WorkSize
        ret

    // Only the shared epilogue at done is reachable from the busy test.
    fallback:
        lea edx, [esp + Message]
        push edx
        call printf
        push offset _iob + SIZE FILE
        call fflush
        add esp, 8
        push MB_TOPMOST
        push offset title
        lea eax, [esp + Message + 8]
        push eax
        push 0
        call dword ptr [MessageBoxA]
        mov [esi]ZSysComWin.m_printing, 0
    done:
        pop edi
        pop esi
        add esp, WorkSize
        ret
    }
}
#endif

void __cdecl ZSysComWin::DataToDebug(char* format, ...)
{
    if (m_debugWindow)
    {
        char buffer[1024];
        va_list args;
        va_start(args, format);
        vsprintf(buffer, format, args);
        va_end(args);
        if (*buffer)
        {
            ATOM atom = GlobalAddAtomA(buffer);
            if (atom)
                SendZSystemMessage(12, atom, false);
        }
    }
}

void ZSysComWin::SendZSystemMessage(int first, int second, bool flags)
{
    if (flags)
    {
        if (m_debugWindow)
            SendMessageA(0, m_message, (m_systemID << 8) + first, second);
    }
    else
    {
        PostMessageA(m_debugWindow ? m_debugWindow : HWND_BROADCAST,
                     m_message, (m_systemID << 8) + first, second);
    }
}

int ZSysComWin::DecodeZSystemMessage(unsigned int message, unsigned int first, long second)
{
    if (!(first >> 8) || (first >> 8) == m_systemID)
    {
        switch (first & 0xff)
        {
        case 6:
            if (!m_timeData)
            {
                m_timeData = new LINKREFTAB(128, 5);
                ++g_pSysInterface->m_activationCount;
            }
            m_collectTime = true;
            break;
        case 2:
            if (!m_debugWindow)
                m_debugWindow = reinterpret_cast<HWND>(second);
            break;
        case 3:
            if (!m_debugWindow)
            {
                m_debugWindow = reinterpret_cast<HWND>(second);
                SendZSystemMessage(8, reinterpret_cast<int>(m_window), false);
            }
            break;
        case 4:
            if (m_debugWindow == reinterpret_cast<HWND>(second))
                m_debugWindow = 0;
            // Fall through.
        case 7:
            if (m_timeData)
            {
                RemoveTimeData();
                --g_pSysInterface->m_activationCount;
            }
            m_collectTime = false;
            break;
        case 5:
            if (second)
            {
                char setting[256];
                if (m_initialized)
                    GlobalGetAtomNameA(second, setting, 255);
                GlobalDeleteAtom(second);
            }
            else
                g_pSysCom->UPrintFAlways("ZSM_DOSETTING: Didn't get any string\n");
            break;
        }
    }
    return 0;
}

struct TimeDataMessage
{
    unsigned int event;
    int type;
    float time;
    char text[1002];
};

void ZSysComWin::SendTimeData()
{
    if (!static_cast<ZSysComWin*>(g_pSysCom)->m_timeData)
        return;
    if (m_collectTime)
    {
        float scale = 1.0f / (g_pSysInterface->m_tickRate * (1.0f / 60.0f));
        if (m_timeData)
        {
            RefRun run;
            m_timeData->RunInitNxtRef(&run);
            CTimeData* data;
            while ((data = reinterpret_cast<CTimeData*>(m_timeData->RunNxtRefPtr(&run))) != 0)
            {
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(data->m_rGeom);
                if (data->m_lCurTime)
                    data->m_lTimeout = 0;
                else
                    ++data->m_lTimeout;
                bool remove = data->m_lTimeout > 100 || !geom;
                if (data->m_rEvent)
                {
                    ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(data->m_rEvent));
                    if (!remove)
                    {
                        if (!event)
                            remove = true;
                    }
                    else
                    {
                        if (event)
                            event->m_event.m_timeData = 0;
                        remove = true;
                    }
                }
                if (remove)
                {
                    SendZSystemMessage(21, data->m_rEvent, false);
                    m_timeData->RunDelRef(&run);
                }
                else
                {
                    MYSTR name = geom->CalcTotalName(true);
                    TimeDataMessage storage;
                    // VC6 preserves the separate string terminator stores through this pointer.
                    TimeDataMessage* message = &storage;
                    message->event = data->m_rEvent;
                    message->type = data->m_lCurType;
                    message->time = data->m_lCurTime * scale;
                    int first = strlen(name) + 1;
                    int second = strlen(data->m_pTimerName) + 1;
                    while (first + second > 1000)
                    {
                        first >>= 1;
                        second >>= 1;
                    }
                    // The Windows sender writes the second name over the first extra NUL.
                    memcpy(message->text, name, first);
                    message->text[first] = 0;
                    memcpy(message->text + first, data->m_pTimerName, second);
                    message->text[first + second] = 0;
                    COPYDATASTRUCT packet;
                    packet.dwData = 2;
                    const int length = first + second + offsetof(TimeDataMessage, text) + 2;
                    packet.cbData = length;
                    packet.lpData = message;
                    SendMessageA(m_debugWindow, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&packet));
                    data->m_lCurTime = 0;
                }
            }
        }
    }
    SendZSystemMessage(22, 0, false);
    m_collectTime = false;
}

void ZSysComWin::RemoveTimeData()
{
    if (m_timeData)
    {
        RefRun run;
        m_timeData->RunInitNxtRef(&run);
        CTimeData* data;
        while ((data = reinterpret_cast<CTimeData*>(m_timeData->RunNxtRefPtr(&run))) != 0)
        {
            if (data->m_rEvent)
            {
                ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(data->m_rEvent));
                if (event)
                    event->m_event.m_timeData = 0;
                SendZSystemMessage(21, data->m_rEvent, false);
            }
        }
        m_timeData->Clear();
        delete m_timeData;
        m_timeData = 0;
    }
    if (m_collectTime)
    {
        SendZSystemMessage(22, 0, false);
        m_collectTime = false;
    }
}
