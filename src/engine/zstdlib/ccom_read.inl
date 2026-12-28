#ifndef REH2_CCOM_READ_INL
#define REH2_CCOM_READ_INL

#include "ccom.h"

inline CComRead CSharedCom::Get(const char* szName) const
{
    return CComRead(this, szName);
}

inline CComRead CSharedCom::operator[](const char* szName) const
{
    return CComRead(this, szName);
}

#endif
