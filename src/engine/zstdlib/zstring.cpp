#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <new.h>
#include "zstring.h"

// VC6 needs the declarations before the first MYSTR allocation.
// The shared definitions follow InsertSpace in this unit.
static inline void* operator new[](unsigned int size);
static inline void operator delete[](void* pointer);

#include "engine/system/sysinterface.h"
#include <float.h>

int __fastcall striwcmp(const char* str, const char* wildcard)
{
    const char* pString = str;
    const char* pWild = wildcard;
    while (*pWild)
    {
        if (*pWild == '*')
        {
            ++pWild;
            const char* pNext = strchr(pWild, '*');
            if (!pNext)
                return stricmpend(pString, pWild);
            unsigned int lLen = pNext - pWild;
            if (!lLen)
                return 0;
            int lCount = strlen(pString) - lLen;
            if (lCount < 0)
                return -1;
            int bUse = 0;
            for (int a = 0; a != lCount + 1; ++a)
            {
                if (!memicmp(pWild, pString, lLen))
                {
                    bUse = 1;
                    break;
                }
                ++pString;
            }
            if (!bUse)
                return -1;
            pWild = pNext;
        }
        else
        {
            const char* pNext = strchr(pWild, '*');
            if (!pNext)
                return stricmp(pWild, pString);
            int lLen = pNext - pWild;
            if (memicmp(pWild, pString, lLen))
                return -1;
            pString += lLen;
            pWild = pNext;
        }
    }
    return 0;
}

int __fastcall stricmpend(const char* str, const char* substr)
{
    if (strlen(str) < strlen(substr))
        return 1;
    return stricmp(str + strlen(str) - strlen(substr), substr);
}

// The Windows float assignment calls zdtoa even with /Ob2.
#pragma auto_inline(off)
char* __fastcall zdtoa(double nr, int buffersize, char* buf)
{
    static char buffer[128] = {0};
    if (_isnan(nr) != 0)
    {
        strcpy(buf, "NAN");
    }
    else
    {
        g_pSysInterface->BeforeFormat()->SPrintF(buffer, "%f", nr);
        strncpy(buf, buffer, buffersize);
    }
    return buf;
}
#pragma auto_inline(on)

// Both earlier Windows renderers and the EXE use the CRT directly.
// The PS2 implementation instead formats into a static buffer.
inline char* __fastcall zltoa(int nr, int buffersize, char* buf)
{
    return ltoa(nr, buf, 10);
}

inline int __fastcall zatol(const char* string)
{
    return atol(string);
}

bool __fastcall AlphaiCompare(const char* pName1, const char* pName2)
{
    if (stricmp(pName1, pName2) == 0)
    {
        return false;
    }
    int slen1 = strlen(pName1);
    int slen2 = strlen(pName2);
    if (slen1 > slen2)
    {
        slen1 = slen2;
    }
    int a = 0;
    while (a != slen1)
    {
        char cLetter1 = pName1[a];
        char cLetter2 = pName2[a];
        if (cLetter1 >= 'A' && cLetter1 <= 'Z')
        {
            cLetter1 += 0x20;
        }
        if (cLetter2 >= 'A' && cLetter2 <= 'Z')
        {
            cLetter2 += 0x20;
        }
        if (cLetter1 > cLetter2)
        {
            return true;
        }
        if (cLetter1 != cLetter2)
        {
            break;
        }
        ++a;
    }
    return pName2[a] != 0 ? false : true;
}

// The equality test ignores case. The ordering loop uses raw characters.
inline bool __fastcall AlphaCompare(const char* pName1, const char* pName2)
{
    if (stricmp(pName1, pName2) == 0)
    {
        return false;
    }
    int slen1 = strlen(pName1);
    int slen2 = strlen(pName2);
    if (slen1 > slen2)
    {
        slen1 = slen2;
    }
    int a = 0;
    while (a != slen1)
    {
        if (pName1[a] > pName2[a])
        {
            return true;
        }
        if (pName1[a] != pName2[a])
        {
            break;
        }
        ++a;
    }
    return pName2[a] != 0 ? false : true;
}

int __cdecl QSortAlphaCompare(const void* pData1, const void* pData2)
{
    return AlphaiCompare(
        *reinterpret_cast<const char* const*>(pData1),
        *reinterpret_cast<const char* const*>(pData2)) ? 1 : -1;
}

const char* __fastcall stristr(const char* pString, const char* pSubString)
{
    int lSubLength = strlen(pSubString);
    int lStrLength = strlen(pString);
    if (lStrLength >= lSubLength)
    {
        const char* pStringEnd = pString + (lStrLength - lSubLength);
        while (pString <= pStringEnd)
        {
            if (memicmp(pString, pSubString, lSubLength) == 0)
                return pString;
            ++pString;
        }
    }
    return 0;
}

// Both earlier Windows and SLUS search the fixed suffix regardless of pSubString.
inline const char* __fastcall strristr(const char* pString, const char* pSubString)
{
    if (!*pString)
        return 0;
    const char* pExtend = pString;
    const char* pExtend1;
    while ((pExtend1 = stristr(pExtend + 1, ".zip")) != 0)
        pExtend = pExtend1;
    return stristr(pExtend, ".zip");
}

bool __fastcall CharEqual(char c1, char c2)
{
    if (c1 >= 'A' && c1 <= 'Z') c1 += 'a' - 'A';
    if (c2 >= 'A' && c2 <= 'Z') c2 += 'a' - 'A';
    return c1 == c2;
}

bool __fastcall CharLess(char c1, char c2)
{
    if (c1 >= 'A' && c1 <= 'Z') c1 += 'a' - 'A';
    if (c2 >= 'A' && c2 <= 'Z') c2 += 'a' - 'A';
    return c1 < c2;
}

int __fastcall UTC4ToUTF8(unsigned char* szUTF8, UTC4CHAR utc4)
{
    if (utc4 <= 0x7f)
    {
        szUTF8[0] = (unsigned char)utc4;
        szUTF8[1] = 0;
        return 1;
    }
    if (utc4 <= 0x7ff)
    {
        szUTF8[0] = (unsigned char)(0xc0 | (utc4 >> 6));
        szUTF8[1] = (unsigned char)(0x80 | (utc4 & 0x3f));
        szUTF8[2] = 0;
        return 2;
    }
    if (utc4 <= 0xffff)
    {
        szUTF8[0] = (unsigned char)(0xe0 | (utc4 >> 12));
        szUTF8[1] = (unsigned char)(0x80 | ((utc4 >> 6) & 0x3f));
        szUTF8[2] = (unsigned char)(0x80 | (utc4 & 0x3f));
        szUTF8[3] = 0;
        return 3;
    }
    szUTF8[0] = (unsigned char)(0xf0 | (utc4 >> 18));
    szUTF8[1] = (unsigned char)(0x80 | ((utc4 >> 12) & 0x3f));
    szUTF8[2] = (unsigned char)(0x80 | ((utc4 >> 6) & 0x3f));
    szUTF8[3] = (unsigned char)(0x80 | (utc4 & 0x3f));
    szUTF8[4] = 0;
    return 4;
}

inline const unsigned char* __fastcall FindPrevUTF8Char(const unsigned char* szUTF8, int lMaxScan)
{
    const unsigned char* pBeginning = lMaxScan > 0 ? szUTF8 - lMaxScan : 0;
    while (*szUTF8 > 0x7f && !(*szUTF8 & 0x40) && szUTF8 > pBeginning)
        --szUTF8;
    return szUTF8;
}

UTC4CHAR __fastcall GetNextUTC4Char(char** utf8)
{
    char firstoctet = **utf8;
    if (!firstoctet)
        return 0;
    int mask = 0x80;
    int bitwidth = 1;
    while (firstoctet & mask)
    {
        mask >>= 1;
        ++bitwidth;
    }
    int charwidth = bitwidth;
    if (charwidth > 1)
        --charwidth;
    mask = 0xfe;
    for (int b = bitwidth; b < 7; ++b)
        mask <<= 1;
    int utc = static_cast<unsigned char>(firstoctet) & ~mask;
    for (int i = 1; i < charwidth; ++i)
        utc = (utc << 6) | ((*utf8)[i] & 0x3f);
    *utf8 += charwidth;
    return utc;
}

bool MYSTR::operator==(const char* sz)
{
    return strcmp(String, sz) == 0;
}

bool MYSTR::operator==(const MYSTR& Str)
{
    return strcmp(String, Str.String) == 0;
}

inline void MYSTR::DeleteString()
{
    if (String != m_Buffer)
        delete[] String;
}

inline MYSTR& MYSTR::operator=(double nr)
{
    RealBuffer buf;
    *this = zdtoa(nr, 127, buf);
    return *this;
}

MYSTR& MYSTR::operator=(float nr)
{
    RealBuffer buf;
    *this = zdtoa(nr, 127, buf);
    return *this;
}

MYSTR& MYSTR::operator=(int nr)
{
    char buf[128];
    *this = ltoa(nr, buf, 10);
    return *this;
}

MYSTR::~MYSTR()
{
    DeleteString();
}

MYSTR::MYSTR()
{
    String = m_Buffer;
    m_Buffer[0] = 0;
}

void MYSTR::SetString(const char* InStr)
{
    if (strlen(InStr) + 1 > sizeof(m_Buffer))
        String = new char[strlen(InStr) + 1];
    else
        String = m_Buffer;
    strcpy(String, InStr);
}

MYSTR::MYSTR(const char* InStr)
{
    if (InStr)
        SetString(InStr);
    else
        SetString("");
}

MYSTR::MYSTR(const MYSTR& InStr)
{
    if (InStr.String)
        SetString(InStr);
    else
        SetString("");
}

unsigned int MYSTR::Length() const
{
    return strlen(String);
}

MYSTR& MYSTR::operator=(const MYSTR& InStr)
{
    if (this != &InStr)
    {
        DeleteString();
        // The PS2 reference overload and VC6 both check the address.
        if (&InStr)
            SetString(InStr);
        else
            SetString("");
    }
    return *this;
}

MYSTR& MYSTR::operator+=(const MYSTR& InStr)
{
    if (this != &InStr && &InStr)
    {
        if (String == m_Buffer && strlen(String) + strlen(InStr.String) + 1 < sizeof(m_Buffer))
            strcat(String, InStr.String);
        else
        {
            char* text = new char[strlen(String) + strlen(InStr.String) + 1];
            strcpy(text, String);
            strcat(text, InStr.String);
            DeleteString();
            String = text;
        }
    }
    return *this;
}

MYSTR MYSTR::operator+(const MYSTR& InStr) const
{
    if (this != &InStr && &InStr)
    {
        MYSTR NewString(String);
        NewString += InStr;
        return NewString;
    }
    return *this;
}

MYSTR::operator char*() const
{
    return String;
}

void MYSTR::ToLower()
{
    for (unsigned int I = 0; I < strlen(String); ++I)
        if (String[I] >= 'A' && String[I] <= 'Z')
            String[I] += 'a' - 'A';
}

void MYSTR::ToUpper()
{
    for (unsigned int I = 0; I < strlen(String); ++I)
        if (String[I] >= 'a' && String[I] <= 'z')
            String[I] -= 'a' - 'A';
}

char* __fastcall InsertSpace(int Pos)
{
    static char InsertSpaces[256];
    int I;
    for (I = 0; I < Pos; ++I)
        InsertSpaces[I] = ' ';
    InsertSpaces[I] = 0;
    return InsertSpaces;
}

#include "engine/system/module_arrays.h"
