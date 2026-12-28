#include "sysmem_import.h"
#include "engine/zstdlib/AllocRef.h"
#include "engine/zstdlib/zmallocsimple.h"
#include "engine/zstdlib/zmalloc.h"
#include <string.h>
#include "engine/system/sysinterface.h"
#include "engine/system/syscom.h"
#include "engine/enginedata/enginedatabase.h"
#include <malloc.h>

void* operator new(unsigned int size)
{
    return allocateMemory(size);
}

ZSysMem::ZSysMem()
{
    m_disabled = 0;
    m_first = 0;
    m_last = 0;
    m_depth = 0;
    memset(m_simpleStarts, 0, sizeof(m_simpleStarts));
    memset(m_simple, 0, sizeof(m_simple));
    m_unknown_0014 = 0;
    m_showGeomMem = false;
    m_printToOverlay = true;
    m_usage = 0;
    m_pointers = 0;
    m_refs = 0;
    m_controller = 0;
    m_start = 0;
    m_end = 0;
    m_useZMalloc = true;
    m_spy = 0;
}

ZSysMem::~ZSysMem()
{
    CheckAndRemoveRefs();
}

unsigned int ZSysMem::IsMallocSimple(char* pRam)
{
    for (unsigned int i = 0; i != m_depth; ++i)
        if (m_simple[i] && m_simple[i]->IsMallocSimple(pRam))
            return i + 1;
    return 0;
}

void ZSysMem::PrintAllocCheck()
{
    int mark = g_pSysMem->SetMark(-1);
    m_allocator->CheckAll2();
    g_pSysMem->SetMark(mark);
}

// These Windows table entries have no side effects. Their names are unresolved.
void ZSysMem::Virtual84()
{
}

void ZSysMem::Virtual98()
{
}

void ZSysMem::Virtual9C()
{
}

void ZSysMem::PushSimpleAlloc(char* start, unsigned int size, unsigned int limit)
{
    m_simpleStarts[m_depth] = start;
    m_simple[m_depth] = new ZMallocSimple(start, size, limit);
    ++m_depth;
}

void ZSysMem::PopSimpleAlloc()
{
    delete m_simple[--m_depth];
}

bool ZSysMem::SimpleAllocCheckAllFreed()
{
    return m_simple[m_depth - 1]->CheckAllFreed();
}

void ZSysMem::DisableSimpleAlloc()
{
    ++m_disabled;
}

void ZSysMem::EnableSimpleAlloc()
{
    --m_disabled;
}

void ZSysMem::InitializeSimpleMalloc()
{
}

void ZSysMem::AddAllToCurrentSimpleMalloc()
{
}

void ZSysMem::CloseSimpleMalloc()
{
}

void ZSysMem::CheckAndInitRefs()
{
    CheckAndRemoveRefs();
    m_refs = new ALLOCREF(RefIndexBits, RefCapacity);
    m_usedRefs = m_refs->m_pUsedRefs;
    m_pointers = new void*[m_refs->m_lRefAnd + 1];
    // Both targets clear a byte per index here.
    memset(m_pointers, 0, m_refs->m_lRefAnd + 1);
}

void ZSysMem::CheckAndRemoveRefs()
{
    if (m_refs)
    {
        m_refs->GetNrActiveRefs();
        delete m_refs;
        delete[] m_pointers;
        m_refs = 0;
        m_usedRefs = 0;
        m_pointers = 0;
    }
}

void* ZSysMem::ConvRefToPtr(REF reference)
{
    if (!reference)
        return 0;
    if (!m_refs->CheckRefActive(reference))
        return 0;
    return m_pointers[reference & m_refs->m_lRefAnd];
}

void* ZSysMem::New(unsigned int size)
{
    if (!m_disabled && m_depth)
    {
        char* ptr = m_simple[m_depth - 1]->Alloc(size);
        if (ptr)
            return ptr;
    }
    return ZSysMem::NewWithRef(size);
}

void* ZSysMem::NewWithRef(unsigned int size)
{
    MEMINFO* header;
    if (!m_useZMalloc)
        header = (MEMINFO*)malloc(size + sizeof(MEMINFO));
    else
    {
        header = (MEMINFO*)m_allocator->Malloc(size + sizeof(MEMINFO));
        size |= 0x40000000;
    }
    header->sizeAndFlags = size;
    header->NrLinks = 1;
    header->Ref = 0;
    return header + 1;
}

bool ZSysMem::Delete(void* pointer)
{
    if (!pointer)
        return false;
    unsigned int pool = IsMallocSimple((char*)pointer);
    if (pool)
    {
        m_simple[pool - 1]->Free((char*)pointer);
        return false;
    }
    if (g_pSysInterface && g_pSysInterface->m_engine &&
        g_pSysInterface->m_engine->CheckInPackBuffer(pointer))
        return false;

    bool error = false;
    MEMINFO* header = (MEMINFO*)pointer - 1;
    if (m_spy)
        m_spy->Virtual04(header->sizeAndFlags & 0x1fffffff);
    if (header->sizeAndFlags & 0x80000000)
    {
        MEMINFOCHECK* block = (MEMINFOCHECK*)pointer - 1;
        if (CheckAllocation(block))
            error = true;
        if (header->NrLinks > 1)
        {
            --header->NrLinks;
            UpdateChecksum(pointer);
            return false;
        }
        MEMINFOCHECK* previous = block->Prev;
        MEMINFOCHECK* next = block->Next;
        if (previous)
            previous->Next = block->Next;
        else
            m_first = block->Next;
        if (block->Next)
            block->Next->Prev = block->Prev;
        else
            m_last = block->Prev;
        block->Next = 0;
        block->Prev = 0;
        if (previous)
            UpdateChecksum(previous + 1);
        if (next)
            UpdateChecksum(next + 1);

        if (block->header.Ref && !FreeRef(ConvPtr(pointer)))
            ReportAllocation("Couldn't free Ref for ", block);
        memset(block + 1, 0xd5, block->header.sizeAndFlags & 0x1fffffff);
        if (!(block->header.sizeAndFlags & 0x40000000))
            free(block);
        else
            m_allocator->Free(block);
    }
    else
    {
        if (--header->NrLinks > 0)
            return false;
        if (header->Ref && !FreeRef(ConvPtr(pointer)))
            error = true;
        if (!(header->sizeAndFlags & 0x40000000))
            free(header);
        else
            m_allocator->Free(header);
    }
    if (error)
        AllocCheck();
    return true;
}

REF ZSysMem::NewRef(void* pointer)
{
    REF ref = m_refs->NewRef();
    m_pointers[ref & m_refs->m_lRefAnd] = pointer;
    return ref;
}

void* ZSysMem::CreateRef(void* pointer)
{
    ((MEMINFO*)pointer)[-1].Ref = NewRef(pointer);
    UpdateChecksum(pointer);
    return pointer;
}

// Provisional Windows name. The volatile view preserves the observed
// order of reads from the shared debug header.
void ZSysMem::UpdateChecksum(void* pointer)
{
    volatile MEMINFOCHECK* block = static_cast<MEMINFOCHECK*>(pointer) - 1;
    unsigned int sum = block->header.sizeAndFlags;
    if (sum & 0x80000000)
    {
        sum ^= block->header.NrLinks;
        sum ^= block->Line;
        sum ^= (unsigned int)block->File;
        sum ^= (unsigned int)block->Prev;
        sum ^= (unsigned int)block->Next;
        if (!sum)
            sum = 1;
        block->header.CheckSum = sum;
    }
}

bool ZSysMem::FreeRef(int reference)
{
    if (!m_refs)
        return true;
    if (m_refs->FreeRef(reference))
    {
        m_pointers[reference & m_refs->m_lRefAnd] = (void*)-1;
        return true;
    }
    return false;
}

void ZSysMem::AddRefController(void* start, void* end, pRefControlFunction* controller)
{
    m_controller = controller;
    m_start = start;
    m_end = end;
}

void ZSysMem::RemoveRefController()
{
    m_controller = 0;
    m_start = 0;
    m_end = 0;
}

// REFTAB entries have one name pointer and four payload words.
struct UsageBlock
{
    char* name;
    unsigned int size;
    unsigned int used;
    unsigned int* bins;
    unsigned int binSize;
};

void ZSysMem::CreateUsageBlock(char* name, unsigned int size)
{
    if (!m_showGeomMem)
        return;
    if (!m_usage)
        m_usage = new REFTAB(16, 4);
    else
        FreeUsageBlock(name);

    UsageBlock* block = (UsageBlock*)(m_usage->Add(0) - 1);
    block->size = size;
    block->used = 0;
    block->name = new char[strlen(name) + 1];
    strcpy(block->name, name);
    block->bins = new unsigned int[50];
    memset(block->bins, 0, 50 * sizeof(unsigned int));
    block->binSize = (size + 49) / 50;
}

void ZSysMem::FreeUsageBlock(char* name)
{
    if (m_usage)
    {
        RefRun run;
        m_usage->RunInitNxtRef(&run);
        UsageBlock* block;
        while ((block = (UsageBlock*)m_usage->RunNxtRefPtr(&run)) != 0)
        {
            if (!stricmp(block->name, name))
            {
                if (block->bins)
                    delete[] block->bins;
                if (block->name)
                    delete[] block->name;
                m_usage->RunDelRef(&run);
                return;
            }
        }
    }
}

void ZSysMem::FreeUsageBlocks()
{
    if (m_usage)
    {
        RefRun run;
        m_usage->RunInitNxtRef(&run);
        UsageBlock* block;
        while ((block = (UsageBlock*)m_usage->RunNxtRefPtr(&run)) != 0)
        {
            if (block->name)
            {
                delete[] block->name;
                block->name = 0;
            }
            if (block->bins)
            {
                delete[] block->bins;
                block->bins = 0;
            }
        }
        delete m_usage;
        m_usage = 0;
    }
}

void ZSysMem::PrintUsageBlocks(unsigned int)
{
    if (m_usage)
    {
        RefRun run;
        m_usage->RunInitNxtRef(&run);
        UsageBlock* block;
        while ((block = (UsageBlock*)m_usage->RunNxtRefPtr(&run)) != 0)
        {
            char bars[51];
            for (int i = 0; i != 50; ++i)
            {
                bars[i] = '.';
                if (block->bins[i])
                    bars[i] = 'x';
            }
        }
    }
}

// Both updates share the same 50-bin accounting. The PS2 code finishes
// the lookup before changing the first matching block.
static inline void ChangeUsage(REFTAB*& usage, char* name, unsigned int offset, unsigned int size, bool allocate)
{
    if (usage)
    {
        RefRun run;
        usage->RunInitNxtRef(&run);
        UsageBlock* block = 0;
        UsageBlock* cursor;
        while ((cursor = (UsageBlock*)usage->RunNxtRefPtr(&run)) != 0)
        {
            if (!stricmp(cursor->name, name))
            {
                block = cursor;
                break;
            }
        }
        if (block)
        {
            if (allocate)
                block->used += size;
            else
                block->used -= size;
            unsigned int first = offset / block->binSize;
            unsigned int last = (offset + size) / block->binSize;
            if (first == last)
            {
                if (allocate)
                    block->bins[first] += size;
                else
                    block->bins[first] -= size;
            }
            else
            {
                if (allocate)
                    block->bins[first] += (first + 1) * block->binSize - offset;
                else
                    block->bins[first] -= (first + 1) * block->binSize - offset;
                unsigned int end = offset + size - last * block->binSize;
                if (end)
                {
                    if (allocate)
                        block->bins[last] += end;
                    else
                        block->bins[last] -= end;
                }
                for (unsigned int i = first + 1; i < last; ++i)
                    if (allocate)
                        block->bins[i] += block->binSize;
                    else
                        block->bins[i] -= block->binSize;
            }
        }
    }
}

void ZSysMem::AllocInUsageBlock(char* name, unsigned int offset, unsigned int size)
{
    ChangeUsage(m_usage, name, offset, size, true);
}

void ZSysMem::FreeInUsageBlock(char* name, unsigned int offset, unsigned int size)
{
    ChangeUsage(m_usage, name, offset, size, false);
}

void ZSysMem::PushAllocSpy(ZAllocSpy* spy)
{
    spy->previous = m_spy;
    m_spy = spy;
}

void ZSysMem::PopAllocSpy()
{
    if (m_spy)
        m_spy = m_spy->previous;
}
