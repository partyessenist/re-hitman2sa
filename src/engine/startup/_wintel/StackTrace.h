#ifndef REH2_STACKTRACE_H
#define REH2_STACKTRACE_H

#include <windows.h>

// Windows exception reporting. Function and type names are provisional.
typedef void (__cdecl* TraceOutput)(const char* format, ...);

bool InitializeSymbols();
void CleanupSymbols();
void __fastcall BeginTrace(EXCEPTION_POINTERS* exception, TraceOutput output);
void __fastcall TraceAddress(void* address);
int __fastcall TraceStack(HANDLE thread, CONTEXT* context, int depth);
void __fastcall TraceFunction(void* address, int lines);

#endif
