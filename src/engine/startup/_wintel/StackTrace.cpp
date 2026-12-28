#define STRICT
#include "StackTrace.h"
#include "modules.h"
#include <imagehlp.h>
#include <stdarg.h>
#include <string.h>

TraceOutput g_traceOutput;
static HANDLE g_process;
static int g_symbolUsers;

static inline IMAGEHLP_SYMBOL* SymbolBuffer()
{
    static char buffer[sizeof(IMAGEHLP_SYMBOL) + 1024];
    return reinterpret_cast<IMAGEHLP_SYMBOL*>(buffer);
}

static IMAGEHLP_SYMBOL* g_symbol = SymbolBuffer();

static BOOL (WINAPI* pSymInitialize)(HANDLE, const char*, BOOL);
static DWORD (WINAPI* pSymGetOptions)();
static BOOL (WINAPI* pSymCleanup)(HANDLE);
static BOOL (WINAPI* pSymGetLineFromAddr)(HANDLE, DWORD, DWORD*, IMAGEHLP_LINE*);
static PGET_MODULE_BASE_ROUTINE pSymGetModuleBase;
static BOOL (WINAPI* pSymGetSymFromAddr)(HANDLE, DWORD, DWORD*, IMAGEHLP_SYMBOL*);
static DWORD (WINAPI* pSymSetOptions)(DWORD);
static PFUNCTION_TABLE_ACCESS_ROUTINE pSymFunctionTableAccess;
static BOOL (WINAPI* pSymGetModuleInfo)(HANDLE, DWORD, IMAGEHLP_MODULE*);
static BOOL (WINAPI* pStackWalk)(DWORD, HANDLE, HANDLE, LPSTACKFRAME, LPVOID, PREAD_PROCESS_MEMORY_ROUTINE,
                                 PFUNCTION_TABLE_ACCESS_ROUTINE, PGET_MODULE_BASE_ROUTINE, PTRANSLATE_ADDRESS_ROUTINE);

char* __fastcall FindPathSeparator(char* path)
{
    char* pos = path + strlen(path) - 1;
    while (pos >= path && *pos != '\\' && *pos != '/' && *pos != ':')
        --pos;
    return pos;
}

template<class T>
static inline bool LoadImageSymbol(HMODULE library, const char* name, T& proc)
{
    proc = reinterpret_cast<T>(GetProcAddress(library, name));
    return proc != 0;
}

// A single cdecl tail transfer keeps the caller's variadic arguments
// and return address in place. The original Windows name is unknown.
__declspec(naked) void __cdecl TracePrintf(const char* format, ...)
{
    __asm
    {
        mov eax, g_traceOutput
        jmp eax
    }
}

bool InitializeSymbols()
{
    HMODULE library = LoadLibraryA("imagehlp.dll");
    if (!library)
        return false;
    if (!LoadImageSymbol(library, "StackWalk", pStackWalk))
        goto loadFailed;
    if (!LoadImageSymbol(library, "SymCleanup", pSymCleanup))
        goto loadFailed;
    if (!LoadImageSymbol(library, "SymFunctionTableAccess", pSymFunctionTableAccess))
        goto loadFailed;
    if (!LoadImageSymbol(library, "SymGetLineFromAddr", pSymGetLineFromAddr))
        goto loadFailed;
    if (!LoadImageSymbol(library, "SymGetModuleBase", pSymGetModuleBase))
        goto loadFailed;
    if (!LoadImageSymbol(library, "SymGetModuleInfo", pSymGetModuleInfo))
        goto loadFailed;
    if (!LoadImageSymbol(library, "SymGetOptions", pSymGetOptions))
        goto loadFailed;
    if (!LoadImageSymbol(library, "SymGetSymFromAddr", pSymGetSymFromAddr))
        goto loadFailed;
    if (!LoadImageSymbol(library, "SymInitialize", pSymInitialize))
        goto loadFailed;
    if (!LoadImageSymbol(library, "SymSetOptions", pSymSetOptions))
        goto loadFailed;

    if (!g_symbolUsers++)
    {
        g_process = GetCurrentProcess();
        pSymSetOptions(pSymGetOptions() | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
        char path[2048];
        DWORD left = sizeof(path);
        char* pos = path;
        DWORD n = GetCurrentDirectoryA(left, pos);
        if (n)
        {
            left -= n + 1;
            strcat(pos, ";");
            pos += n + 1;
        }
        if (GetModuleFileNameA(0, pos, left))
        {
            char* end = FindPathSeparator(pos);
            if (*end == ':')
                end += 2;
            *end++ = ';';
            *end = 0;
            left -= end - pos;
            pos = end;
        }

        const char* vars[] = {"_NT_SYMBOL_PATH", "_NT_ALTERNATE_SYMBOL_PATH", "SYSTEMROOT"};
        for (unsigned int i = 0; i < sizeof(vars) / sizeof(vars[0]); ++i)
        {
            n = GetEnvironmentVariableA(vars[i], pos, left);
            if (n)
            {
                pos += n;
                *pos++ = ';';
                *pos++ = 0;
                left -= n + 1;
            }
        }
        pSymInitialize(g_process, path, TRUE);
        memset(g_symbol, 0, sizeof(IMAGEHLP_SYMBOL));
        g_symbol->SizeOfStruct = sizeof(IMAGEHLP_SYMBOL);
        g_symbol->MaxNameLength = 1024;
    }
    return true;

loadFailed:
    FreeLibrary(library);
    return false;
}

void CleanupSymbols()
{
    if (!--g_symbolUsers)
        pSymCleanup(GetCurrentProcess());
}

const char* __fastcall ExceptionName(EXCEPTION_RECORD* record)
{
    static char buffer[128];
    switch (record->ExceptionCode)
    {
    case STATUS_ABANDONED_WAIT_0: return "ABANDONED_WAIT_0";
    case STATUS_WAIT_0: return "WAIT_0";
    case STATUS_USER_APC: return "USER_APC";
    case STATUS_TIMEOUT: return "TIMEOUT";
    case STATUS_PENDING: return "PENDING";
    case STATUS_DATATYPE_MISALIGNMENT: return "DATATYPE_MISALIGNMENT";
    case STATUS_GUARD_PAGE_VIOLATION: return "GUARD_PAGE_VIOLATION";
    case STATUS_SEGMENT_NOTIFICATION: return "SEGMENT_NOTIFICATION";
    case STATUS_BREAKPOINT: return "BREAKPOINT";
    case STATUS_IN_PAGE_ERROR: return "IN_PAGE_ERROR";
    case STATUS_ACCESS_VIOLATION:
        wsprintfA(buffer, "ACCESS_VIOLATION (%s %p)",
                  record->ExceptionInformation[0] ? "write to" : "read from",
                  record->ExceptionInformation[1]);
        return buffer;
    case STATUS_SINGLE_STEP: return "SINGLE_STEP";
    case STATUS_INVALID_HANDLE: return "INVALID_HANDLE";
    case STATUS_NONCONTINUABLE_EXCEPTION: return "NONCONTINUABLE_EXCEPTION";
    case STATUS_ILLEGAL_INSTRUCTION: return "ILLEGAL_INSTRUCTION";
    case STATUS_NO_MEMORY: return "NO_MEMORY";
    case STATUS_INVALID_DISPOSITION: return "INVALID_DISPOSITION";
    case STATUS_ARRAY_BOUNDS_EXCEEDED: return "ARRAY_BOUNDS_EXCEEDED";
    case STATUS_FLOAT_DENORMAL_OPERAND: return "FLOAT_DENORMAL_OPERAND";
    case STATUS_FLOAT_DIVIDE_BY_ZERO: return "FLOAT_DIVIDE_BY_ZERO";
    case STATUS_FLOAT_INEXACT_RESULT: return "FLOAT_INEXACT_RESULT";
    case STATUS_FLOAT_INVALID_OPERATION: return "FLOAT_INVALID_OPERATION";
    case STATUS_FLOAT_OVERFLOW: return "FLOAT_OVERFLOW";
    case STATUS_FLOAT_STACK_CHECK: return "FLOAT_STACK_CHECK";
    case STATUS_FLOAT_UNDERFLOW: return "FLOAT_UNDERFLOW";
    case STATUS_INTEGER_DIVIDE_BY_ZERO: return "INTEGER_DIVIDE_BY_ZERO";
    case STATUS_INTEGER_OVERFLOW: return "INTEGER_OVERFLOW";
    case STATUS_PRIVILEGED_INSTRUCTION: return "PRIVILEGED_INSTRUCTION";
    case STATUS_STACK_OVERFLOW: return "STACK_OVERFLOW";
    case STATUS_CONTROL_C_EXIT: return "CONTROL_C_EXIT";
    case STATUS_FLOAT_MULTIPLE_FAULTS: return "FLOAT_MULTIPLE_FAULTS";
    case STATUS_FLOAT_MULTIPLE_TRAPS: return "FLOAT_MULTIPLE_TRAPS";
    default:
        wsprintfA(buffer, "Unknown exception %p", record->ExceptionCode);
        return buffer;
    }
}

void __cdecl DebugOutput(const char* format, ...);

void __fastcall BeginTrace(EXCEPTION_POINTERS* exception, TraceOutput output)
{
    g_traceOutput = output;
    if (!output)
        g_traceOutput = DebugOutput;
    TracePrintf("-------------------------------------------------------------");
    if (exception)
        TracePrintf("Exception at %p: %s", exception->ExceptionRecord->ExceptionAddress,
                    ExceptionName(exception->ExceptionRecord));
}

void __cdecl DebugOutput(const char* format, ...)
{
    char buffer[2048];
    va_list args;
    va_start(args, format);
    wvsprintfA(buffer, format, args);
    va_end(args);
    strcat(buffer, "\n");
    OutputDebugStringA(buffer);
}

void __fastcall TraceAddress(void* address)
{
    DWORD displacement = 0;
    InitializeSymbols();
    IMAGEHLP_MODULE module;
    memset(&module, 0, sizeof(module));
    module.SizeOfStruct = sizeof(module);
    const char* name = pSymGetModuleInfo(g_process, (DWORD)address, &module) ?
        module.ModuleName : "[unknown]";

    IMAGEHLP_LINE line;
    memset(&line, 0, sizeof(line));
    line.SizeOfStruct = sizeof(line);
    char source[64];
    if (pSymGetLineFromAddr(g_process, (DWORD)address, &displacement, &line))
        wsprintfA(source, "%s(%d) + %d bytes", FindPathSeparator(line.FileName) + 1,
                  line.LineNumber, displacement);
    else
    {
        GetLastError();
        source[0] = 0;
    }
    if (pSymGetSymFromAddr(g_process, (DWORD)address, &displacement, g_symbol))
        TracePrintf("%16s: %p %s() %s", name, address, g_symbol->Name, source);
    else
    {
        GetLastError();
        TracePrintf("%16s: %p %s", name, address, source);
    }
    CleanupSymbols();
}

void __fastcall TraceFunction(void* address, int lines)
{
    TracePrintf("----- Function dump -----------------------------------------");
    InitializeSymbols();
    IMAGEHLP_LINE line;
    memset(&line, 0, sizeof(line));
    line.SizeOfStruct = sizeof(line);
    DWORD displacement;
    if (!pSymGetLineFromAddr(g_process, (DWORD)address, &displacement, &line))
        return;

    DWORD first = line.LineNumber - lines;
    if ((DWORD)lines > line.LineNumber)
        first = 1;
    DWORD last = line.LineNumber + lines;
    HANDLE file = CreateFileA(line.FileName, GENERIC_READ, FILE_SHARE_READ,
                              0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0);
    if (file == INVALID_HANDLE_VALUE)
    {
        IMAGEHLP_LINE local;
        memset(&local, 0, sizeof(local));
        local.SizeOfStruct = sizeof(local);
        DWORD localDisplacement;
        // Resolve this source file to build the alternate path beneath the executable.
        DWORD pc = 0;
#ifdef REH2_VECTOR_SCALAR
        pc = (DWORD)&TraceFunction;
#else
    here:
        __asm
        {
            push eax
            lea eax, here
            mov pc, eax
            pop eax
        }
#endif
        if (!pSymGetLineFromAddr(g_process, pc, &localDisplacement, &local))
            return;

        char* pos = local.FileName + strlen(local.FileName);
        int separators = 2;
        while (separators && pos >= local.FileName)
        {
            if (*pos == '/' || *pos == '\\')
                --separators;
            --pos;
        }
        if (separators)
            return;
        char* relative = pos + 1;
        char path[MAX_PATH];
        GetModuleFileNameA(g_moduleInstance, path, sizeof(path));
        char* end = FindPathSeparator(path);
        strcpy(end, "\\Source");
        strcat(end, relative);
        file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ,
                           0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0);
        if (file == INVALID_HANDLE_VALUE)
            return;
    }

    DWORD size = GetFileSize(file, 0);
    if (size != INVALID_FILE_SIZE)
    {
        char* buffer = (char*)HeapAlloc(GetProcessHeap(), 0, size);
        if (buffer)
        {
            DWORD read;
            if (ReadFile(file, buffer, size, &read, 0))
            {
                char* begin = buffer;
                DWORD number = 1;
                while (number < first)
                {
                    begin = strchr(begin, '\n');
                    if (!begin)
                        goto done;
                    ++begin;
                    ++number;
                }
                TracePrintf("%s (line %d to %d):\n", line.FileName, first, last);
                if (*begin == '\r')
                    ++begin;
                while (number <= last)
                {
                    char* end = strchr(begin, '\n');
                    if (!end)
                        break;
                    char* limit = end;
                    if (end[-1] == '\r')
                        --limit;
                    char format[32];
                    if (number == line.LineNumber)
                        wsprintfA(format, "%%.%ds    <<-----", limit - begin);
                    else
                        wsprintfA(format, "%%.%ds", limit - begin);
                    TracePrintf(format, begin);
                    ++number;
                    begin = end + 1;
                }
            }
        done:
            HeapFree(GetProcessHeap(), 0, buffer);
        }
        CloseHandle(file);
    }
    CleanupSymbols();
}

int __fastcall TraceStack(HANDLE thread, CONTEXT* context, int depth)
{
    TracePrintf("\n----- Stack trace -------------------------------------------");
    InitializeSymbols();
    STACKFRAME frame;
    memset(&frame, 0, sizeof(frame));
    frame.AddrPC.Offset = context->Eip;
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Offset = context->Ebp;
    frame.AddrFrame.Mode = AddrModeFlat;
    DWORD last = 0;
    while (depth--)
    {
        if (!pStackWalk(IMAGE_FILE_MACHINE_I386, g_process, thread, &frame, context,
                        ReadProcessMemory, pSymFunctionTableAccess, pSymGetModuleBase, 0))
            break;
        TraceAddress((void*)frame.AddrPC.Offset);
        if (last == frame.AddrPC.Offset)
        {
            TracePrintf("Breaking stack walk");
            break;
        }
        last = frame.AddrPC.Offset;
    }
    CleanupSymbols();
    return 1;
}
