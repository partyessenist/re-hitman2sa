#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/system/sysinterface.h"
#include "savegame.h"
#include "loadgame.h"
#include "engine/zstdlib/offsetalloc.h"
#include "enginedatabase.h"
#include "engine/system/sysmemnew.h"
#include "engine/system/debugbreak.h"
#include "engine/zstdlib/zstring.h"
#include "engine/system/sysfile.h"
#include "engine/zstdlib/iozip.h"
#include "engine/zstdlib/quicksort.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/zstdobj.h"
#include <stdio.h>
#include <malloc.h>
#include <string.h>

extern void (__fastcall* g_pInt3Handler)();

static const unsigned int SavePayloadSize = 5000;

// The outer file header precedes ZPackedDataChunk's nine-byte header.
struct SaveFileHeader
{
    int packedLength;
    int rawLength;
    int compressionLevel;
};

struct SaveBufferEntry
{
    unsigned int number;
    SSaveBuffer buffer;
};

struct SaveInfo
{
    ZCLASSINFO* info;
    int bytes;
    unsigned int count;
};

struct SaveIndex
{
    unsigned int number;
    unsigned int size;
    unsigned int offset;
};

struct SaveBlock
{
    unsigned int destination;
    unsigned int source;
    unsigned int size;
};

SSaveBuffer::SSaveBuffer(ZSaveGame* owner)
{
    m_pData = 0;
    m_lDataSize = 0;
    m_lCurOffset = 0;
    m_pSaveGame = owner;
}

void SSaveBuffer::FreeData()
{
    if (m_pData)
        m_pSaveGame->Free(m_pData);
}

inline void SSaveBuffer::SetDataPtr(unsigned int offset)
{
    m_lCurOffset = offset;
}

void SSaveBuffer::AddData(const void* source, unsigned int size)
{
    if (m_pData == 0)
    {
        m_pData = reinterpret_cast<SSaveDataHeader*>(
            m_pSaveGame->Alloc(sizeof(SSaveDataHeader) + SavePayloadSize));
        ConstructorCall1(m_pData, m_pSaveGame);
    }

    m_pData->AddData(m_lCurOffset, source, size);
    m_lCurOffset += size;
    if (m_lDataSize < m_lCurOffset)
    {
        m_lDataSize = m_lCurOffset;
    }
}

inline void SSaveBuffer::Save(char* dest)
{
    if (m_pData)
        m_pData->Save(dest, m_lDataSize);
}

SSaveDataHeader::SSaveDataHeader(ZSaveGame* owner)
{
    m_pNext = 0;
    m_pSaveGame = owner;
}

inline SSaveDataHeader::~SSaveDataHeader()
{
    if (m_pNext)
        m_pSaveGame->Free(m_pNext);
}

static inline void EnsureNext(SSaveDataHeader* link)
{
    if (!link->m_pNext)
    {
        link->m_pNext = reinterpret_cast<SSaveDataHeader*>(
            link->m_pSaveGame->Alloc(sizeof(SSaveDataHeader) + SavePayloadSize));
        ConstructorCall1(link->m_pNext, link->m_pSaveGame);
    }
}

void SSaveDataHeader::AddData(unsigned int offset, const void* source, unsigned int size)
{
    SSaveDataHeader* link = this;
    unsigned int available;
    void* destination;
    while (true)
    {
        if (offset >= SavePayloadSize)
        {
            EnsureNext(link);
            link = link->m_pNext;
            offset -= SavePayloadSize;
            continue;
        }

        available = SavePayloadSize - offset;
        destination = reinterpret_cast<char*>(link + 1) + offset;
        if (size <= available)
        {
            break;
        }

        memcpy(destination, source, available);
        source = static_cast<const char*>(source) + available;
        size -= available;
        offset += available - SavePayloadSize;
        EnsureNext(link);
        link = link->m_pNext;
    }
    memcpy(destination, source, size);
}

inline void SSaveDataHeader::Save(char* dest, unsigned int size)
{
    unsigned int length = SavePayloadSize;
    if (size < length)
        length = size;
    memcpy(dest, this + 1, length);
    if (m_pNext)
        m_pNext->Save(dest + length, size - length);
}

ZSaveGame::ZSaveGame(char* buffer, unsigned int size)
{
    m_saveInfo = 0;
    m_bufferTable = 0;
    SetBufferRange(-1, -1);
    m_allocation = new ZOffsetAlloc(reinterpret_cast<unsigned int>(buffer),
        reinterpret_cast<unsigned int>(buffer + size), 256);
    m_saveBuffer = buffer;
    m_bufferSize = size;
}

char* ZSaveGame::Alloc(unsigned int size)
{
    if (m_allocation != 0)
    {
        unsigned int size_with_header = size + 4;
        unsigned int* block = reinterpret_cast<unsigned int*>(
            m_allocation->Alloc(size_with_header, true));
        *block = size_with_header;
        return reinterpret_cast<char*>(block + 1);
    }
    return new char[size];
}

void ZSaveGame::Free(void* pointer)
{
    if (m_allocation != 0)
    {
        unsigned int* block = static_cast<unsigned int*>(pointer) - 1;
        m_allocation->Free(reinterpret_cast<unsigned int>(block), *block);
        return;
    }
    ::operator delete(pointer);
}

ZSaveGame::~ZSaveGame()
{
    FreeAll();
}

void ZSaveGame::FreeAll()
{
    if (m_bufferTable != 0)
    {
        RefRun iterator;
        m_bufferTable->RunInitNxtRef(&iterator);
        void* entry = m_bufferTable->RunNxtRefPtr(&iterator);
        while (entry != 0)
        {
            static_cast<SaveBufferEntry*>(entry)->buffer.FreeData();
            entry = m_bufferTable->RunNxtRefPtr(&iterator);
        }
        if (m_bufferTable != 0)
        {
            delete m_bufferTable;
        }
    }

    m_bufferTable = 0;
    m_buffer = 0;
    if (m_allocation != 0)
    {
        delete m_allocation;
        m_allocation = 0;
    }
}

void ZSaveGame::SetBufferRange(unsigned int start, unsigned int end)
{
    m_bufferRange[0] = start;
    m_bufferRange[1] = end;
}

void ZSaveGame::SetBufferNr(unsigned int count)
{
    ForceBufferNr(++count);
}

void ZSaveGame::ForceBufferNr(unsigned int count)
{
    if (m_bufferTable == 0)
    {
        m_bufferTable = new LINKSORTREFTAB(8, 4);
    }

    void* entry = m_bufferTable->Find(count);
    if (entry != 0)
    {
        m_buffer = &static_cast<SaveBufferEntry*>(entry)->buffer;
        return;
    }

    m_buffer = reinterpret_cast<SSaveBuffer*>(m_bufferTable->AddSort(
        count, static_cast<float>(static_cast<int>(count)), 0));
    if (m_buffer != 0)
    {
        new (m_buffer) SSaveBuffer(this);
    }
}

void ZSaveGame::Add(const void* data, unsigned int size)
{
    m_buffer->AddData(data, size);
}

void ZSaveGame::AddNoSizeCheck(const void* data, unsigned int size)
{
    m_buffer->AddData(data, size);
}

void ZSaveGame::Add(unsigned int value)
{
    Add(&value, sizeof(value));
}

void ZSaveGame::AddRefTabRaw(REFTAB* destination)
{
    RefRun iterator;

    unsigned int count = destination->Count();
    Add(count);
    unsigned int size = destination->Size();
    Add(size);
    destination->RunInitNxtRef(&iterator);
    void* data = destination->RunNxtRefPtr(&iterator);
    if (data != 0)
    {
        do
        {
            Add(data, size * 4);
            data = destination->RunNxtRefPtr(&iterator);
        } while (data != 0);
    }
}

void ZSaveGame::AddRefTabRaw(LINKREFTAB* destination)
{
    RefRun remaining;
    unsigned int value;

    unsigned int count = destination->Count();
    Add(count);
    destination->RunInitNxtRef(&remaining);
    value = destination->RunNxtRef(&remaining);
    if (remaining._RunPtr != 0)
    {
        do
        {
            Add(value);
            value = destination->RunNxtRef(&remaining);
        } while (remaining._RunPtr != 0);
    }
}

void ZSaveGame::AddRefTabRaw(LINKSORTREFTAB* destination)
{
    RefRun iterator;
    unsigned int* entry;

    unsigned int count = destination->Count();
    Add(count);
    destination->RunInitNxtRef(&iterator);
    entry = destination->RunNxtRefPtr(&iterator);
    while (entry != 0)
    {
        float value = destination->GetSort(entry);
        operator<<(*entry);
        operator<<(value);
        entry = destination->RunNxtRefPtr(&iterator);
    }
}

void ZSaveGame::AddRefTabRaw(LINKSORTTIMEPRIOREFTAB* destination)
{
    RefRun iterator;
    unsigned int* entry;

    unsigned int count = destination->Count();
    Add(count);
    destination->RunInitNxtRef(&iterator);
    entry = destination->RunNxtRefPtr(&iterator);
    while (entry != 0)
    {
        LinkSortTimePrioStruct* values = destination->GetSort(entry);
        operator<<(*entry);
        operator<<(values->fPrio);
        operator<<(values->fTime);
        entry = destination->RunNxtRefPtr(&iterator);
    }
}

void ZSaveGame::AddSafePointer(void* pointer)
{
    int selector = 0, offset = 0;

    if (pointer == 0)
    {
        selector = 1;
    }
    else
    {
        ZEngineDataBase* engine = g_pSysInterface->m_engine;
        if (engine->CheckInPackBuffer(pointer))
        {
            selector = 2;
            offset = static_cast<char*>(pointer) - engine->GetStaticBuffer();
        }
        else if (engine->CheckInAnimBuffer(pointer))
        {
            selector = 3;
            offset = static_cast<char*>(pointer) - engine->GetAnimBuffer();
        }
        else if (g_pSysInterface->m_renderer->m_frame->CheckInPrimBuffer(pointer))
        {
            selector = 4;
            offset = g_pSysInterface->m_renderer->m_frame->GetPrimOffset(pointer);
        }
    }

    Add(selector);
    Add(offset);
}

void ZSaveGame::SetMark(unsigned int)
{
}

unsigned int ZSaveGame::GetCurOffset()
{
    return m_buffer->m_lCurOffset;
}

void ZSaveGame::SetCurOffset(unsigned int offset)
{
    m_buffer->SetDataPtr(offset);
}

void ZSaveGame::AddSaveInfo(ZCLASSINFO* info, unsigned int size)
{
    if (!m_saveInfo)
        m_saveInfo = new REFTAB(128, 2);
    unsigned int key = reinterpret_cast<unsigned int>(info);
    SaveInfo* entry = reinterpret_cast<SaveInfo*>(m_saveInfo->Find(key));
    if (!entry)
    {
        entry = reinterpret_cast<SaveInfo*>(m_saveInfo->Add(key) - 1);
        entry->bytes = 0;
        entry->count = 0;
    }
    entry->bytes += size;
    ++entry->count;
}

void ZSaveGame::PrintSaveInfo()
{
    if (!m_saveInfo)
        return;
    while (m_saveInfo->Count())
    {
        SaveInfo* largest = 0;
        int maxSize = -1;
        if (m_saveInfo)
        {
            RefRun iterator;
            m_saveInfo->RunInitNxtRef(&iterator);
            SaveInfo* entry;
            while ((entry = reinterpret_cast<SaveInfo*>(m_saveInfo->RunNxtRefPtr(&iterator))) != 0)
            {
                if (maxSize < entry->bytes)
                {
                    maxSize = entry->bytes;
                    largest = entry;
                }
            }
        }
        if (largest)
            m_saveInfo->DelRefPtr(reinterpret_cast<REF*>(largest));
    }
    if (m_saveInfo)
        delete m_saveInfo;
}

bool ZSaveGame::Save(unsigned int first, unsigned int second)
{
    ForceBufferNr(0);
    unsigned int count = 0;
    if (m_bufferTable)
        count = m_bufferTable->Count();
    // The first buffer includes the count and the entire index.
    AddNoSizeCheck(&count, sizeof(count));
    unsigned int offset = 0;
    bool firstEntry = true;
    if (m_bufferTable)
    {
        RefRun iterator;
        m_bufferTable->RunInitNxtRef(&iterator);
        SaveBufferEntry* entry;
        while ((entry = reinterpret_cast<SaveBufferEntry*>(m_bufferTable->RunNxtRefPtr(&iterator))) != 0)
        {
            SaveIndex index;
            index.number = entry->number;
            index.size = entry->buffer.m_lDataSize;
            if (firstEntry)
            {
                index.size += count * sizeof(SaveIndex);
                firstEntry = false;
            }
            index.offset = offset;
            AddNoSizeCheck(&index, sizeof(index));
            offset += index.size;
        }
    }

    unsigned int rawSize = 0;
    unsigned int blockCount = 0;
    if (m_bufferTable)
    {
        RefRun iterator;
        m_bufferTable->RunInitNxtRef(&iterator);
        SaveBufferEntry* entry;
        while ((entry = reinterpret_cast<SaveBufferEntry*>(m_bufferTable->RunNxtRefPtr(&iterator))) != 0)
        {
            unsigned int size = entry->buffer.m_lDataSize;
            rawSize += size;
            blockCount += (size + SavePayloadSize - 1) / SavePayloadSize;
        }
    }

    SaveBlock* blocks = static_cast<SaveBlock*>(_alloca(blockCount * sizeof(SaveBlock)));
    unsigned int current = 0;
    unsigned int destination = 0;
    if (m_bufferTable)
    {
        RefRun iterator;
        m_bufferTable->RunInitNxtRef(&iterator);
        SaveBufferEntry* entry;
        while ((entry = reinterpret_cast<SaveBufferEntry*>(m_bufferTable->RunNxtRefPtr(&iterator))) != 0)
        {
            SSaveDataHeader* link = entry->buffer.m_pData;
            unsigned int remaining = entry->buffer.m_lDataSize;
            while (link)
            {
                unsigned int length = SavePayloadSize;
                if (remaining < length)
                    length = remaining;
                unsigned int sourceOffset = reinterpret_cast<char*>(link + 1) - m_saveBuffer;
                SaveBlock* block = &blocks[current++];
                block->destination = destination;
                block->source = sourceOffset;
                block->size = length;
                link = link->m_pNext;
                destination += length;
                remaining -= length;
            }
        }
    }
    // The offsets refer to the caller's buffer. Release only the allocation bookkeeping.
    FreeAll();

    unsigned int arrayBytes = blockCount * sizeof(unsigned int);
    unsigned int* desired = static_cast<unsigned int*>(_alloca(arrayBytes));
    unsigned int* physical = static_cast<unsigned int*>(_alloca(arrayBytes));
    unsigned int i;
    unsigned int k;
    for (i = 0; i != blockCount; ++i)
    {
        desired[i] = i;
        physical[i] = i;
    }
    unsigned int* keys = static_cast<unsigned int*>(_alloca(arrayBytes));
    for (k = 0; k != blockCount; ++k)
        keys[k] = blocks[k].destination;
    QuickSort(keys, desired, 0, blockCount - 1);
    for (k = 0; k != blockCount; ++k)
        keys[k] = blocks[k].source;
    QuickSort(keys, physical, 0, blockCount - 1);

    // Exchange complete payloads first, then compact the remaining gaps in place.
    unsigned int slot;
    for (slot = 0; slot != blockCount; ++slot)
    {
        if (physical[slot] != desired[slot])
        {
            char temp[SavePayloadSize];
            memcpy(temp, m_saveBuffer + blocks[desired[slot]].source, SavePayloadSize);
            memcpy(m_saveBuffer + blocks[desired[slot]].source,
                m_saveBuffer + blocks[physical[slot]].source, SavePayloadSize);
            memcpy(m_saveBuffer + blocks[physical[slot]].source, temp, SavePayloadSize);
            unsigned int saved = blocks[desired[slot]].source;
            blocks[desired[slot]].source = blocks[physical[slot]].source;
            blocks[physical[slot]].source = saved;
            for (unsigned int j = 0; j != blockCount; ++j)
            {
                if (physical[j] == desired[slot])
                {
                    saved = physical[slot];
                    physical[slot] = physical[j];
                    physical[j] = saved;
                    break;
                }
            }
        }
    }

    unsigned int compacted = 0;
    for (i = 0; i != blockCount; ++i)
    {
        memmove(m_saveBuffer + compacted, m_saveBuffer + blocks[physical[i]].source,
            blocks[physical[i]].size);
        compacted += blocks[physical[i]].size;
    }

    ZPackedDataChunk packed;
    char* output = m_saveBuffer + ((rawSize + 3) & ~3);
    packed.zip(m_saveBuffer, rawSize, output + sizeof(SaveFileHeader),
        m_bufferSize - (output - m_saveBuffer) - sizeof(SaveFileHeader));
    SaveFileHeader* header = reinterpret_cast<SaveFileHeader*>(output);
    header->packedLength = packed.packedDataLength();
    header->rawLength = packed.unpackedLength();
    header->compressionLevel = packed.getCompressionLevel();
    // Windows reports failure when the file size differs from the requested write.
    bool failed = false;
    int size = header->packedLength + sizeof(SaveFileHeader);
    char* path = static_cast<char*>(_alloca(1024));
    sprintf(path, "%s\\%d.%d", static_cast<char*>(g_pSysInterface->SaveGamePath()), first, second);
    g_pSysFile->MakeDir(g_pSysInterface->SaveGamePath());
    g_pSysFile->Save(path, output, size, 0);
    if (g_pSysFile->GetSize(path, false) != size)
        failed = true;
    return failed;
}

ZLoadGame::ZLoadGame(char* buffer, unsigned int size)
{
    m_data = 0;
    m_bufferCount = 0;
    m_buffer = 0;
    SetBufferRange(-1, -1);
    m_loadBuffer = buffer;
    m_bufferSize = size;
}

ZLoadGame::~ZLoadGame()
{
    FreeAll();
}

void ZLoadGame::FreeAll()
{
    if (m_bufferTable != 0)
    {
        ::operator delete(m_bufferTable);
    }
    m_buffer = 0;
}

void ZLoadGame::Load(unsigned int first, unsigned int second)
{
    char* path = static_cast<char*>(_alloca(1024));
    sprintf(path, "%s\\%d.%d", static_cast<char*>(g_pSysInterface->SaveGamePath()), first, second);
    char* data = 0;
    int size = g_pSysFile->GetSize(path, false);
    if (size == -1 ||
        g_pSysFile->Load(path, data = new char[size], size, 0, false) == -1)
    {
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }

    // The outer three words override the two lengths in the packed header.
    ZPackedDataChunk packed;
    packed.setPackedData(data + sizeof(SaveFileHeader));
    SaveFileHeader* header = reinterpret_cast<SaveFileHeader*>(data);
    packed.setpackedDataLength(header->packedLength);
    int rawSize = header->rawLength;
    packed.setunpackedLength(rawSize);
    packed.setCompressionLevel(header->compressionLevel);
    m_data = m_loadBuffer;
    packed.unzip(m_data, rawSize);
    delete[] data;

    unsigned int* count = reinterpret_cast<unsigned int*>(m_data);
    m_bufferCount = *count;
    SaveIndex* index = reinterpret_cast<SaveIndex*>(count + 1);
    m_bufferTable = new SLoadBuffer[m_bufferCount];
    for (unsigned int i = 0; i != m_bufferCount; ++i)
    {
        m_bufferTable[i].m_lBufferNr = index[i].number;
        m_bufferTable[i].m_lDataSize = index[i].size;
        char* base = m_data;
        unsigned int dataOffset = index[i].offset;
        char* dataStart = base + dataOffset;
        m_bufferTable[i].m_pData = dataStart;
        m_bufferTable[i].m_lCurOffset = 0;
    }
}

void ZLoadGame::SetBufferRange(unsigned int start, unsigned int end)
{
    m_bufferRange[0] = start;
    m_bufferRange[1] = end;
}

void ZLoadGame::SetBufferNr(unsigned int count)
{
    ForceBufferNr(++count);
}

void ZLoadGame::ForceBufferNr(unsigned int count)
{
    unsigned int index = 0;
    if (m_bufferCount != 0)
    {
        SLoadBuffer* buffer = m_bufferTable;
        for (; index != m_bufferCount;)
        {
            if (buffer->m_lBufferNr == count)
            {
                m_buffer = m_bufferTable + index;
                return;
            }
            ++index;
            ++buffer;
        }
    }
    if (g_pInt3Handler != 0)
    {
        g_pInt3Handler();
        return;
    }
    ZDebugBreak();
}

void ZLoadGame::SetCurOffset(unsigned int offset)
{
    m_buffer->m_lCurOffset = offset;
}

unsigned int ZLoadGame::GetCurOffset()
{
    return m_buffer->m_lCurOffset;
}

void ZLoadGame::GetPtrAndSkip(void** destination, unsigned int size)
{
    *destination = m_buffer->m_lCurOffset + m_buffer->m_pData;
    m_buffer->m_lCurOffset = m_buffer->m_lCurOffset + size;
}

void ZLoadGame::Get(void* destination, unsigned int size)
{
    memcpy(destination, m_buffer->m_lCurOffset + m_buffer->m_pData, size);
    m_buffer->m_lCurOffset = m_buffer->m_lCurOffset + size;
}

void ZLoadGame::Get(unsigned int* destination)
{
    Get(destination, 4);
}

void ZLoadGame::GetRefTabRaw(REFTAB* destination)
{
    unsigned int count;
    unsigned int size;

    destination->Clear();
    Get(&count);
    Get(&size);
    size *= 4;
    unsigned int index = 0;
    if (count != 0)
    {
        void* data;
        do
        {
            GetPtrAndSkip(&data, size);
            unsigned int* entry = destination->Add(0);
            // Add returns the payload. The stream includes the preceding reference.
            --entry;
            memcpy(entry, data, size);
            ++index;
        } while (index != count);
    }
}

void ZLoadGame::GetRefTabRaw(LINKREFTAB* destination)
{
    unsigned int count;
    unsigned int value;

    destination->Clear();
    Get(&count);
    for (unsigned int index = 0; index != count; ++index)
    {
        Get(&value);
        destination->Add(value);
    }
}

void ZLoadGame::GetRefTabRaw(LINKSORTREFTAB* destination)
{
    unsigned int count;
    unsigned int ref;
    float priority;

    destination->Clear();
    Get(&count);
    for (unsigned int index = 0; index != count; ++index)
    {
        operator>>(ref);
        operator>>(priority);
        destination->AddSort(ref, priority, 0);
    }
}

void ZLoadGame::GetRefTabRaw(LINKSORTTIMEPRIOREFTAB* destination)
{
    unsigned int count;
    unsigned int ref;
    float priority;
    float time;

    destination->Clear();
    Get(&count);
    for (unsigned int index = 0; index != count; ++index)
    {
        operator>>(ref);
        operator>>(priority);
        operator>>(time);
        destination->AddSort(ref, time, priority);
    }
}

void* ZLoadGame::GetSafePointer()
{
    unsigned int selector = 0;
    unsigned int offset = 0;
    Get(&selector);
    Get(&offset);

    switch (selector)
    {
    case 1:
        return 0;
    case 2:
        return g_pSysInterface->m_engine->GetStaticBuffer() + offset;
    case 3:
        return g_pSysInterface->m_engine->GetAnimBuffer() + offset;
    case 4:
        return g_pSysInterface->m_renderer->m_frame->GetPrimData(offset);
    default:
        if (g_pInt3Handler != 0)
        {
            g_pInt3Handler();
            return 0;
        }
        ZDebugBreak();
        return 0;
    }
}

bool ZLoadGame::CheckMark(unsigned int)
{
    return true;
}

ZSaveGame& ZSaveGame::operator<<(short value)
{
    Add(static_cast<const void*>(&value), 2);
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(short& destination)
{
    Get(&destination, 2);
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(unsigned short value)
{
    Add(static_cast<const void*>(&value), 2);
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(unsigned short& destination)
{
    Get(&destination, 2);
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(int value)
{
    Add(static_cast<const void*>(&value), 4);
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(int& destination)
{
    Get(&destination, 4);
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(unsigned int value)
{
    Add(static_cast<const void*>(&value), sizeof(value));
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(unsigned int& destination)
{
    Get(&destination, sizeof(destination));
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(float value)
{
    Add(static_cast<const void*>(&value), sizeof(value));
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(float& destination)
{
    Get(&destination, sizeof(destination));
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(TIMETYPE value)
{
    Add(static_cast<const void*>(&value), sizeof(value));
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(TIMETYPE& destination)
{
    Get(static_cast<void*>(&destination), sizeof(destination));
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(bool value)
{
    Add(static_cast<const void*>(&value), 1);
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(bool& destination)
{
    Get(&destination, 1);
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(double value)
{
    Add(static_cast<const void*>(&value), sizeof(value));
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(double& destination)
{
    Get(&destination, 8);
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(__int64 value)
{
    Add(static_cast<const void*>(&value), sizeof(value));
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(__int64& destination)
{
    Get(&destination, sizeof(destination));
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(float (&value)[3])
{
    Add(static_cast<const void*>(value), sizeof(value));
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(float (&destination)[3])
{
    Get(destination, sizeof(destination));
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(float (&value)[9])
{
    Add(static_cast<const void*>(value), sizeof(value));
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(float (&destination)[9])
{
    Get(destination, sizeof(destination));
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(const char* value)
{
    unsigned int size;
    if (value == 0)
    {
        size = 0;
        Add(static_cast<const void*>(&size), sizeof(size));
        return *this;
    }

    size = strlen(value) + 1;
    Add(static_cast<const void*>(&size), sizeof(size));
    Add(static_cast<const void*>(value), size);
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(char* destination)
{
    unsigned int size;
    Get(&size, 4);
    if (size != 0)
    {
        Get(destination, size);
    }
    else
    {
        *destination = '\0';
    }
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(char** destination)
{
    unsigned int size;
    Get(&size, 4);
    if (size != 0)
    {
        *destination = new char[size];
        Get(*destination, size);
    }
    else
    {
        *destination = 0;
    }
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(REFTAB& value)
{
    AddRefTabRaw(&value);
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(REFTAB& destination)
{
    GetRefTabRaw(&destination);
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(LINKREFTAB& value)
{
    AddRefTabRaw(&value);
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(LINKREFTAB& destination)
{
    GetRefTabRaw(&destination);
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(LINKSORTREFTAB& value)
{
    AddRefTabRaw(&value);
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(LINKSORTREFTAB& destination)
{
    GetRefTabRaw(&destination);
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(LINKSORTTIMEPRIOREFTAB& value)
{
    AddRefTabRaw(&value);
    return *this;
}

ZLoadGame& ZLoadGame::operator>>(LINKSORTTIMEPRIOREFTAB& destination)
{
    GetRefTabRaw(&destination);
    return *this;
}

ZSaveGame& ZSaveGame::operator<<(ZGEOM* value)
{
    operator<<(g_pSysInterface->m_engine->GeomPtrToRef(value));
    return *this;
}

template<class T>
static inline ZLoadGame& ReadGeomRef(ZLoadGame& stream, T*& destination)
{
    unsigned int id;
    stream >> id;
    destination = static_cast<T*>(g_pSysInterface->m_engine->GeomRefToPtr(id));
    return stream;
}

ZLoadGame& ZLoadGame::operator>>(ZGEOM*& destination)
{
    return ReadGeomRef(*this, destination);
}

ZLoadGame& ZLoadGame::operator>>(ZGROUP*& destination)
{
    return ReadGeomRef(*this, destination);
}

ZLoadGame& ZLoadGame::operator>>(ZSTDOBJ*& destination)
{
    return ReadGeomRef(*this, destination);
}
