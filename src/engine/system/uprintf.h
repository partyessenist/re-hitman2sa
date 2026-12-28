#ifndef REH2_UPRINTF_H
#define REH2_UPRINTF_H

// The February Windows builds retain the diagnostic calls. Retail
// still evaluates the arguments, including temporary name conversions.
// The original macro spellings and build guard are unknown.
#ifdef _DEBUG
#include "engine/system/syscom.h"
#define REH2_UPRINTF g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF
#define REH2_UPRINTF_ONCE g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintFOnce
#else
#define REH2_UPRINTF
#define REH2_UPRINTF_ONCE
#endif

#endif
