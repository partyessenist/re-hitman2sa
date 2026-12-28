CSaveInvBuffer::CSaveInvBuffer()
{
    Clear();
}

void* CSaveInvBuffer::Data()
{
    return m_buffer;
}

unsigned int CSaveInvBuffer::ByteCount()
{
    return m_byteCount;
}

unsigned int CSaveInvBuffer::Read(void* data, unsigned int size)
{
    if (m_position + size > m_byteCount)
        return 0;
    memcpy(data, m_buffer + m_position, size);
    m_position += size;
    return size;
}

unsigned int CSaveInvBuffer::Write(void* data, unsigned int size)
{
    if (m_position + size > sizeof(m_buffer))
        return 0;
    memcpy(m_buffer + m_position, data, size);
    m_position += size;
    if (m_position > m_byteCount)
        m_byteCount = m_position;
    return 1;
}

void CSaveInvBuffer::SetByteCount(unsigned int count)
{
    if (count <= sizeof(m_buffer))
        m_byteCount = count;
    else
        m_byteCount = 0;
}

void CSaveInvBuffer::ResetPosition()
{
    m_position = 0;
}

void CSaveInvBuffer::Clear()
{
    m_position = 0;
    m_byteCount = 0;
}

// Every named record copies a NUL-terminated name into its 128-byte field.
// The source must fit, including the terminator. Signatures are provisional.
inline SZBase::SZBase(const char* name)
{
    strcpy(m_name, name);
}

inline CChooseableWeapon::CChooseableWeapon(const char* name)
    : SZBase(name)
{
}

inline CSelectedWeapon::CSelectedWeapon(const char* name)
    : SZBase(name)
{
}

inline CAmmo::CAmmo(const char* name, int count)
    : SZBase(name)
{
    m_count = count;
}

inline CStatistics::CStatistics(const char* name, const sStatStruct& stats)
    : SZBase(name)
{
    m_stats = stats;
}

inline int CSaveInventory::GetNrOfHeaders()
{
    return m_header.GetNoOfData();
}

CSaveInv::LevelName CSaveInv::s_asLevelname[21] = {
    { "0", "C1-1" }, { "1", "C2-1" }, { "2", "C2-2" }, { "3", "C2-3" }, { "4", "C2-4" },
    { "5", "C3-1" }, { "6", "C3-2a" }, { "7", "C3-2b" }, { "8", "C3-3" }, { "9", "C4-1" },
    { "10", "C4-2" }, { "11", "C4-3" }, { "12", "C5-1" }, { "13", "C5-2" }, { "14", "C5-3" },
    { "15", "C6-1" }, { "16", "C6-2" }, { "17", "C6-3" }, { "18", "C7-1" }, { "19", "C8-1" },
    { "Dummy", "" }
};

CSaveInvBuffer CSaveInv::m_Stats;

CSaveInv::CSaveInv()
{
    m_chooseable = 0;
    m_ammo = 0;
    m_selected = 0;
    m_statistics = 0;
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    int count = 0;
    if (m_global->GetVal("NC", &count))
        m_chooseable = count;
    if (m_global->GetVal("NA", &count))
        m_ammo = count;
    if (m_global->GetVal("NS", &count))
        m_selected = count;
    if (m_global->GetVal("NST", &count))
        m_statistics = count;
}

CSaveInv::~CSaveInv()
{
    m_global = g_pSysInterface->m_engine->GetGlobalCom();
    m_global->SetVal("NC", m_chooseable, CCOM_TYPE_INT32);
    m_global->SetVal("NA", m_ammo, CCOM_TYPE_INT32);
    m_global->SetVal("NS", m_selected, CCOM_TYPE_INT32);
    m_global->SetVal("NST", m_statistics, CCOM_TYPE_INT32);
}

MYSTR __fastcall CSaveInv::GetFileName(unsigned int slot)
{
    MYSTR path = g_pSysInterface->SaveGamePath();
    char name[32];
    g_pSysInterface->BeforeFormat()->SPrintF(name, "\\%d.blap", slot);
    path += name;
    return path;
}

#include "hitman2/characters/levelcontrol.h"
