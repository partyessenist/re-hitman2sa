#ifndef REH2_GLOBALVAL_H
#define REH2_GLOBALVAL_H

#include "engine/zstdlib/zstring.h"

void __fastcall PushGlobalVal(const char* name, const char* value);
MYSTR __fastcall PopGlobalVal(const char* name);
void __fastcall FlushGlobalVal(const char* name);

#endif
