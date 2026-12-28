#include "sysmemwintel.h"
#include "engine/system/sysinterface.h"
#include "engine/system/syscom.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/AllocRef.h"
#include <windows.h>
#include <malloc.h>
#include <string.h>

static CRITICAL_SECTION memoryLock;

void ZSysMemWin::Virtual6C(unsigned int, unsigned int)
{
}

void ZSysMemWin::PrintZMallocStatus()
{
    m_allocator->PrintStatus();
}

void ZSysMemWin::PrintStatus()
{
}

unsigned int ZSysMemWin::SetMemColor(unsigned int color)
{
    return m_allocator->SetAllocColor(color);
}

void ZSysMemWin::OverrideMemColors(const void* ptr, unsigned int size, unsigned int color)
{
    m_allocator->ColorMemBlock((const char*)ptr, size, color);
}

int ZSysMemWin::SetMark(int mark)
{
    return m_allocator->SetMark(mark);
}

void ZSysMemWin::FreeMarked(int mark)
{
    m_allocator->FreeMarked(mark);
}

ZSysMemWin::ZSysMemWin(char*, int, unsigned int)
{
    InitializeCriticalSection(&memoryLock);
    m_allocator = new ZMalloc(0, -1, 0);
    g_pSysMem = this;
    CheckAndInitRefs();
    m_initialized = true;
}

ZSysMemWin::~ZSysMemWin()
{
    CheckAndRemoveRefs();
    AllocCheck();
    g_pSysMem = 0;
    DeleteCriticalSection(&memoryLock);
}

void ZSysMemWin::ReportAllocation(const char* message, MEMINFOCHECK* block)
{
    char buffer[512];
    strcpy(buffer, message);
    strcat(buffer, "File:%-12s Line:%4d, Links: %3d, Size:%6d");
    if (IsBadReadPtr(block->File, 8))
        g_pSysCom->UPrintFAlways(buffer, "[invalid file]",
                                 block->Line, block->header.NrLinks, block->header.sizeAndFlags & 0x1fffffff);
    else
        g_pSysCom->UPrintFAlways(buffer, block->File,
                                 block->Line, block->header.NrLinks, block->header.sizeAndFlags & 0x1fffffff);
}

void ZSysMemWin::Virtual78()
{
}

bool ZSysMemWin::CheckAllocation(MEMINFOCHECK* block)
{
    bool error = false;
    unsigned int sum = block->header.CheckSum;
    UpdateChecksum(block + 1);
    if (block->header.CheckSum != sum)
    {
        ReportAllocation("Memory underrun for ", block);
        error = true;
    }
    unsigned int size = block->header.sizeAndFlags & 0x1fffffff;
    if (*(unsigned int*)((char*)(block + 1) + size) != 0x87654321)
    {
        ReportAllocation("Memory overrun for ", block);
        error = true;
    }
    return error;
}

void ZSysMemWin::AllocCheck()
{
    for (MEMINFOCHECK* block = m_first; block; block = block->Next)
        CheckAllocation(block);
}

void ZSysMemWin::ExgRefs(void* first, void* second)
{
    REF a = ConvPtr(first);
    REF b = ConvPtr(second);
    m_pointers[a & m_refs->m_lRefAnd] = second;
    m_pointers[b & m_refs->m_lRefAnd] = first;
    ((MEMINFO*)first)[-1].Ref = b;
    ((MEMINFO*)second)[-1].Ref = a;
    UpdateChecksum(first);
    UpdateChecksum(second);
}

void* ZSysMemWin::RegisterMAllocCheck(void* pointer, const char* file, int line)
{
    Enter();
    MEMINFOCHECK* block = (MEMINFOCHECK*)pointer - 1;
    const char* name = strrchr(file, '\\');
    if (name)
        ++name;
    else
        name = file;
    block->File = (char*)malloc(strlen(name) + 1);
    strcpy(block->File, name);
    block->Line = line;
    UpdateChecksum(pointer);
    Leave();
    return pointer;
}

void* ZSysMemWin::New(unsigned int size)
{
    Enter();
    void* ptr = ZSysMem::New(size);
    Leave();
    return ptr;
}

void* ZSysMemWin::NewWithRef(unsigned int size)
{
    Enter();
    void* ptr = ZSysMem::NewWithRef(size);
    Leave();
    return ptr;
}

void* ZSysMemWin::NewChecked(unsigned int size)
{
    Enter();
    MEMINFOCHECK* block;
    if (!m_useZMalloc)
    {
        block = (MEMINFOCHECK*)malloc(size + sizeof(MEMINFOCHECK) + 4);
        block->header.sizeAndFlags = size | 0x80000000;
    }
    else
    {
        block = (MEMINFOCHECK*)m_allocator->Malloc(size + sizeof(MEMINFOCHECK) + 4);
        block->header.sizeAndFlags = size | 0xc0000000;
    }
    block->Prev = m_last;
    block->Next = 0;
    if (m_last)
        m_last->Next = block;
    else
        m_first = block;
    m_last = block;
    char* ptr = (char*)(block + 1);
    memset(ptr, 0xed, size);
    *(unsigned int*)((char*)block + size + sizeof(MEMINFOCHECK)) = 0x87654321;
    block->Line = 0;
    block->File = 0;
    block->header.NrLinks = 1;
    block->header.Ref = 0;
    UpdateChecksum(ptr);
    if (block->Prev)
        UpdateChecksum(block->Prev + 1);
    Leave();
    return ptr;
}

// Access the packed buffer through the engine throughout this test.
// Hoisting the buffer into a temporary changes both MakeUnique prologues.
static inline void CheckSharedAddress(void* ptr, ZEngineDataBase* engine)
{
    if (engine->CheckInPackBuffer(ptr))
        ModuleDebugBreak();
}

static inline void CheckStaticBuffer(void* pointer, ZEngineDataBase* engine)
{
    if (engine)
        CheckSharedAddress(pointer, engine);
}

void ZSysMemWin::MakeUnique(void* pointer)
{
    void** slot = static_cast<void**>(pointer);
    void* ptr = *slot;
    CheckSharedAddress(ptr, g_pSysInterface->m_engine);
    MEMINFO* header = static_cast<MEMINFO*>(ptr) - 1;
    if (header->NrLinks != 1)
    {
        void* copy = New(ZSysMem::AllocSize(ptr));
        memcpy(copy, ptr, ZSysMem::AllocSize(ptr));
        *slot = copy;
        --header->NrLinks;
    }
}

void ZSysMemWin::MakeUniqueChecked(void* pointer, const char* file, int line)
{
    void** slot = static_cast<void**>(pointer);
    void* ptr = *slot;
    CheckSharedAddress(ptr, g_pSysInterface->m_engine);
    MEMINFO* header = static_cast<MEMINFO*>(ptr) - 1;
    if (header->NrLinks != 1)
    {
        void* copy = RegisterMAllocCheck(NewChecked(ZSysMem::AllocSize(ptr)), file, line);
        memcpy(copy, ptr, ZSysMem::AllocSize(ptr));
        *slot = copy;
        --header->NrLinks;
        UpdateChecksum(ptr);
    }
}

bool ZSysMemWin::Delete(void* pointer)
{
    Enter();
    bool result = ZSysMem::Delete(pointer);
    Leave();
    return result;
}

void ZSysMemWin::AddLink(void* pointer)
{
    if (!g_pSysMem->IsMallocSimple((char*)pointer))
    {
        CheckStaticBuffer(pointer, g_pSysInterface->m_engine);
        ++((MEMINFO*)pointer)[-1].NrLinks;
        UpdateChecksum(pointer);
    }
}

bool ZSysMemWin::SubLink(void* pointer)
{
    if (!g_pSysMem->IsMallocSimple((char*)pointer))
    {
        CheckStaticBuffer(pointer, g_pSysInterface->m_engine);
        MEMINFO* header = (MEMINFO*)pointer - 1;
        --header->NrLinks;
        UpdateChecksum(pointer);
        if (!header->NrLinks)
            return true;
        if (header->NrLinks < 0)
            g_pSysCom->UPrintFAlways("Nr links less than zero\n");
    }
    return false;
}

bool ZSysMemWin::CheckLink(void* pointer)
{
    CheckStaticBuffer(pointer, g_pSysInterface->m_engine);
    if (g_pSysMem->IsMallocSimple((char*)pointer))
        return false;
    if (((MEMINFO*)pointer)[-1].NrLinks != 1)
        return true;
    return false;
}

void ZSysMemWin::FreeAll()
{
    while (m_first)
        Delete(m_first + 1);
}

void ZSysMemWin::Leave()
{
    LeaveCriticalSection(&memoryLock);
}

void ZSysMemWin::Enter()
{
    EnterCriticalSection(&memoryLock);
}
