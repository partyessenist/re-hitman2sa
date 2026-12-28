#include "dbread.h"
#include "dbdata.h"
#include "reftab.h"
#include "engine/system/module_debug.h"
#include "engine/system/sysinterface.h"
#include <string.h>

// SLUS 0x3e4b00. Sound references share the float store here.
// No separate Windows body has been identified.
inline DBREAD& DBREAD::operator=(float Value)
{
    switch (*m_pDataBlock & DataTag::TypeMask)
    {
    case DataTag::Double:
        DataBlockValue<double>::At(m_pDataBlock + 1)->value = Value;
        break;
    case DataTag::Float:
    case DataTag::SndRef:
        DataBlockValue<float>::At(m_pDataBlock + 1)->value = Value;
        break;
    case DataTag::Long:
        DataBlockValue<int>::At(m_pDataBlock + 1)->value = (int)Value;
        break;
    }
    Next();
    return *this;
}

DBREAD& DBREAD::operator=(DBREAD Start)
{
    m_pDataBlock = Start.m_pDataBlock;
    return *this;
}

int DBREAD::Get32()
{
    switch (*m_pDataBlock & DataTag::TypeMask)
    {
    case DataTag::Double:
        return (int)DataBlockValue<double>::Copy(m_pDataBlock + 1);
    case DataTag::Float:
        return (int)DataBlockValue<float>::Copy(m_pDataBlock + 1);
    case DataTag::Long:
    case DataTag::GeomRef:
    case DataTag::ZMsg:
    {
        int value = DataBlockValue<int>::Copy(m_pDataBlock + 1);
        return value;
    }
    // SLUS has a distinct packed word read for sound references.
    case DataTag::SndRef:
    {
        unsigned int sound = DataBlockWord::Copy(m_pDataBlock + 1);
        return sound;
    }
    default:
        return 0;
    }
}

float DBREAD::Get()
{
    switch (*m_pDataBlock & DataTag::TypeMask)
    {
    case DataTag::Double:
        return (float)DataBlockValue<double>::Copy(m_pDataBlock + 1);
    case DataTag::Float:
        return DataBlockValue<float>::Copy(m_pDataBlock + 1);
    case DataTag::Long:
    case DataTag::GeomRef:
    case DataTag::ZMsg:
    case DataTag::SndRef:
        return (float)DataBlockWord::Copy(m_pDataBlock + 1);
    default:
        return 0;
    }
}

int DBREAD::GetArray(int* pArray)
{
    int lCount = 1;
    pArray[0] = (int)*this;
    while (IsSameArray())
        pArray[lCount++] = (int)*this;
    return lCount;
}

int DBREAD::GetArray(float* pArray)
{
    int lCount = 1;
    pArray[0] = (float)*this;
    while (IsSameArray())
        pArray[lCount++] = (float)*this;
    return lCount;
}

int DBREAD::GetArray(double* pArray)
{
    // PS2 saves DisableSoftConversions(false) in bStatus. Windows keeps
    // only this byte store. The volatile qualifier is provisional.
    volatile bool bStatus = false;
    int lCount = 1;
    pArray[0] = (float)*this;
    while (IsSameArray())
        pArray[lCount++] = (float)*this;
    return lCount;
}

// SLUS 0x3e4f30. The string read also advances the cursor.
inline void DBREAD::GetFileName(char* pFileName)
{
    char* pName = *this;
    strcpy(pFileName, g_pSysInterface->ConvertFileName(pName));
}

void DBREAD::Next()
{
    switch (*m_pDataBlock & DataTag::TypeMask)
    {
    case DataTag::Data:
    case DataTag::GeomRefTab:
        m_pDataBlock += DataBlockWord::At(m_pDataBlock + 1)->value + 1;
        break;
    case DataTag::Double:
        m_pDataBlock += 9;
        break;
    case DataTag::Float:
    case DataTag::Long:
    case DataTag::GeomRef:
    case DataTag::ZMsg:
    case DataTag::SndRef:
        m_pDataBlock += 5;
        break;
    case DataTag::String:
    case DataTag::File:
        m_pDataBlock += strlen(m_pDataBlock + 1) + 2;
        break;
    }
}

bool DBREAD::IsSameArray()
{
    // VC6 sign-extends the Windows char before comparing it with 255.
    return *m_pDataBlock != DataTag::End && (*m_pDataBlock & DataTag::SameArray) != 0;
}

void DBREAD::GetRefTab(REFTAB* prtGeoms)
{
    if ((*m_pDataBlock & DataTag::TypeMask) == DataTag::GeomRefTab)
    {
        const DataBlockWord* pData = DataBlockWord::At(m_pDataBlock + 1);
        int lCount = (pData++->value >> 2) - 1;
        for (int a = 0; a != lCount; ++a)
        {
            unsigned int Ref = pData->value;
            if (Ref)
                prtGeoms->Add(Ref);
            ++pData;
        }
    }
    Next();
}

int DBREAD::GetData(void** pData)
{
    if ((*m_pDataBlock & DataTag::TypeMask) != DataTag::Data)
        ModuleDebugBreak();
    int lLen = DataBlockValue<int>::At(m_pDataBlock + 1)->value;
    *pData = m_pDataBlock + 5;
    Next();
    return lLen - 4;
}

DBREAD::operator float()
{
    float val = Get();
    Next();
    return val;
}

DBREAD::operator int()
{
    int val = Get32();
    Next();
    return val;
}

DBREAD::operator unsigned int()
{
    int val = Get32();
    Next();
    return val;
}

DBREAD::operator short()
{
    short val = (short)Get32();
    Next();
    return val;
}

DBREAD::operator unsigned short()
{
    unsigned short val = (unsigned short)Get32();
    Next();
    return val;
}

DBREAD::operator char*()
{
    char* val;
    if ((*m_pDataBlock & DataTag::TypeMask) == DataTag::File || (*m_pDataBlock & DataTag::TypeMask) == DataTag::String)
        val = m_pDataBlock + 1;
    else if ((*m_pDataBlock & DataTag::TypeMask) == DataTag::Data)
        val = DataBlockValue<int>::At(m_pDataBlock + 1)->value == 4 ? 0 : m_pDataBlock + 5;
    else
        val = "";
    Next();
    return val;
}
