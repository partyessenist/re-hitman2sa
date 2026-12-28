#ifndef REH2_EXCEPTION_RUNTIME_H
#define REH2_EXCEPTION_RUNTIME_H

// Windows system construction installs the exception translator and
// publishes the communication object. Header location is provisional.
class CGlobalCom;
class MYSTR;
struct _EXCEPTION_POINTERS;

extern CGlobalCom g_GlobalCom;
extern MYSTR* g_errorLogPath;
MYSTR GetErrorLogPath();
void LogStructuredException(unsigned int code, _EXCEPTION_POINTERS* info);

#endif
