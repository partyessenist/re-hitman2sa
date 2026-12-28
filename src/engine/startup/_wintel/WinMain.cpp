#include "engine/system/sysfile.h"
#include "engine/system/sysinput.h"
#include "engine/system/_wintel/sysmemwintel.h"
#include "engine/system/_wintel/syscomwintel.h"
#include "engine/system/_wintel/sysinterfacewintel.h"
#include "engine/system/progressbar_inline.h"
#include "engine/zstdlib/dllbase.h"
#include <signal.h>
#include <string.h>
#define STRICT
#include "engine/startup/_wintel/StackTrace.h"
#include "modules.h"
#include <stdarg.h>

HINSTANCE g_moduleInstance;

bool FUN_00401000();
bool CheckInstallDirectory();

void ShutdownOnSignal(int)
{
    if (g_pSysInterface->m_module)
        g_pSysInterface->m_module->CrashFree();
    if (g_pSysInterface->m_renderDll)
        g_pSysInterface->m_renderDll->CrashFree();
    if (g_pSysInput)
        g_pSysInput->Shutdown();
}

void __fastcall InitializeSystem(HINSTANCE__* instance)
{
    new ZSysComWin;
    new ZSysMemWin(0, -1, 0);
    new ZSysFileWin;
    new ZSysInterfaceWin(instance);
    new ZSysInputWin();

    g_pSysCom->Init(g_pSysInterface->m_window);
    g_pSysInterface->Init();
}

void ShutdownSystem()
{
    if (g_pSysInput != 0)
    {
        delete g_pSysInput;
    }
    if (g_pSysInterface != 0)
    {
        delete g_pSysInterface;
    }
    if (g_pSysFile != 0)
    {
        delete g_pSysFile;
    }
    g_pSysCom->Free();
    if (g_pSysMem != 0)
    {
        delete g_pSysMem;
    }
    g_pSysMem = 0;
    if (g_pSysCom != 0)
    {
        delete g_pSysCom;
    }
}

int __fastcall RunWinMain(HINSTANCE instance, HINSTANCE previous, LPSTR cmdLine, int show)
{
    CreateMutexA(0, FALSE, "Hitboy");
    if (GetLastError() == ERROR_ALREADY_EXISTS)
        return 0;

    g_moduleInstance = instance;
    signal(SIGFPE, ShutdownOnSignal);
    signal(SIGABRT, ShutdownOnSignal);
    signal(SIGILL, ShutdownOnSignal);
    signal(SIGSEGV, ShutdownOnSignal);

    InitializeSystem(instance);
    MYSTR command;
    if (!FUN_00401000())
    {
        ShutdownSystem();
        return 1;
    }

    if (strchr(cmdLine, '@'))
        command = cmdLine;
    else
    {
        char file[MAX_PATH];
        GetModuleFileNameA(instance, file, sizeof(file));
        strcpy(file + strlen(file) - 4, ".ini");
        HANDLE handle = CreateFileA(file, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                    0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
        if (handle != INVALID_HANDLE_VALUE)
        {
            CloseHandle(handle);
            command = "@\"";
            command += file;
            command += "\" ";
            command += cmdLine;
        }
        else
        {
            command = file;
            char* slash = strrchr(command, '\\');
            if (slash)
                slash[1] = 0;
            else
                command = "";
            command += "main.ini";
            handle = CreateFileA(command, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
            if (handle != INVALID_HANDLE_VALUE)
            {
                command = MYSTR("@\"") + command + "\" ";
                command += cmdLine;
            }
            else
            {
                command = "@main.ini ";
                command += cmdLine;
            }
        }
    }

    if (!CheckInstallDirectory())
    {
        ShutdownSystem();
        return 1;
    }

    SetDefaultProgressBarRect();
    g_pSysInterface->m_configFile = "Hitman2.cfg";
    g_pSysInterface->m_windowTitle = "Hitman2";
    g_pSysInterface->RunMain(command);
    ShutdownSystem();
    return 0;
}

void __fastcall LogException(EXCEPTION_POINTERS* exception, HINSTANCE instance);

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR cmdLine, int show)
{
    __try
    {
        return RunWinMain(instance, previous, cmdLine, show);
    }
    __except (LogException(GetExceptionInformation(), instance), EXCEPTION_CONTINUE_SEARCH)
    {
        return 0;
    }
}

static void __cdecl ExceptionOutput(const char* format, ...)
{
    char message[2048];
    va_list args;
    va_start(args, format);
    wvsprintfA(message, format, args);
    va_end(args);
    static_cast<ZSysComWin*>(g_pSysCom)->ResetPrinting();
}

void __fastcall LogException(EXCEPTION_POINTERS* exception, HINSTANCE instance)
{
    InitializeSymbols();
    BeginTrace(exception, ExceptionOutput);
    TraceAddress(exception->ExceptionRecord->ExceptionAddress);
    HANDLE thread = GetCurrentThread();
    TraceStack(thread, exception->ContextRecord, 20);
    TraceFunction(exception->ExceptionRecord->ExceptionAddress, 8);
    CleanupSymbols();
}
