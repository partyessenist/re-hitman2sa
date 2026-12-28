#define REH2_GAME_IMPORT_VIEW
#include "engine/system/module_operators.h"
#include "engine/audio/soundengine/synthstream.h"
#include "engine/target.h"
#include "engine/system/debugbreak.h"
#include <string.h>

extern REH2_GAME_IMPORT void (__fastcall* g_pInt3Handler)();
extern "C" __declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void*, unsigned long);
extern "C" __declspec(dllimport) int __stdcall ResetEvent(void*);
extern "C" __declspec(dllimport) int __stdcall SetEvent(void*);
extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);
extern "C" __declspec(dllimport) void* __stdcall CreateThread(
    void*, unsigned long, unsigned long (__stdcall*)(void*), void*, unsigned long, unsigned long*);
extern "C" __declspec(dllimport) int __stdcall SetThreadPriority(void*, int);
extern "C" __declspec(dllimport) void* __stdcall CreateEventA(void*, int, int, const char*);
extern "C" __declspec(dllimport) unsigned long __stdcall GetLastError();
extern "C" __declspec(dllimport) unsigned long __stdcall FormatMessageA(
    unsigned long, const void*, unsigned long, unsigned long, char*, unsigned long, char**);

ZSoundStream::ZSoundStream()
{
    m_manager = 0;
    m_inUse = false;
    m_size = 0;
    m_looping = false;
    m_ready = false;
    m_blockSize = 0;
    m_blockCount = BlockCount;
    m_writeBlock = 0;
    m_start = 0;
    m_data = new char[0x40000];
}

ZSoundStream::~ZSoundStream()
{
    delete[] m_data;
}

void ZSoundStream::Reset()
{
    m_readSize = m_blockSize;
    m_position = m_start;
    m_writeOffset = 0;
    m_ready = false;
    m_lastSize = 0;
    m_readOffset = 0;
    m_pendingCount = 0;
    m_readBlock = 0;
    m_loopOffset = 0;
    m_ended = false;
    for (int i = 0; i < m_blockCount; ++i)
    {
        m_flags[i] = 0;
        m_loaded[i] = 0;
    }
    m_completed = false;
    m_retry = false;
}

void ZSoundStream::Read(int count)
{
    m_pending = true;
    m_completed = false;
    if (count == 1)
    {
        m_flags[m_writeBlock] = 0;
        m_ready = false;
        m_pendingCount = 1;
    }
    else if (count == BlockCount)
    {
        for (int i = 0; i < m_blockCount; ++i)
            m_flags[i] = 0;
        m_pendingCount = m_blockCount;
        m_ready = false;
    }
}

bool ZSoundStream::Ready()
{
    return m_ready;
}

int ZSoundStream::GetData(void* target, int size, int* bytes, char** data)
{
    if (m_ended)
    {
        *bytes = 0;
        return Ended;
    }
    if (!m_loaded[m_readBlock])
    {
        *bytes = 0;
        if (data)
            *data = ReadPointer(m_readBlock);
        return Waiting;
    }
    int block = m_readBlock;
    int result = Data;
    bool advance = false;
    int offset = m_readOffset;
    int remaining = (m_flags[block] & LastBlock ? m_lastSize : m_blockSize) - offset;
    if (remaining <= size)
    {
        if (remaining < size || (remaining == size && (m_flags[block] & LastBlock)))
            if ((m_flags[block] & LastBlock) && !m_looping)
                m_ended = true;
        *bytes = remaining;
        advance = true;
        if (m_flags[block] & LastBlock)
            result = LastData;
    }
    else
        *bytes = size;
    if (target && *bytes)
        memcpy(target, ReadPointer(block), *bytes);
    if (data)
        *data = ReadPointer(block);
    m_readOffset += *bytes;
    if (advance)
    {
        m_flags[m_readBlock] = 0;
        m_readOffset = 0;
        m_loaded[m_readBlock] = 0;
        Read(1);
        if (++m_readBlock == m_blockCount)
            m_readBlock = 0;
    }
    return result;
}

bool ZSoundStream::BeginRead()
{
    if ((!m_lastSize || m_looping) && m_pending)
    {
        m_pending = false;
        return true;
    }
    return false;
}

bool ZSoundStream::Update()
{
    m_retry = false;
    if (!BeginRead())
        return false;
    int offset = m_blockSize * m_writeBlock + m_writeOffset;
    int bytes = m_manager->Request(this, offset, m_readSize * m_pendingCount, m_writeBlock);
    if (!bytes)
    {
        m_retry = true;
        m_pending = true;
        return false;
    }
    if (bytes < 0)
    {
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }

    m_position += bytes;
    m_writeOffset = 0;
    m_readSize = m_blockSize;
    if (m_size <= m_position - m_start)
    {
        int last = m_size - (m_position - m_start) + bytes;
        if (m_looping)
        {
            m_writeOffset = last;
            m_readSize = m_blockSize - last;
            m_pending = true;
            m_position = m_start + m_loopOffset;
            return true;
        }
        m_lastSize = last;
        m_flags[m_writeBlock] |= LastBlock;
    }
    while (m_pendingCount)
    {
        m_loaded[m_writeBlock] = 1;
        m_flags[m_writeBlock] |= LoadedBlock;
        --m_pendingCount;
        ++m_writeBlock;
    }
    if (m_writeBlock == m_blockCount)
        m_writeBlock = 0;
    if (!m_pendingCount)
        m_completed = true;
    return true;
}

CSynthStreamManager::CSynthStreamManager()
{
    m_enabled = true;
    m_unknown_0004 = 1;
    m_unknown_000c = 0;
    m_current = 0;
    m_retry = false;
    m_streamCount = MaxStreams;
}

void CSynthStreamManager::Initialize()
{
    for (int i = 0; i < m_streamCount; ++i)
    {
        m_streams[i].m_inUse = false;
        m_streams[i].m_manager = this;
        m_streams[i].m_ended = false;
    }
    m_retry = false;
}

void CSynthStreamManager::Restore(const char* path)
{
    strcpy(m_path, path);
}

ZSoundStream* CSynthStreamManager::Open(char*, unsigned int size, unsigned int offset,
                                       unsigned int blockSize)
{
    if (m_enabled)
    {
        for (int i = 0; i < m_streamCount; ++i)
        {
            if (!m_streams[i].m_inUse)
            {
                m_streams[i].Reset();
                m_streams[i].m_blockSize = blockSize;
                m_streams[i].m_readSize = blockSize;
                m_streams[i].m_start = offset;
                m_streams[i].m_position = offset;
                m_streams[i].m_size = size;
                m_streams[i].m_completed = false;
                m_streams[i].m_writeBlock = 0;
                m_streams[i].m_inUse = true;
                return &m_streams[i];
            }
        }
    }
    return 0;
}

void CSynthStreamManager::Update()
{
    m_retry = false;
    if (m_streams[m_current].m_inUse && m_streams[m_current].m_completed)
        m_streams[m_current].m_ready = true;
    for (int i = 0; i < m_streamCount; ++i)
    {
        if (++m_current == m_streamCount)
            m_current = 0;
        if (m_streams[m_current].m_inUse)
        {
            if (m_streams[m_current].Update())
                break;
            m_retry = m_streams[m_current].m_retry;
            if (m_retry)
            {
                if (--m_current < 0)
                    m_current = m_streamCount;
                break;
            }
        }
    }
}

void CSynthStreamManager::Clear()
{
    for (int i = 0; i < m_streamCount; ++i)
        m_streams[i].m_inUse = false;
}

void CWindowsSynthStreamManager::Initialize()
{
    m_file = 0;
    StartThread();
    CSynthStreamManager::Initialize();
}

void CWindowsSynthStreamManager::Update()
{
    if (!Busy())
        CSynthStreamManager::Update();
}

int CWindowsSynthStreamManager::Request(ZSoundStream* stream, int offset, int size, int block)
{
    m_fileOffset = stream->m_position;
    m_offset = offset;
    m_size = size;
    m_block = block;
    m_target = stream->m_data + offset;
    SetEvent(m_requestEvent);
    return size;
}

unsigned long __stdcall StreamThread(void* data)
{
    CWindowsSynthStreamManager* manager = static_cast<CWindowsSynthStreamManager*>(data);
    do
    {
        if (WaitForSingleObject(manager->m_closeEvent, 0) == 0)
            break;
        if (WaitForSingleObject(manager->m_requestEvent, 0) == 0)
        {
            fseek(manager->m_file, manager->m_fileOffset, SEEK_SET);
            int bytes = fread(manager->m_target, 1, manager->m_size, manager->m_file);
            if (bytes < 0)
            {
                char message[1024];
                unsigned long error = GetLastError();
                FormatMessageA(4096, 0, error, 0, message, 256, 0);
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
            ResetEvent(manager->m_requestEvent);
        }
        Sleep(15);
    } while (true);
    return 0;
}

bool CWindowsSynthStreamManager::StartThread()
{
    m_requestEvent = CreateEventA(0, 1, 0, 0);
    m_closeEvent = CreateEventA(0, 0, 0, 0);
    unsigned long id;
    m_thread = CreateThread(0, 0, StreamThread, this, 0, &id);
    SetThreadPriority(m_thread, 2);
    return true;
}

void CWindowsSynthStreamManager::Restore(const char* path)
{
    CSynthStreamManager::Restore(path);
    m_file = fopen(m_path, "rb");
}

bool CWindowsSynthStreamManager::Busy()
{
    return WaitForSingleObject(m_requestEvent, 0) == 0 ? true : false;
}

void CWindowsSynthStreamManager::Close()
{
    if (m_file)
    {
        fclose(m_file);
        m_file = 0;
    }
    if (m_thread)
    {
        SetEvent(m_closeEvent);
        WaitForSingleObject(m_thread, 5000);
    }
}
