#ifndef REH2_SHARED_COM_H
#define REH2_SHARED_COM_H

#include "engine/system/sysmemnew.h"
#include "engine/system/syscom.h"
#include "reftab.h"
#include "offsetalloc.h"
#include <string.h>

class ZSaveGame;
class ZLoadGame;
class CSharedCom;

enum CCOMType
{
    CCOM_TYPE_INVALID = -1, CCOM_TYPE_BOOL, CCOM_TYPE_CHAR, CCOM_TYPE_INT32,
    CCOM_TYPE_FLOAT, CCOM_TYPE_REF, CCOM_TYPE_PTR, CCOM_TYPE_V3,
    CCOM_TYPE_FV3, CCOM_TYPE_DV3, CCOM_TYPE_M33, CCOM_TYPE_FM33,
    CCOM_TYPE_DM33, CCOM_TYPE_STRING, CCOM_TYPE_BLOCK, CCOM_TYPE_FILE,
    CCOM_TYPE_DATA, CCOM_TYPE_GEOMREF, CCOM_TYPE_GEOMREFTAB, CCOM_TYPE_ZMSG,
    CCOM_TYPE_SNDREF
};

enum CCOMFormat
{
    CCOM_FORMAT_BOOL = 1, CCOM_FORMAT_CHAR = 2, CCOM_FORMAT_int32 = 4,
    CCOM_FORMAT_FLOAT = 8, CCOM_FORMAT_CLASS = 32
};

struct CCOMTypeCast
{
    union
    {
        int lLetters;
        char bLetters[4];
    };
    int lTypeLen;
    CCOMType eCComType;
    int eLen;
    int eCComFormat;
};

struct ComValueInfo
{
    int lNameLen;
    CCOMTypeCast* lType;
    int lDataLen;
};

class CComRead
{
public:
    CComRead(const CSharedCom* pCom, const char* pName) : m_pCom(pCom), m_pName(pName) {}
    operator bool();
    operator int();
    operator REF();
    operator float();
    operator char*();
    operator int*();
private:
    const CSharedCom* m_pCom;
    const char* m_pName;
};

class CSharedCom
{
public:
    virtual ~CSharedCom();
    virtual void Save(ZSaveGame* pSaveGame) = 0;
    virtual void Load(ZLoadGame* pLoadGame) = 0;
    virtual void Clear() = 0;
    virtual void PrintStatus() = 0;

    // VC6 reverses the overloads within each virtual method name.
    virtual void SetVal(const char* pValName, bool Val, CCOMType CCT);
    virtual void SetVal(const char* pValName, char Val, CCOMType CCT);
    virtual void SetVal(const char* pValName, unsigned int Val, CCOMType CCT);
    virtual void SetVal(const char* pValName, int Val, CCOMType CCT);
    virtual void SetVal(const char* pValName, float Val, CCOMType CCT);

    virtual void SetVal(const char* pValName, bool Val);
    virtual void SetVal(const char* pValName, char Val);
    virtual void SetVal(const char* pValName, int Val);
    virtual void SetVal(const char* pValName, float Val);

    virtual void SetVal(const char* pValName, REFTAB* pRefTab, CCOMType CCT);
    virtual void SetVal(const char* pValName, const char* Val, CCOMType CCT);
    virtual void SetVal(const char* pValName, const int* Val, CCOMType CCT);

    virtual void SetVal(const char* pValName, const char* Val, int lNrVals, CCOMType CCT);
    virtual void SetVal(const char* pValName, const int* Val, int lNrVals, CCOMType CCT);
    virtual void SetVal(const char* pValName, const float* Val, int lNrVals, CCOMType CCT);

    virtual void SetVal(const char* pValName, const char* Val, int lNrVals);
    virtual void SetVal(const char* pValName, const int* Val, int lNrVals);
    virtual void SetVal(const char* pValName, const float* Val, int lNrVals);

    virtual void SetVal(const char* pValName, const char* Val);
    virtual void SetVal(const char* pValName, const int* Val);
    virtual void SetVal(const char* pValName, const float* Val);

    virtual int GetVal(const char* pValName, bool* Dst) const;
    virtual int GetVal(const char* pValName, char* Dst) const;
    virtual int GetVal(const char* pValName, int* Dst) const;
    virtual int GetVal(const char* pValName, float* Dst) const;
    virtual CComRead Get(const char* szName) const;
    virtual CComRead operator[](const char* szName) const;
    virtual int GetVal(const char* pValName, bool** Dst) const;
    virtual int GetVal(const char* pValName, char** Dst) const;
    virtual int GetVal(const char* pValName, int** Dst) const;
    virtual int GetVal(const char* pValName, float** Dst) const;
    virtual char* GetVal(const char* pValName) const;
    virtual char* GetValPtr(const char* pValName, CCOMFormat eFormat) const;

    virtual bool RemoveVal(const char* pValName, int lValNameLen) = 0;
    virtual bool Exists(const char* pValName, int lValNameLen) const = 0;
    virtual int GetDataLen(const char* pValName) const;
    virtual void SetVal(const char* pValName, int lValNameLen, const char* Val, int lLen);
    virtual int GetVal(char* pDst, const char* pValName, int lValNameLen) const;

protected:
    void AddValOfType(const char*, CCOMFormat, CCOMType, const char*, int);
    void AddValOfType(const char*, int, CCOMType, int, const char*);
    virtual void AddValOfType(const char*, int, CCOMTypeCast*, int, const char*) = 0;
    virtual ComValueInfo* GetpVal(const char*, int) const = 0;
    void CpyVal(const CSharedCom* pFillFrom, const char* pValName, int lValNameLen);
    // Share length and pointer handling without changing the address of the caller's value.
    inline void StoreValue(const char* pValName, CCOMFormat eFormat, CCOMTypeCast* namedType,
        const char*& pVal, int& lDataLen);
    bool SameName(const char* pValName, int lValNameLen, ComValueInfo* pVal) const
    {
        return pVal->lNameLen == lValNameLen && !memicmp(pValName, pVal + 1, lValNameLen);
    }
    void AddVal(const char*, CCOMFormat, const char*, int);
    CCOMTypeCast* GetTypeCast(const char*) const;
    CCOMTypeCast* GetTypeCast(CCOMType) const;
    inline int GetVal(char* pDst, const char* pValName, CCOMFormat eFormat) const;
};

inline CComRead::operator bool()
{
    bool value = 0;
    m_pCom->GetVal(m_pName, &value);
    return value;
}

inline CComRead::operator int()
{
    int value = 0;
    m_pCom->GetVal(m_pName, &value);
    return value;
}

inline CComRead::operator REF()
{
    return static_cast<int>(*this);
}

inline CComRead::operator float()
{
    float value = 0;
    m_pCom->GetVal(m_pName, &value);
    return value;
}

inline CComRead::operator int*()
{
    return reinterpret_cast<int*>(m_pCom->GetValPtr(m_pName, CCOM_FORMAT_int32));
}

inline CComRead::operator char*()
{
    return m_pCom->GetValPtr(m_pName, CCOM_FORMAT_CHAR);
}

class CCom : public CSharedCom
{
public:
    CCom();
    CCom(CCom* pCopyFrom);
    virtual ~CCom();
    virtual void Save(ZSaveGame* pSaveGame);
    virtual void Load(ZLoadGame* pLoadGame);
    virtual void CopyAll(CCom* pCopyFrom);
    virtual void Clear();
    virtual void PrintStatus();
    virtual bool RemoveVal(const char* pValName, int lValNameLen);
    virtual bool Exists(const char* pValName, int lValNameLen) const;

protected:
    virtual void AddValOfType(const char* pValName, int lValNameLen,
        CCOMTypeCast* CCTCType, int lDataLen, const char* pData);
    virtual ComValueInfo* GetpVal(const char* pValName, int lValNameLen) const;
    void* Alloc(unsigned int lSize);
    void Free(void* pMemory);

    char m_Memory[16384];
    char* m_pMemory;

private:
    bool Find(const char* pValName, int lValNameLen, RefRun& RRun, ComValueInfo*& Ref) const;
    REFTAB32 m_ComDat;
    ZOffsetAlloc m_OffsetAlloc;
};

class CGlobalCom : public CSharedCom
{
public:
    CGlobalCom(void* pBuffer, int lBufferSize);
    virtual void Save(ZSaveGame* pSaveGame);
    virtual void Load(ZLoadGame* pLoadGame);
    virtual void Clear();
    virtual void PrintStatus();
    virtual bool RemoveVal(const char* pValName, int lValNameLen);
    virtual bool Exists(const char* pValName, int lValNameLen) const;
    virtual bool EnumKeys(char* output, int maxlen, unsigned int index);

protected:
    virtual void AddValOfType(const char* pValName, int lValNameLen,
        CCOMTypeCast* CCTCType, int lDataLen, const char* pData);
    virtual ComValueInfo* GetpVal(const char* pValName, int lValNameLen) const;

private:
#pragma pack(push, 1)
    // VC6 packs this prefix into five bytes. PS2 uses an eight-byte prefix.
    struct CGlobalComMemInfo
    {
        unsigned int size;
        bool used;
    };
#pragma pack(pop)

    inline CGlobalComMemInfo* Find(const char* pValName, int lValNameLen) const;
    void Append(ComValueInfo* pNewVal);
    inline void Defrag();

    unsigned int maxSize;
    char* memory;
    unsigned int memoryWritePtr;
};

#endif
