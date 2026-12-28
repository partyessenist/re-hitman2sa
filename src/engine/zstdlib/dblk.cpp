#include "dblk.h"
#include "dbdata.h"
#include "engine/system/sysinterface.h"
#include "engine/system/syscom.h"
#include "engine/system/module_debug.h"
#include "reftab.h"
#include <string.h>

inline DBLK::DBLK()
{
    m_lLength = 0;
}

DBLK::DBLK(void* Data)
{
    SetDataBlock(Data);
}

void DBLK::SetDataBlock(void* Data)
{
    DataBlockHeader* header = static_cast<DataBlockHeader*>(Data);
    int lControl = header->control;
    m_lLength = (lControl & DataBlockHeader::SizeMask) - sizeof(DataBlockHeader);
    m_pDataBlockStart = m_pDataBlock = reinterpret_cast<DATABLOCK*>(header->Payload());
}

// SLUS 0x3e5550. No separate Windows body has been identified.
inline unsigned int DBLK::GetTotalSize()
{
    return m_lLength + sizeof(DataBlockHeader);
}

MYSTR DBLK::ConvertFileName(const char* pFileName)
{
    return g_pSysInterface->ConvertFileName(pFileName);
}

inline int DBLK::GetCurOffset()
{
    return m_pDataBlock - m_pDataBlockStart;
}

inline void DBLK::SetCurOffset(int Offset)
{
    m_pDataBlock = m_pDataBlockStart + Offset;
}

void* DBLK::GetDataBlockPtr()
{
    return m_pDataBlock;
}

unsigned char DBLK::GetType()
{
    if (!m_lLength)
        return DataTag::End;
    return m_pDataBlock->GetType();
}

void DBLK::NextBlock()
{
    FindNext(DataTag::None);
    if (m_pDataBlock->GetType() != DataTag::End)
        Next();
}

void DBLK::Next()
{
    m_pDataBlock = (DATABLOCK*)((char*)m_pDataBlock + GetLen() + 1);
}

void DBLK::FindNext(unsigned char Type)
{
    while (m_pDataBlock->GetType() != DataTag::End && m_pDataBlock->GetType() != Type)
        Next();
}

static inline void TypeMismatch()
{
    ModuleDebugBreak();
    g_pSysCom->MKeyExit("DATABLOCK type mismatch\n");
}

inline void DBLK::Get()
{
    if (m_pDataBlock->GetType() != DataTag::None)
    {
        DumpDataBlock();
        TypeMismatch();
    }
    Next();
}

unsigned int DBLK::GetLen()
{
    switch (m_pDataBlock->GetType())
    {
    case DataTag::Data:
    case DataTag::GeomRefTab:
    case DataTag::Script:
        // Calling At here changes inlining in Goto.
        return reinterpret_cast<const DataBlockWord*>(m_pDataBlock + 1)->value;
    case DataTag::Double:
        return 8;
    case DataTag::Float:
    case DataTag::Long:
    case DataTag::GeomRef:
    case DataTag::ZMsg:
    case DataTag::SndRef:
        return 4;
    case DataTag::String:
    case DataTag::File:
        return strlen((char*)(m_pDataBlock + 1)) + 1;
    default:
        return 0;
    }
}

static inline void RemapGeometry(DataBlockWord* pData, const unsigned int* pGeomRefRemap,
                                 unsigned int lNrGeomRefs, bool bTestRefBits)
{
    // A nonzero packed geometry reference is a one-based tree index.
    enum { ReferenceBit = 0x80000000, IndexMask = 0x7fffffff };
    unsigned int lIndex = pData->value;
    if (!bTestRefBits || (lIndex & ReferenceBit))
    {
        lIndex &= IndexMask;
        if (lIndex)
        {
            if (lIndex > lNrGeomRefs)
                pData->value = 0;
            else
                pData->value = pGeomRefRemap[lIndex - 1];
        }
    }
}

inline void DBLK::Reset()
{
    m_pDataBlock = m_pDataBlockStart;
}

void DBLK::LookupRemap(const unsigned int* pGeomRefRemap, unsigned int lNrGeomRefs,
                       const unsigned int* pMsgRemap, REFTAB* pSndRemap, bool bTestRefBits)
{
    Reset();
    while (m_pDataBlock->GetType() != DataTag::End)
    {
        switch (m_pDataBlock->GetType())
        {
        case DataTag::Script:
        {
            char* pBlk = (char*)GetDataBlockPtr();
            int lDataLength = DataBlockValue<int>::At(pBlk + 1)->value;
            if (lDataLength > 4)
            {
                DBLK block(pBlk + 1);
                block.LookupRemap(pGeomRefRemap, lNrGeomRefs, pMsgRemap, 0, false);
            }
            break;
        }
        case DataTag::SndRef:
            if (pSndRemap)
            {
                DataBlockWord* pData = DataBlockWord::At(m_pDataBlock + 1);
                unsigned int Ref = pData->value;
                pData->value = 0;
                RefRun RRun;
                pSndRemap->RunInitNxtRef(&RRun);
                unsigned int* pRemap;
                while ((pRemap = (unsigned int*)pSndRemap->RunNxtRefPtr(&RRun)) != 0)
                {
                    if (Ref == pRemap[0])
                    {
                        pData->value = pRemap[1];
                        break;
                    }
                }
            }
            break;
        case DataTag::ZMsg:
            if (pMsgRemap)
            {
                DataBlockWord* pData = DataBlockWord::At(m_pDataBlock + 1);
                unsigned int Ref = pData->value;
                if (Ref)
                    pData->value = pMsgRemap[Ref];
            }
            break;
        case DataTag::GeomRef:
        {
            DataBlockWord* pData = DataBlockWord::At(m_pDataBlock + 1);
            RemapGeometry(pData, pGeomRefRemap, lNrGeomRefs, bTestRefBits);
            break;
        }
        case DataTag::GeomRefTab:
        {
            int lCount = (GetLen() >> 2) - 1;
            DataBlockWord* pData = DataBlockWord::At(m_pDataBlock + 5);
            for (int a = 0; a != lCount; ++a)
            {
                RemapGeometry(pData, pGeomRefRemap, lNrGeomRefs, bTestRefBits);
                ++pData;
            }
            break;
        }
        }
        Next();
    }
    Reset();
}

bool DBLK::Goto(int lCount)
{
    if (lCount < 0)
    {
        // The original format assumes at most 64 variables in this block.
        DATABLOCK* VarList[64];
        int lVarCount = 0;
        while (m_pDataBlock->GetType() != DataTag::None && m_pDataBlock->GetType() != DataTag::End)
        {
            VarList[lVarCount++] = m_pDataBlock;
            Next();
            while (m_pDataBlock->IsSameArray())
                Next();
        }
        if (lVarCount < -lCount)
            return false;
        m_pDataBlock = VarList[lVarCount + lCount];
        return true;
    }

    while (lCount--)
    {
        if (m_pDataBlock->GetType() == DataTag::None || m_pDataBlock->GetType() == DataTag::End)
            return false;
        Next();
        while (m_pDataBlock->IsSameArray())
            Next();
    }
    return true;
}

// SLUS reads the eight bytes individually. The packed expression keeps
// VC6's two integer moves for double output and x87 conversion for float.
#define GetOddDouble(pOddData) DataBlockValue<double>::At(pOddData)->value

void DBLK::Get(double* Dat, int nr)
{
    switch (m_pDataBlock->GetType())
    {
    case DataTag::Double:
        *Dat = GetOddDouble(m_pDataBlock + 1);
        break;
    case DataTag::Float:
        *Dat = DataBlockValue<float>::At(m_pDataBlock + 1)->value;
        break;
    case DataTag::Long:
        *Dat = DataBlockValue<int>::At(m_pDataBlock + 1)->value;
        break;
    default:
        DumpDataBlock();
        ModuleDebugBreak();
    }
    Next();
    if (nr != 1)
        Get(Dat + 1, nr - 1);
}

void DBLK::Get(float* Dat, int nr)
{
    switch (m_pDataBlock->GetType())
    {
    case DataTag::Double:
        *Dat = (float)GetOddDouble(m_pDataBlock + 1);
        break;
    case DataTag::Float:
        *Dat = DataBlockValue<float>::At(m_pDataBlock + 1)->value;
        break;
    case DataTag::Long:
        // Unlike the double overload, the Windows conversion zero-extends.
        *Dat = (float)DataBlockWord::At(m_pDataBlock + 1)->value;
        break;
    default:
        DumpDataBlock();
        ModuleDebugBreak();
    }
    Next();
    if (nr != 1)
        Get(Dat + 1, nr - 1);
}

#undef GetOddDouble

// Both unsigned overloads tail-call their signed counterparts on Windows.
void DBLK::Get(unsigned int* Dat, int nr)
{
    Get((int*)Dat, nr);
}

void DBLK::Get(unsigned short* Dat, int nr)
{
    Get((short*)Dat, nr);
}

void DBLK::Get(bool* Dat, int nr)
{
    for (int i = 0; i < nr; ++i)
    {
        if (m_pDataBlock->GetType() != DataTag::Long)
        {
            DumpDataBlock();
            ModuleDebugBreak();
        }
        else
            Dat[i] = DataBlockValue<int>::At(m_pDataBlock + 1)->value != 0;
        Next();
    }
}

void DBLK::Get(short* Dat, int nr)
{
    if (m_pDataBlock->GetType() != DataTag::Long && m_pDataBlock->GetType() != DataTag::ZMsg &&
        m_pDataBlock->GetType() != DataTag::SndRef && m_pDataBlock->GetType() != DataTag::GeomRef)
        TypeMismatch();
    switch (m_pDataBlock->GetType())
    {
    case DataTag::ZMsg:
        *Dat = DataBlockValue<short>::At(m_pDataBlock + 1)->value;
        break;
    default:
        DumpDataBlock();
        TypeMismatch();
    }
    Next();
    if (nr != 1)
        Get(Dat + 1, nr - 1);
}

void DBLK::Get(int* Dat, int nr)
{
    if (m_pDataBlock->GetType() != DataTag::Long && m_pDataBlock->GetType() != DataTag::ZMsg &&
        m_pDataBlock->GetType() != DataTag::SndRef && m_pDataBlock->GetType() != DataTag::GeomRef)
        TypeMismatch();
    switch (m_pDataBlock->GetType())
    {
    case DataTag::Long:
        *Dat = DataBlockValue<int>::At(m_pDataBlock + 1)->value;
        break;
    case DataTag::SndRef:
        *Dat = DataBlockWord::At(m_pDataBlock + 1)->value;
        break;
    case DataTag::GeomRef:
        *Dat = DataBlockValue<long>::At(m_pDataBlock + 1)->value;
        break;
    case DataTag::ZMsg:
        *Dat = DataBlockValue<int>::At(m_pDataBlock + 1)->value;
        break;
    default:
        DumpDataBlock();
        TypeMismatch();
    }
    Next();
    if (nr != 1)
        Get(Dat + 1, nr - 1);
}

void DBLK::Get(char* Dat)
{
    if (m_pDataBlock->GetType() != DataTag::String && m_pDataBlock->GetType() != DataTag::File)
    {
        DumpDataBlock();
        TypeMismatch();
    }
    // PS2 also calls strcpy separately on the two paths.
    if (m_pDataBlock->GetType() == DataTag::File)
        strcpy(Dat, (char*)(m_pDataBlock + 1));
    else
        strcpy(Dat, (char*)(m_pDataBlock + 1));
    Next();
}

void DBLK::Get(char** Dat)
{
    if (m_pDataBlock->GetType() != DataTag::String && m_pDataBlock->GetType() != DataTag::File)
    {
        DumpDataBlock();
        TypeMismatch();
    }
    *Dat = (char*)(m_pDataBlock + 1);
    Next();
}

int DBLK::Get(void** Dat)
{
    if (m_pDataBlock->GetType() != DataTag::Data && m_pDataBlock->GetType() != DataTag::Script
        && m_pDataBlock->GetType() != DataTag::GeomRefTab)
    {
        DumpDataBlock();
        TypeMismatch();
    }
    *Dat = m_pDataBlock + 5;
    int lLen = GetLen();
    m_pDataBlock += lLen + 1;
    return lLen - 4;
}

int DBLK::Get(REFTAB* pRefTab)
{
    if (m_pDataBlock->GetType() != DataTag::GeomRefTab)
    {
        DumpDataBlock();
        TypeMismatch();
    }
    int lLen = GetLen();
    int lCount = (lLen >> 2) - 1;
    const DataBlockWord* pData = DataBlockWord::At(m_pDataBlock + 5);
    for (int a = 0; a != lCount; ++a)
    {
        unsigned int Ref = pData[a].value;
        if (Ref)
            pRefTab->Add(Ref);
    }
    m_pDataBlock += lLen + 1;
    return lLen - 4;
}

inline void DBLK::Cut(void* pCut, long lCutSize)
{
    DATABLOCK* pDBEn = m_pDataBlockStart + m_lLength;
    DATABLOCK* pos = static_cast<DATABLOCK*>(pCut);
    if (pos >= m_pDataBlockStart && pos < pDBEn)
    {
        // The earlier PC image copies forward, even for overlapping ranges.
        // SLUS calls memmove. Neither version checks the cut length.
        memcpy(pos, pos + lCutSize, pDBEn - pos - lCutSize);
        m_lLength -= lCutSize;
    }
}

inline ZModifyDataBlock::ZModifyDataBlock()
{
}

inline ZModifyDataBlock::ZModifyDataBlock(void* pData) : DBLK(pData)
{
}

inline void ZModifyDataBlock::Set(unsigned int lValue)
{
    unsigned char type = m_pDataBlock->GetType();
    if (type == DataTag::Long || type == DataTag::GeomRef)
        DataBlockWord::At(m_pDataBlock + 1)->value = lValue;
    Next();
}

inline void ZModifyDataBlock::Set(float fValue)
{
    switch (m_pDataBlock->GetType())
    {
    case DataTag::Float:
        memcpy(m_pDataBlock + 1, &fValue, sizeof(fValue));
        break;
    }
    Next();
}

inline void ZModifyDataBlock::Set(float* pValues, unsigned int lSize)
{
    for (unsigned int a = 0; a != lSize; ++a)
        Set(pValues[a]);
}

inline void ZModifyDataBlock::Set(char* pString, unsigned int lSize)
{
    if (m_pDataBlock->GetType() != DataTag::String)
        return;

    char* pStringDest = reinterpret_cast<char*>(m_pDataBlock + 1);
    if (strlen(pStringDest) < strlen(pString))
        return;

    strcpy(pStringDest, pString);
}

#define REH2_INLINE_MODULE_OPERATORS
#include "engine/system/module_operators.h"
#undef REH2_INLINE_MODULE_OPERATORS

inline void DBLK::DATABLOCK::SetType(unsigned char cType)
{
    m_cType = cType;
}

inline void ZSimpleEditDataBlock::Fdw(unsigned char Type)
{
    unsigned char previous = m_pDataBlock->GetType();
    m_pDataBlock->SetType(Type);
    Next();
    if (previous == DataTag::End)
    {
        m_pDataBlock->SetType(DataTag::End);
        m_lLength = GetCurOffset();
    }
    if (m_lLength > m_lAllocLength)
        g_pSysCom->MKeyExit("lort");
}

inline void ZSimpleEditDataBlock::CheckRoom(int DatLen)
{
    unsigned int WantLen = m_lLength + DatLen + 2;
    if (WantLen >= m_lAllocLength)
    {
        m_lAllocLength = WantLen + 4095;
        int Offset = GetCurOffset();
        m_pDataBlock = new DATABLOCK[m_lAllocLength];
        memcpy(m_pDataBlock, m_pDataBlockStart, m_lLength + 1);
        // SLUS calls scalar delete here.
        delete m_pDataBlockStart;
        m_pDataBlockStart = m_pDataBlock;
        SetCurOffset(Offset);
    }
}

inline void ZSimpleEditDataBlock::Set()
{
    CheckRoom(0);
    Fdw(DataTag::None);
}

inline void ZSimpleEditDataBlock::Set(double Dat)
{
    CheckRoom(8);
    DataBlockValue<double>::At(m_pDataBlock + 1)->value = Dat;
    Fdw(DataTag::Double);
}

inline void ZSimpleEditDataBlock::Set(float Dat)
{
    CheckRoom(4);
    DataBlockValue<float>::At(m_pDataBlock + 1)->value = Dat;
    Fdw(DataTag::Float);
}

inline void ZSimpleEditDataBlock::Set(int Dat)
{
    CheckRoom(4);
    DataBlockValue<int>::At(m_pDataBlock + 1)->value = Dat;
    Fdw(DataTag::Long);
}

inline void ZSimpleEditDataBlock::Set(unsigned int Dat)
{
    CheckRoom(4);
    DataBlockValue<unsigned int>::At(m_pDataBlock + 1)->value = Dat;
    Fdw(DataTag::Long);
}

inline void ZSimpleEditDataBlock::Set(char* pString)
{
    CheckRoom(strlen(pString) + 1);
    strcpy(reinterpret_cast<char*>(m_pDataBlock + 1), pString);
    Fdw(DataTag::String);
}

inline void ZSimpleEditDataBlock::SetGeomRef(long Dat)
{
    CheckRoom(4);
    DataBlockValue<long>::At(m_pDataBlock + 1)->value = Dat;
    Fdw(DataTag::GeomRef);
}

inline void ZSimpleEditDataBlock::SetString(char* pString)
{
    CheckRoom(strlen(pString) + 1);
    strcpy(reinterpret_cast<char*>(m_pDataBlock + 1), pString);
    Fdw(DataTag::String);
}

inline void ZSimpleEditDataBlock::SetMsg(long Dat)
{
    CheckRoom(4);
    DataBlockValue<long>::At(m_pDataBlock + 1)->value = Dat;
    Fdw(DataTag::ZMsg);
}

inline void ZSimpleEditDataBlock::SetSnd(long Dat)
{
    CheckRoom(4);
    DataBlockValue<long>::At(m_pDataBlock + 1)->value = Dat;
    Fdw(DataTag::SndRef);
}

inline void ZSimpleEditDataBlock::SetData(unsigned char cType)
{
    CheckRoom(4);
    DataBlockValue<unsigned long>::At(m_pDataBlock + 1)->value = 4;
    Fdw(cType);
}

// Shared spelling inferred from the loops at SLUS 0x3e7184 and 0x3e7698.
// Both shrinking paths call memcpy, even when the ranges overlap.
static inline void ShiftBlockTail(char* Ptr, long cpylen, long Offset)
{
    if (Offset > 0)
    {
        while (cpylen--)
            Ptr[cpylen + Offset] = Ptr[cpylen];
    }
    else
        memcpy(Ptr + Offset, Ptr, cpylen);
}

inline void ZSimpleEditDataBlock::Set(void* Dat, unsigned long DatLen, unsigned char UseType)
{
    CheckRoom(DatLen + 4);
    if (m_pDataBlock->GetType() != DataTag::End && DatLen + 4 != GetLen())
    {
        char* Ptr = reinterpret_cast<char*>(m_pDataBlock + GetLen());
        long cpylen = reinterpret_cast<char*>(m_pDataBlockStart + m_lLength) - Ptr + 1;
        long Offset = DatLen + 4 - GetLen();
        m_lLength += Offset;
        ShiftBlockTail(Ptr, cpylen, Offset);
    }
    DataBlockValue<unsigned long>::At(m_pDataBlock + 1)->value = DatLen + 4;
    if (DatLen)
        memcpy(m_pDataBlock + 5, Dat, DatLen);
    Fdw(UseType);
}

inline unsigned int ZSimpleEditDataBlock::GetLength()
{
    return m_lLength + 1;
}

inline ZSimpleEditDataBlock::ZSimpleEditDataBlock(void* Data) : DBLK(Data)
{
}

inline ZSimpleEditDataBlock::ZSimpleEditDataBlock()
{
}

inline ZSimpleEditDataBlock::ZSimpleEditDataBlock(void* pData, unsigned int lAllocatedLength)
{
    m_lLength = 0;
    m_pDataBlockStart = m_pDataBlock = static_cast<DATABLOCK*>(pData);
    m_lAllocLength = lAllocatedLength;
    m_pDataBlock->SetType(DataTag::End);
}

inline ZSimpleEditDataBlock2::ZSimpleEditDataBlock2(void* Data) : ZSimpleEditDataBlock(Data)
{
}

inline ZSimpleEditDataBlock2::ZSimpleEditDataBlock2()
{
}

inline ZSimpleEditDataBlock2::ZSimpleEditDataBlock2(void* pData, unsigned int lAllocatedLength)
    : ZSimpleEditDataBlock(pData, lAllocatedLength)
{
}

inline void ZSimpleEditDataBlock2::Set(char* Dat, unsigned char UseType)
{
    CheckRoom(strlen(Dat) + 1);
    if (m_pDataBlock->GetType() != DataTag::End && strlen(Dat) + 1 != GetLen())
    {
        char* Ptr = reinterpret_cast<char*>(m_pDataBlock + GetLen());
        long cpylen = reinterpret_cast<char*>(m_pDataBlockStart + m_lLength) - Ptr + 1;
        long Offset = strlen(Dat) + 1 - GetLen();
        m_lLength += Offset;
        ShiftBlockTail(Ptr, cpylen, Offset);
    }
    strcpy(reinterpret_cast<char*>(m_pDataBlock + 1), Dat);
    Fdw(UseType);
}

static const char* aszDblkNames[] =
{
    "END", "0", "DOUBLE", "FLOAT", "LONG", "STRING", "FILE", "NONE",
    "DATA", "GEOMREF", "GEOMREFTAB", "ZMSG", "SNDREF", "SCRIPT"
};
