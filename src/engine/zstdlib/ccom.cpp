#ifndef REH2_RENDER_D3D
#include "engine/system/module_new.h"
#endif
#include "ccom_read.inl"
#include "reftab_run.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"

#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zgeom.h"
#include "zstring.h"

#include "engine/system/module_debug.h"

// Four-character constants are read from the high byte down when matching a name.
// The 18 records agree with PS2 .data at 0x47e230.
CCOMTypeCast CCOMTypeTable[] =
{
    { 'b   ', 1, CCOM_TYPE_BOOL,         4, CCOM_FORMAT_BOOL },
    { 'c   ', 1, CCOM_TYPE_CHAR,         4, CCOM_FORMAT_CHAR },
    { 'l   ', 1, CCOM_TYPE_INT32,        4, CCOM_FORMAT_int32 },
    { 'f   ', 1, CCOM_TYPE_FLOAT,        4, CCOM_FORMAT_FLOAT },
    { 'r   ', 1, CCOM_TYPE_REF,          4, CCOM_FORMAT_int32 },
    { 'p   ', 1, CCOM_TYPE_PTR,          4, CCOM_FORMAT_CLASS | CCOM_FORMAT_FLOAT |
                                           CCOM_FORMAT_int32 | CCOM_FORMAT_CHAR },
    { 'v3  ', 2, CCOM_TYPE_V3,          12, CCOM_FORMAT_FLOAT },
    { 'fv3 ', 3, CCOM_TYPE_FV3,         12, CCOM_FORMAT_FLOAT },
    { 'm33 ', 3, CCOM_TYPE_M33,         36, CCOM_FORMAT_FLOAT },
    { 'fm33', 4, CCOM_TYPE_FM33,        36, CCOM_FORMAT_FLOAT },
    { 'str ', 3, CCOM_TYPE_STRING,       0, CCOM_FORMAT_CHAR },
    { 'blk ', 3, CCOM_TYPE_BLOCK,        0, CCOM_FORMAT_CHAR },
    { 'file', 4, CCOM_TYPE_FILE,         0, CCOM_FORMAT_CHAR },
    { 'data', 4, CCOM_TYPE_DATA,         0, CCOM_FORMAT_int32 },
    { 'gref', 4, CCOM_TYPE_GEOMREF,      4, CCOM_FORMAT_int32 },
    { 'grft', 4, CCOM_TYPE_GEOMREFTAB,   0, CCOM_FORMAT_int32 },
    { 'zmsg', 4, CCOM_TYPE_ZMSG,         2, CCOM_FORMAT_int32 },
    { 'sref', 4, CCOM_TYPE_SNDREF,       4, CCOM_FORMAT_int32 }
};

static const int lNrTypes = sizeof(CCOMTypeTable) / sizeof(CCOMTypeTable[0]);

inline int CSharedCom::GetVal(char* pDst, const char* pValName, CCOMFormat eFormat) const
{
    ComValueInfo* pVal = GetpVal(pValName, 0);
    if (!pVal)
        return 0;
    if (!(pVal->lType->eCComFormat & eFormat))
        g_pSysCom->MKeyExit("CSharedCom GetVal error: %s doesn't match type given", pValName);
    memcpy(pDst, reinterpret_cast<char*>(pVal + 1) + pVal->lNameLen, pVal->lDataLen);
    return pVal->lDataLen;
}

void CSharedCom::SetVal(const char* pValName, bool Val, CCOMType CCT)
{
    int b0 = Val;
    AddValOfType(pValName, CCOM_FORMAT_BOOL, CCT, reinterpret_cast<const char*>(&b0), 0);
}

void CSharedCom::SetVal(const char* pValName, char Val, CCOMType CCT)
{
    AddValOfType(pValName, CCOM_FORMAT_CHAR, CCT, reinterpret_cast<const char*>(&Val), 0);
}

void CSharedCom::SetVal(const char* pValName, unsigned int Val, CCOMType CCT)
{
    AddValOfType(pValName, CCOM_FORMAT_int32, CCT, reinterpret_cast<const char*>(&Val), 0);
}

void CSharedCom::SetVal(const char* pValName, int Val, CCOMType CCT)
{
    AddValOfType(pValName, CCOM_FORMAT_int32, CCT, reinterpret_cast<const char*>(&Val), 0);
}

void CSharedCom::SetVal(const char* pValName, float Val, CCOMType CCT)
{
    AddValOfType(pValName, CCOM_FORMAT_FLOAT, CCT, reinterpret_cast<const char*>(&Val), 0);
}

void CSharedCom::SetVal(const char* pValName, bool Val)
{
    AddVal(pValName, CCOM_FORMAT_BOOL, reinterpret_cast<const char*>(&Val), 0);
}

void CSharedCom::SetVal(const char* pValName, char Val)
{
    AddVal(pValName, CCOM_FORMAT_CHAR, reinterpret_cast<const char*>(&Val), 0);
}

void CSharedCom::SetVal(const char* pValName, int Val)
{
    AddVal(pValName, CCOM_FORMAT_int32, reinterpret_cast<const char*>(&Val), 0);
}

void CSharedCom::SetVal(const char* pValName, float Val)
{
    AddVal(pValName, CCOM_FORMAT_FLOAT, reinterpret_cast<const char*>(&Val), 0);
}

void CSharedCom::SetVal(const char* pValName, REFTAB* pRefTab, CCOMType CCT)
{
    unsigned int lSize = pRefTab->Count() * 4 + 4;
    unsigned int* pData = static_cast<unsigned int*>(_alloca(lSize * 4));
    *pData = lSize;
    unsigned int index = 1;
    RefRun RRun;
    REH2_FOR_EACH_REF(pRefTab, RRun, Ref)
        pData[index++] = Ref;
    AddValOfType(pValName, CCOM_FORMAT_int32, CCT, reinterpret_cast<const char*>(pData), 0);
}

void CSharedCom::SetVal(const char* pValName, const char* Val, CCOMType CCT)
{
    AddValOfType(pValName, CCOM_FORMAT_CHAR, CCT, Val, 0);
}

void CSharedCom::SetVal(const char* pValName, const int* Val, CCOMType CCT)
{
    AddValOfType(pValName, CCOM_FORMAT_int32, CCT, reinterpret_cast<const char*>(Val), 0);
}

void CSharedCom::SetVal(const char* pValName, const char* Val)
{
    AddVal(pValName, CCOM_FORMAT_CHAR, Val, 0);
}

void CSharedCom::SetVal(const char* pValName, const int* Val)
{
    AddVal(pValName, CCOM_FORMAT_int32, reinterpret_cast<const char*>(Val), 0);
}

void CSharedCom::SetVal(const char* pValName, const float* Val)
{
    AddVal(pValName, CCOM_FORMAT_FLOAT, reinterpret_cast<const char*>(Val), 0);
}

void CSharedCom::SetVal(const char* pValName, const char* Val, int lNrVals, CCOMType CCT)
{
    AddValOfType(pValName, CCOM_FORMAT_CHAR, CCT, Val, lNrVals);
}

void CSharedCom::SetVal(const char* pValName, const int* Val, int lNrVals, CCOMType CCT)
{
    AddValOfType(pValName, CCOM_FORMAT_int32, CCT, reinterpret_cast<const char*>(Val), lNrVals * 4);
}

void CSharedCom::SetVal(const char* pValName, const float* Val, int lNrVals, CCOMType CCT)
{
    AddValOfType(pValName, CCOM_FORMAT_FLOAT, CCT, reinterpret_cast<const char*>(Val), lNrVals * 4);
}

void CSharedCom::SetVal(const char* pValName, const char* Val, int lNrVals)
{
    AddVal(pValName, CCOM_FORMAT_CHAR, Val, lNrVals);
}

void CSharedCom::SetVal(const char* pValName, const int* Val, int lNrVals)
{
    AddVal(pValName, CCOM_FORMAT_int32, reinterpret_cast<const char*>(Val), lNrVals * 4);
}

void CSharedCom::SetVal(const char* pValName, const float* Val, int lNrVals)
{
    // Both Windows and PS2 0x3e8600 pass CHAR for this float array overload.
    AddVal(pValName, CCOM_FORMAT_CHAR, reinterpret_cast<const char*>(Val), lNrVals * 4);
}

int CSharedCom::GetVal(const char* pValName, bool* Dst) const
{
    int b0 = *Dst;
    int size = GetVal(reinterpret_cast<char*>(&b0), pValName, CCOM_FORMAT_BOOL);
    *Dst = b0 != 0;
    return size;
}

int CSharedCom::GetVal(const char* pValName, char* Dst) const
{
    return GetVal(Dst, pValName, CCOM_FORMAT_CHAR);
}

int CSharedCom::GetVal(const char* pValName, int* Dst) const
{
    return GetVal(reinterpret_cast<char*>(Dst), pValName, CCOM_FORMAT_int32);
}

int CSharedCom::GetVal(const char* pValName, float* Dst) const
{
    return GetVal(reinterpret_cast<char*>(Dst), pValName, CCOM_FORMAT_FLOAT);
}

int CSharedCom::GetVal(const char* pValName, bool** Dst) const
{
    return GetVal(reinterpret_cast<char*>(Dst), pValName, CCOM_FORMAT_BOOL);
}

int CSharedCom::GetVal(const char* pValName, char** Dst) const
{
    return GetVal(reinterpret_cast<char*>(Dst), pValName, CCOM_FORMAT_CHAR);
}

int CSharedCom::GetVal(const char* pValName, int** Dst) const
{
    return GetVal(reinterpret_cast<char*>(Dst), pValName, CCOM_FORMAT_int32);
}

int CSharedCom::GetVal(const char* pValName, float** Dst) const
{
    return GetVal(reinterpret_cast<char*>(Dst), pValName, CCOM_FORMAT_FLOAT);
}

inline CCOMTypeCast* CSharedCom::GetTypeCast(CCOMType eCComType) const
{
    for (int a = 0; a != lNrTypes; ++a)
        if (CCOMTypeTable[a].eCComType == eCComType)
            return CCOMTypeTable + a;
    return 0;
}

inline void CSharedCom::AddValOfType(const char* pValName, int lValNameLen,
    CCOMType CCTType, int lDataLen, const char* pData)
{
    AddValOfType(pValName, lValNameLen, GetTypeCast(CCTType), lDataLen, pData);
}

void CSharedCom::SetVal(const char* pValName, int lValNameLen, const char* Val, int lLen)
{
    AddValOfType(pValName, lValNameLen, CCOM_TYPE_BLOCK, lLen, Val);
}

int CSharedCom::GetVal(char* pDst, const char* pValName, int lValNameLen) const
{
    ComValueInfo* pVal = GetpVal(pValName, lValNameLen);
    if (!pVal)
        return 0;
    memcpy(pDst, reinterpret_cast<char*>(pVal + 1) + pVal->lNameLen, pVal->lDataLen);
    return pVal->lDataLen;
}

char* CSharedCom::GetVal(const char* pValName) const
{
    return GetValPtr(pValName, CCOM_FORMAT_CHAR);
}

char* CSharedCom::GetValPtr(const char* pValName, CCOMFormat eFormat) const
{
    ComValueInfo* pVal = GetpVal(pValName, 0);
    if (!pVal)
        return 0;
    return reinterpret_cast<char*>(pVal + 1) + pVal->lNameLen;
}

inline void CSharedCom::StoreValue(const char* pValName, CCOMFormat eFormat,
    CCOMTypeCast* namedType, const char*& pVal, int& lDataLen)
{
    if (!(namedType->eCComFormat & eFormat))
        g_pSysCom->MKeyExit("CSharedCom SetVal error: %s doesn't match type given", pValName);
    const char* pVal1 = pVal;
    if (namedType->eCComType == CCOM_TYPE_PTR)
        pVal1 = reinterpret_cast<const char*>(&pVal);
    int lValNameLen = strlen(pValName) + 1;
    if (!lDataLen)
    {
        lDataLen = namedType->eLen;
        if (!lDataLen)
        {
            switch (namedType->eCComType)
            {
            case CCOM_TYPE_STRING:
            case CCOM_TYPE_FILE:
                lDataLen = strlen(pVal1) + 1;
                break;
            case CCOM_TYPE_DATA:
            case CCOM_TYPE_GEOMREFTAB:
                lDataLen = *reinterpret_cast<const int*>(pVal1);
                break;
            default:
                g_pSysCom->MKeyExit("CSharedCom error!!");
            }
        }
    }
    AddValOfType(pValName, lValNameLen, namedType->eCComType, lDataLen, pVal1);
}

void CSharedCom::AddValOfType(const char* pValName, CCOMFormat eFormat, CCOMType eCComType,
    const char* pVal, int lDataLen)
{
    StoreValue(pValName, eFormat, GetTypeCast(eCComType), pVal, lDataLen);
}

void CSharedCom::AddVal(const char* pValName, CCOMFormat eFormat, const char* pVal, int lDataLen)
{
    StoreValue(pValName, eFormat, GetTypeCast(pValName), pVal, lDataLen);
}

int CSharedCom::GetDataLen(const char* pValName) const
{
    ComValueInfo* pVal = GetpVal(pValName, 0);
    if (!pVal)
        return 0;
    return pVal->lDataLen;
}

// SLUS 0x3e8ce0. The destination receives the caller's name length,
// while the payload starts after the source's stored name.
inline void CSharedCom::CpyVal(const CSharedCom* pFillFrom, const char* pValName, int lValNameLen)
{
    ComValueInfo* pSrc = pFillFrom->GetpVal(pValName, lValNameLen);
    if (pSrc)
        AddValOfType(pValName, lValNameLen, pSrc->lType, pSrc->lDataLen,
            reinterpret_cast<const char*>(pSrc + 1) + pSrc->lNameLen);
}

CCOMTypeCast* CSharedCom::GetTypeCast(const char* pValName) const
{
    if (pValName)
    {
        int lBestFit = -1;
        int lBestLen = 0;
        for (int a = 0; a != lNrTypes; ++a)
        {
            int l = CCOMTypeTable[a].lTypeLen;
            int b;
            for (b = 0; b != l; ++b)
                if (pValName[b] != CCOMTypeTable[a].bLetters[3 - b])
                    break;
            if (b == CCOMTypeTable[a].lTypeLen && lBestLen < b)
            {
                lBestLen = b;
                lBestFit = a;
            }
        }
        if (lBestFit != -1)
            return CCOMTypeTable + lBestFit;
    }
    return 0;
}

CCom::CCom()
    : m_OffsetAlloc(0, sizeof(m_Memory), 16)
{
    m_pMemory = m_Memory;
}

#include "ccom.inl"

// SLUS CCom constructor 0x3E8FF0. Unlike the default
// constructor it enters CopyAll without assigning m_pMemory.
inline CCom::CCom(CCom* pCopyFrom)
    : m_OffsetAlloc(0, sizeof(m_Memory), 16)
{
    CopyAll(pCopyFrom);
}

CCom::~CCom()
{
    Clear();
}

inline void* CCom::Alloc(unsigned int lSize)
{
    // The aligned allocation size includes its four-byte prefix.
    lSize = (lSize + sizeof(unsigned int) + 3) & ~3;
    unsigned int lOffset = m_OffsetAlloc.Alloc(lSize, true);
    unsigned int* pMemory = reinterpret_cast<unsigned int*>(m_pMemory + lOffset);
    *pMemory = lSize;
    return pMemory + 1;
}

inline void CCom::Free(void* pMemory)
{
    unsigned int* pMemory1 = static_cast<unsigned int*>(pMemory) - 1;
    unsigned int lLength = *pMemory1;
    unsigned int lOffset = reinterpret_cast<char*>(pMemory1) - m_pMemory;
    m_OffsetAlloc.Free(lOffset, lLength);
}

inline void CCom::Clear()
{
    m_OffsetAlloc.Reset(0, sizeof(m_Memory));
    m_ComDat.Clear();
    m_pMemory = m_Memory;
}

void CCom::CopyAll(CCom* pCopyFrom)
{
    REFTAB* pSourceComDat = &pCopyFrom->m_ComDat;
    if (!pSourceComDat)
        return;
    RefRun RRun;
    REH2_FOR_EACH_REF(pSourceComDat, RRun, value)
    {
        ComValueInfo* Ref = reinterpret_cast<ComValueInfo*>(value);
        int totalsize = sizeof(ComValueInfo) + Ref->lNameLen + Ref->lDataLen;
        void* pNewVal = Alloc(totalsize);
        memcpy(pNewVal, Ref, totalsize);
        m_ComDat.Add(reinterpret_cast<unsigned int>(pNewVal));
    }
}

// Both stores put the name and data immediately after the descriptor.
// The helper name is inferred.
static inline void InitComValue(ComValueInfo* pNewVal, const char* pValName, int lValNameLen,
    CCOMTypeCast* CCTCType, int lDataLen, const char* pData)
{
    char* name = reinterpret_cast<char*>(pNewVal + 1);
    memcpy(name, pValName, lValNameLen);
    memcpy(name + lValNameLen, pData, lDataLen);
    pNewVal->lType = CCTCType;
    pNewVal->lDataLen = lDataLen;
    pNewVal->lNameLen = lValNameLen;
}

void CCom::AddValOfType(const char* pValName, int lValNameLen,
    CCOMTypeCast* CCTCType, int lDataLen, const char* pData)
{
    RemoveVal(pValName, 0);
    ComValueInfo* pNewVal = static_cast<ComValueInfo*>(Alloc(sizeof(ComValueInfo) + lValNameLen + lDataLen));
    InitComValue(pNewVal, pValName, lValNameLen, CCTCType, lDataLen, pData);
    m_ComDat.Add(reinterpret_cast<unsigned int>(pNewVal));
}

void CCom::Save(ZSaveGame* pSaveGame)
{
    REFTAB* tab = &m_ComDat;
    if (tab)
    {
        RefRun RRun;
        tab->RunInitNxtRef(&RRun);
        ComValueInfo* Ref = reinterpret_cast<ComValueInfo*>(tab->RunNxtRef(&RRun));
        while (RRun._RunPtr)
        {
            int totalsize = sizeof(ComValueInfo) + Ref->lNameLen + Ref->lDataLen;
            pSaveGame->Add(&totalsize, 4);
            pSaveGame->Add(Ref, totalsize);
            *pSaveGame << static_cast<unsigned int>(Ref->lType - CCOMTypeTable);
            Ref = reinterpret_cast<ComValueInfo*>(tab->RunNxtRef(&RRun));
        }
    }
    int lEnd = -1;
    pSaveGame->Add(&lEnd, 4);
}

void CCom::Load(ZLoadGame* pLoadGame)
{
    Clear();
    int totalsize;
    pLoadGame->Get(&totalsize, 4);
    while (totalsize != -1)
    {
        ComValueInfo* pInf = static_cast<ComValueInfo*>(Alloc(totalsize));
        pLoadGame->Get(pInf, totalsize);
        unsigned int index;
        *pLoadGame >> index;
        pInf->lType = &CCOMTypeTable[index];
        m_ComDat.Add(reinterpret_cast<unsigned int>(pInf));
        pLoadGame->Get(&totalsize, 4);
    }
}

inline bool CCom::Find(const char* pValName, int lValNameLen, RefRun& RRun, ComValueInfo*& Ref) const
{
    if (!lValNameLen)
        lValNameLen = strlen(pValName) + 1;
    REFTAB* tab = const_cast<REFTAB32*>(&m_ComDat);
    if (tab)
    {
        tab->RunInitNxtRef(&RRun);
        Ref = reinterpret_cast<ComValueInfo*>(tab->RunNxtRef(&RRun));
        while (RRun._RunPtr)
        {
            if (SameName(pValName, lValNameLen, Ref))
                return true;
            Ref = reinterpret_cast<ComValueInfo*>(tab->RunNxtRef(&RRun));
        }
    }
    return false;
}

bool CCom::RemoveVal(const char* pValName, int lValNameLen)
{
    RefRun RRun;
    ComValueInfo* Ref;
    if (!Find(pValName, lValNameLen, RRun, Ref))
        return false;
    Free(Ref);
    m_ComDat.RunDelRef(&RRun);
    return true;
}

bool CCom::Exists(const char* pValName, int lValNameLen) const
{
    RefRun RRun;
    ComValueInfo* Ref;
    return Find(pValName, lValNameLen, RRun, Ref);
}

ComValueInfo* CCom::GetpVal(const char* pValName, int lValNameLen) const
{
    RefRun RRun;
    ComValueInfo* Ref;
    if (Find(pValName, lValNameLen, RRun, Ref))
        return Ref;
    return 0;
}

void CCom::PrintStatus()
{
    REFTAB* tab = &m_ComDat;
    if (!tab)
        return;
    RefRun RRun;
    REH2_FOR_EACH_REF(tab, RRun, value)
    {
        ComValueInfo* Ref = reinterpret_cast<ComValueInfo*>(value);
        char* pName = reinterpret_cast<char*>(Ref + 1);
        void* pValue = reinterpret_cast<char*>(Ref) + Ref->lNameLen + sizeof(*Ref);
        char strType[5] = {
            Ref->lType->bLetters[3], Ref->lType->bLetters[2],
            Ref->lType->bLetters[1], Ref->lType->bLetters[0], 0
        };
        char Name[1024];
        char buf[10000];
        buf[0] = 0;
        switch (Ref->lType->eCComType)
        {
        case CCOM_TYPE_INT32:
        {
            int lNrVals = Ref->lDataLen / sizeof(int);
            if (lNrVals != 1)
            {
                g_pSysInterface->BeforeFormat()->SPrintF(Name, "%s[%d]", pName, lNrVals);
                for (int a = 0; a != lNrVals; ++a)
                    g_pSysInterface->BeforeFormat()->SPrintF(buf, "%s%d,", buf, static_cast<int*>(pValue)[a]);
                buf[strlen(buf) - 1] = 0;
            }
            break;
        }
        case CCOM_TYPE_FLOAT:
        {
            int lNrVals = Ref->lDataLen / sizeof(float);
            if (lNrVals != 1)
            {
                g_pSysInterface->BeforeFormat()->SPrintF(Name, "%s[%d]", pName, lNrVals);
                for (int a = 0; a != lNrVals; ++a)
                    g_pSysInterface->BeforeFormat()->SPrintF(buf, "%s%.1f,", buf, static_cast<float*>(pValue)[a]);
                buf[strlen(buf) - 1] = 0;
            }
            break;
        }
        case CCOM_TYPE_GEOMREF:
        {
            ZGEOM* pZGeom = g_pSysInterface->m_engine->GeomRefToPtr(*static_cast<unsigned int*>(pValue));
            if (pZGeom)
                static_cast<char*>(pZGeom->CalcTotalName(true));
            break;
        }
        case CCOM_TYPE_GEOMREFTAB:
            ModuleDebugBreak();
            break;
        }
    }
}

CGlobalCom::CGlobalCom(void* pBuffer, int lBufferSize)
{
    maxSize = lBufferSize;
    memory = static_cast<char*>(pBuffer);
    memoryWritePtr = 0;
}

void CGlobalCom::Save(ZSaveGame* pSaveGame)
{
    unsigned int ptr = 0;
    while (ptr < memoryWritePtr)
    {
        CGlobalComMemInfo* gcmi = reinterpret_cast<CGlobalComMemInfo*>(memory + ptr);
        ptr += gcmi->size;
        if (gcmi->used)
        {
            ComValueInfo* pInf = reinterpret_cast<ComValueInfo*>(gcmi + 1);
            int totalsize = sizeof(ComValueInfo) + pInf->lNameLen + pInf->lDataLen;
            pSaveGame->Add(&totalsize, 4);
            pSaveGame->Add(pInf, totalsize);
            *pSaveGame << static_cast<unsigned int>(pInf->lType - CCOMTypeTable);
        }
    }
    int lEnd = -1;
    pSaveGame->Add(&lEnd, 4);
}

void CGlobalCom::Load(ZLoadGame* pLoadGame)
{
    Clear();
    int totalsize;
    pLoadGame->Get(&totalsize, 4);
    while (totalsize != -1)
    {
        ComValueInfo* pInf = static_cast<ComValueInfo*>(_alloca(totalsize));
        pLoadGame->Get(pInf, totalsize);
        unsigned int index;
        *pLoadGame >> index;
        pInf->lType = &CCOMTypeTable[index];
        Append(pInf);
        pLoadGame->Get(&totalsize, 4);
    }
}

void CGlobalCom::AddValOfType(const char* pValName, int lValNameLen,
    CCOMTypeCast* CCTCType, int lDataLen, const char* pData)
{
    ComValueInfo* pInf = static_cast<ComValueInfo*>(_alloca(lValNameLen + lDataLen + sizeof(ComValueInfo)));
    InitComValue(pInf, pValName, lValNameLen, CCTCType, lDataLen, pData);
    Append(pInf);
}

inline void CGlobalCom::Defrag()
{
    unsigned int nwp = 0;
    unsigned int ptr = 0;
    while (ptr < memoryWritePtr)
    {
        CGlobalComMemInfo* src = reinterpret_cast<CGlobalComMemInfo*>(memory + ptr);
        ptr += src->size;
        if (src->used)
        {
            char* dst = memory + nwp;
            nwp += src->size;
            if (ptr != nwp)
                memmove(dst, src, src->size);
        }
    }
    memoryWritePtr = nwp;
}

inline CGlobalCom::CGlobalComMemInfo* CGlobalCom::Find(const char* pValName, int lValNameLen) const
{
    if (!lValNameLen)
        lValNameLen = strlen(pValName) + 1;
    unsigned int ptr = 0;
    if (memoryWritePtr > 0)
    {
        do
        {
            CGlobalComMemInfo* gcmi = reinterpret_cast<CGlobalComMemInfo*>(memory + ptr);
            ptr += gcmi->size;
            ComValueInfo* pVal = reinterpret_cast<ComValueInfo*>(gcmi + 1);
            if (gcmi->used && SameName(pValName, lValNameLen, pVal))
                return gcmi;
        }
        while (ptr < memoryWritePtr);
    }
    return 0;
}

void CGlobalCom::Append(ComValueInfo* pNewVal)
{
    unsigned int sz = sizeof(CGlobalComMemInfo) + sizeof(ComValueInfo) + pNewVal->lNameLen + pNewVal->lDataLen;
    CGlobalComMemInfo* gcmi = Find(reinterpret_cast<char*>(pNewVal + 1), pNewVal->lNameLen);
    bool alloc = true;
    if (gcmi)
    {
        if (gcmi->size == sz)
            alloc = false;
        else
            gcmi->used = false;
    }
    if (alloc)
    {
        if (memoryWritePtr + sz > maxSize)
        {
            Defrag();
            if (memoryWritePtr + sz > maxSize)
            {
                ModuleDebugBreak();
                return;
            }
        }
        gcmi = reinterpret_cast<CGlobalComMemInfo*>(memory + memoryWritePtr);
        memoryWritePtr += sz;
        gcmi->size = sz;
        gcmi->used = true;
    }
    memcpy(gcmi + 1, pNewVal, sz - sizeof(CGlobalComMemInfo));
}

void CGlobalCom::PrintStatus()
{
    Defrag();
    unsigned int ptr = 0;
    while (ptr < memoryWritePtr)
        ptr += reinterpret_cast<CGlobalComMemInfo*>(memory + ptr)->size;
}

bool CGlobalCom::EnumKeys(char* output, int maxlen, unsigned int index)
{
    unsigned int ptr = 0;
    while (ptr < memoryWritePtr)
    {
        CGlobalComMemInfo* gcmi = reinterpret_cast<CGlobalComMemInfo*>(memory + ptr);
        ptr += gcmi->size;
        if (gcmi->used)
        {
            if (index)
            {
                --index;
                continue;
            }
            ComValueInfo* info = reinterpret_cast<ComValueInfo*>(gcmi + 1);
            if (info->lNameLen + 1 > maxlen)
                ModuleDebugBreak();
            memcpy(output, info + 1, info->lNameLen);
            output[info->lNameLen] = 0;
            return true;
        }
    }
    return false;
}

ComValueInfo* CGlobalCom::GetpVal(const char* pValName, int lValNameLen) const
{
    CGlobalComMemInfo* gcmi = Find(pValName, lValNameLen);
    return gcmi ? reinterpret_cast<ComValueInfo*>(gcmi + 1) : 0;
}

bool CGlobalCom::RemoveVal(const char* pValName, int lValNameLen)
{
    CGlobalComMemInfo* gcmi = Find(pValName, lValNameLen);
    if (!gcmi)
        return false;
    gcmi->used = false;
    return true;
}

bool CGlobalCom::Exists(const char* pValName, int lValNameLen) const
{
    return Find(pValName, lValNameLen) ? true : false;
}

void CGlobalCom::Clear()
{
    memoryWritePtr = 0;
}
