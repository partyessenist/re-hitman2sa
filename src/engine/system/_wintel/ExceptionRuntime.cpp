#include "ExceptionRuntime.h"
#include "engine/target.h"
#include <stdlib.h>
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/ccom.inl"
#include "engine/system/syscom.h"
#include "engine/system/sysfile.h"
#include "engine/zstdlib/zstring.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

// Both Windows builds place these arrays immediately before the
// exception table. Their original translation unit remains uncertain.
char g_windowClassName[] = "ZSystemClass000";
// Provisional name. The PC prototype logs this separator at lines 656
// and 1384. Retail retains the array after removing both calls.
static char s_logSeparator[] = "---------------------------------------------------------------";

char g_GlobalComBuffer[0x2000];

CGlobalCom g_GlobalCom(g_GlobalComBuffer, sizeof(g_GlobalComBuffer));

extern "C" __declspec(dllexport) void __cdecl EditPrint(const char* value)
{
    g_pSysCom->UPrintF("%s", value);
}

struct ExceptionNameEntry
{
    DWORD code;
    const char* name;
};

ExceptionNameEntry g_exceptionNames[] =
{
    { EXCEPTION_ACCESS_VIOLATION, "EXCEPTION_ACCESS_VIOLATION" },
    { EXCEPTION_DATATYPE_MISALIGNMENT, "EXCEPTION_DATATYPE_MISALIGNMENT" },
    { EXCEPTION_BREAKPOINT, "EXCEPTION_BREAKPOINT" },
    { EXCEPTION_SINGLE_STEP, "EXCEPTION_SINGLE_STEP" },
    { EXCEPTION_ARRAY_BOUNDS_EXCEEDED, "EXCEPTION_ARRAY_BOUNDS_EXCEEDED" },
    { EXCEPTION_FLT_DENORMAL_OPERAND, "EXCEPTION_FLT_DENORMAL_OPERAND" },
    { EXCEPTION_FLT_DIVIDE_BY_ZERO, "EXCEPTION_FLT_DIVIDE_BY_ZERO" },
    { EXCEPTION_FLT_INEXACT_RESULT, "EXCEPTION_FLT_INEXACT_RESULT" },
    { EXCEPTION_FLT_INVALID_OPERATION, "EXCEPTION_FLT_INVALID_OPERATION" },
    { EXCEPTION_FLT_OVERFLOW, "EXCEPTION_FLT_OVERFLOW" },
    { EXCEPTION_FLT_STACK_CHECK, "EXCEPTION_FLT_STACK_CHECK" },
    { EXCEPTION_FLT_UNDERFLOW, "EXCEPTION_FLT_UNDERFLOW" },
    { EXCEPTION_INT_DIVIDE_BY_ZERO, "EXCEPTION_INT_DIVIDE_BY_ZERO" },
    { EXCEPTION_INT_OVERFLOW, "EXCEPTION_INT_OVERFLOW" },
    { EXCEPTION_PRIV_INSTRUCTION, "EXCEPTION_PRIV_INSTRUCTION" },
    { EXCEPTION_IN_PAGE_ERROR, "EXCEPTION_IN_PAGE_ERROR" },
    { EXCEPTION_ILLEGAL_INSTRUCTION, "EXCEPTION_ILLEGAL_INSTRUCTION" },
    { EXCEPTION_NONCONTINUABLE_EXCEPTION, "EXCEPTION_NONCONTINUABLE_EXCEPTION" },
    { EXCEPTION_STACK_OVERFLOW, "EXCEPTION_STACK_OVERFLOW" },
    { EXCEPTION_INVALID_DISPOSITION, "EXCEPTION_INVALID_DISPOSITION" },
    { EXCEPTION_GUARD_PAGE, "EXCEPTION_GUARD_PAGE" },
    { EXCEPTION_INVALID_HANDLE, "EXCEPTION_INVALID_HANDLE" },
    { 0, "Unknown Exception" }
};

const char* __fastcall GetExceptionName(DWORD code)
{
    unsigned int index = 0;
    // Windows checks the sentinel again inside the match test.
    while (g_exceptionNames[index].code)
    {
        if (g_exceptionNames[index].code == code || !g_exceptionNames[index].code)
            return g_exceptionNames[index].name;
        ++index;
    }
    return "Unknown";
}

// Both Windows builds pass 1000 to GetModuleFileNameA and search for
// the separator without checking for truncation. One extra zero byte
// is consistent with the next retail global at +1004. Bound provisional.
char g_moduleFileName[1000 + 1];

// Both Windows builds put the screenshot name 256 bytes before the module name.
char g_screenshotName[256];

HMODULE __fastcall GetModuleBase(const void* address)
{
    MEMORY_BASIC_INFORMATION information;
    VirtualQuery(address, &information, sizeof(information));
    return information.State == MEM_COMMIT ?
        static_cast<HMODULE>(information.AllocationBase) : NULL;
}

char* __fastcall GetModuleBaseName(HMODULE module)
{
    if (module != NULL)
    {
        GetModuleFileNameA(module, g_moduleFileName, sizeof(g_moduleFileName) - 1);
        char* separator = strrchr(g_moduleFileName, '\\');
        if (separator != NULL)
        {
            return separator + 1;
        }
        return g_moduleFileName;
    }
    return "[unknown base 0]";
}

char* __fastcall GetAddressModuleName(const void* address)
{
    return GetModuleBaseName(GetModuleBase(address));
}

MYSTR GetErrorLogPath()
{
    char path[1024];
    GetModuleFileNameA(0, path, sizeof(path));
    char* slash = strrchr(path, '\\');
    if (slash)
        slash[1] = 0;
    strcat(path, "error.log");
    MYSTR result(path);
    return result;
}

void ErrorLog(const char* format, ...)
{
    char text[1028];
    // The logger reserves four spaces before the formatted message.
    memset(text, ' ', 20);
    va_list args;
    va_start(args, format);
    vsprintf(text + 4, format, args);
    va_end(args);
    if (g_errorLogPath)
        g_pSysFile->Append(*g_errorLogPath, text, strlen(text));
    else
        g_pSysFile->Append("error.log", text, strlen(text));
}

void LogStructuredException(unsigned int code, EXCEPTION_POINTERS* info)
{
    time_t now;
    time(&now);
    ErrorLog("\n\nException intercepted on: %s~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n", ctime(&now));
    ErrorLog("Exception Record (0x%x):\n", info->ExceptionRecord);
    ErrorLog("   Code  : 0x%x (%s)\n", info->ExceptionRecord->ExceptionCode, GetExceptionName(info->ExceptionRecord->ExceptionCode));
    ErrorLog("   Flags : 0x%x (%s)\n", info->ExceptionRecord->ExceptionFlags,
        info->ExceptionRecord->ExceptionFlags ? "Non-Continuable Exception" : "Continuable Exception");
    ErrorLog("   Addr  : 0x%x (%s)\n", info->ExceptionRecord->ExceptionAddress,
        GetAddressModuleName(info->ExceptionRecord->ExceptionAddress));
    ErrorLog("   Info  : %s\n", info->ExceptionRecord->NumberParameters ? "" : "None");
    for (unsigned int i = 0; i < info->ExceptionRecord->NumberParameters; ++i)
        ErrorLog("         : 0x%x\n", info->ExceptionRecord->ExceptionInformation[i]);
    ErrorLog("   Parent: 0x%x (%s)\n", info->ExceptionRecord->ExceptionRecord,
        info->ExceptionRecord->ExceptionRecord ? "Nested Parent Exists" : "End-of-nesting");
    ErrorLog("\n\n");
    ErrorLog("Processor Record:\n");
    ErrorLog("   Context Flags: 0x%x\n", info->ContextRecord->ContextFlags);
    if (info->ContextRecord->ContextFlags & CONTEXT_INTEGER)
    {
        ErrorLog("\n       Integer registers\n");
        ErrorLog("       Eax      : 0x%x\n", info->ContextRecord->Eax);
        ErrorLog("       Ebx      : 0x%x\n", info->ContextRecord->Ebx);
        ErrorLog("       Ecx      : 0x%x\n", info->ContextRecord->Ecx);
        ErrorLog("       Edx      : 0x%x\n", info->ContextRecord->Edx);
        ErrorLog("       Esi      : 0x%x\n", info->ContextRecord->Esi);
        ErrorLog("       Edi      : 0x%x\n", info->ContextRecord->Edi);
    }
    if (info->ContextRecord->ContextFlags & CONTEXT_CONTROL)
    {
        ErrorLog("\n       Control registers\n");
        ErrorLog("       Ebp      : 0x%x\n", info->ContextRecord->Ebp);
        ErrorLog("       Eip      : 0x%x (%s)\n", info->ContextRecord->Eip,
            GetAddressModuleName(reinterpret_cast<void*>(info->ContextRecord->Eip)));
        ErrorLog("       Esp      : 0x%x\n", info->ContextRecord->Esp);
        ErrorLog("       EFlags   : 0x%x\n", info->ContextRecord->EFlags);
        ErrorLog("       SegCs    : 0x%x\n", info->ContextRecord->SegCs);
        ErrorLog("       SegSs    : 0x%x\n", info->ContextRecord->SegSs);
    }
    if (info->ContextRecord->ContextFlags & CONTEXT_SEGMENTS)
    {
        ErrorLog("\n       Segments\n");
        ErrorLog("       SegGs    : 0x%x\n", info->ContextRecord->SegGs);
        ErrorLog("       SegFs    : 0x%x\n", info->ContextRecord->SegFs);
        ErrorLog("       SegEs    : 0x%x\n", info->ContextRecord->SegEs);
        ErrorLog("       SegDs    : 0x%x\n", info->ContextRecord->SegDs);
    }
    if (info->ContextRecord->ContextFlags & CONTEXT_DEBUG_REGISTERS)
    {
        ErrorLog("\n       Debug registers\n");
        ErrorLog("       Dr0      : 0x%x\n", info->ContextRecord->Dr0);
        ErrorLog("       Dr1      : 0x%x\n", info->ContextRecord->Dr1);
        ErrorLog("       Dr2      : 0x%x\n", info->ContextRecord->Dr2);
        ErrorLog("       Dr3      : 0x%x\n", info->ContextRecord->Dr3);
        ErrorLog("       Dr6      : 0x%x\n", info->ContextRecord->Dr6);
        // The original log labels both Dr6 and Dr7 as Dr6.
        ErrorLog("       Dr6      : 0x%x\n", info->ContextRecord->Dr7);
    }
    if (info->ContextRecord->ContextFlags & CONTEXT_FLOATING_POINT)
    {
        ErrorLog("\n       Float registers\n");
        ErrorLog("       Control      : 0x%x\n", info->ContextRecord->FloatSave.ControlWord);
        ErrorLog("       Status       : 0x%x\n", info->ContextRecord->FloatSave.StatusWord);
        ErrorLog("       Tag          : 0x%x\n", info->ContextRecord->FloatSave.TagWord);
        ErrorLog("       ErrorOffset  : 0x%x\n", info->ContextRecord->FloatSave.ErrorOffset);
        ErrorLog("       ErrorSelector: 0x%x\n", info->ContextRecord->FloatSave.ErrorSelector);
        ErrorLog("       DataOffset   : 0x%x\n", info->ContextRecord->FloatSave.DataOffset);
        ErrorLog("       DataSelector : 0x%x\n", info->ContextRecord->FloatSave.DataSelector);
    }
}
