#ifndef REH2_ZSTRING_H
#define REH2_ZSTRING_H

typedef unsigned int UTC4CHAR;

int __fastcall striwcmp(const char* str, const char* wildcard);
int __fastcall stricmpend(const char* str, const char* substr);
const char* __fastcall stristr(const char* pString, const char* pSubString);
UTC4CHAR __fastcall GetNextUTC4Char(char** utf8);
int __fastcall UTC4ToUTF8(unsigned char* szUTF8, UTC4CHAR utc4);

// PS2 zstring.cpp, STABS type 327. String points into m_Buffer or to
// a separately allocated string when the terminator would not fit.
class MYSTR
{
public:
    MYSTR();
    MYSTR(const char* InStr);
    MYSTR(const MYSTR& InStr);
    ~MYSTR();
    unsigned int Length() const;
    MYSTR& operator=(const MYSTR& InStr);
    MYSTR& operator=(double nr);
    MYSTR& operator=(float nr);
    MYSTR& operator=(int nr);
    MYSTR operator+(const MYSTR& InStr) const;
    MYSTR& operator+=(const MYSTR& InStr);
    operator char*() const;
    bool operator==(const char* sz);
    bool operator==(const MYSTR& Str);
    void ToLower();
    void ToUpper();

private:
    // SLUS zstring.cpp, local type 607 in both floating-point assignments.
    typedef char RealBuffer[1024];
    void SetString(const char* InStr);
    void DeleteString();
    char* String;
    char m_Buffer[124];
};

#endif
