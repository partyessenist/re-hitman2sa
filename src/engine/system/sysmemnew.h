#ifndef REH2_Z_SYS_MEM_H
#define REH2_Z_SYS_MEM_H

#include "engine/ref.h"
#include "engine/target.h"
#include <new.h>

template<class T>
T* __fastcall ConstructorCall(T* memory)
{
    return new (memory) T;
}

template<class T, class A>
T* __fastcall ConstructorCall1(T* memory, A value)
{
    return memory ? new (memory) T(value) : 0;
}

template<class T, class A, class B, class C>
inline T* __fastcall ConstructorCall3(T* memory, A a, B b, C c)
{
    return new (memory) T(a, b, c);
}

class ALLOCREF;
class REFTAB;
class ZMalloc;
class ZMallocSimple;
class ZSysMem;
static REF __fastcall ConvPtr(void* pointer);
extern REH2_GAME_IMPORT ZSysMem* g_pSysMem;

// SLUS names both prefixes. Windows uses a full word for NrLinks and
// stores the size and flags together. The checked prefix ends with
// the same 16-byte header as a normal allocation.
struct MEMINFO
{
    unsigned int CheckSum;
    int NrLinks;
    unsigned int sizeAndFlags;
    REF Ref;
};

struct MEMINFOCHECK
{
    MEMINFOCHECK* Next;
    MEMINFOCHECK* Prev;
    char* File;
    int Line;
    MEMINFO header;
};

class ZAllocSpy
{
public:
    virtual void Virtual00(unsigned int size);
    virtual void Virtual04(unsigned int size);
    ZAllocSpy* previous;
};

// SLUS type 325 is a function returning uint32. AddRefController takes
// a pointer to it. Windows uses fastcall for ConvEventPtrToRef.
typedef unsigned int __fastcall pRefControlFunction(void*);

#pragma pack(push, 1)
class ZSysMem
{
public:
    ZSysMem();
    virtual ~ZSysMem();

    // SLUS uses a virtual method at +8. The Windows callers read the
    // common size field directly in checked and ordinary allocations.
    static unsigned int AllocSize(const void* ptr)
    {
        return static_cast<const MEMINFO*>(ptr)[-1].sizeAndFlags & 0x1fffffff;
    }

    virtual void* New(unsigned int size);
    virtual void* NewWithRef(unsigned int size);
    virtual bool Delete(void* pointer);
    virtual void InitializeSimpleMalloc();
    virtual void CloseSimpleMalloc();
    virtual void AddAllToCurrentSimpleMalloc();
    virtual unsigned int IsMallocSimple(char* pRam);
    virtual void CreateUsageBlock(char* name, unsigned int size);
    virtual void FreeUsageBlock(char* name);
    virtual void AllocInUsageBlock(char* name, unsigned int offset, unsigned int size);
    virtual void FreeInUsageBlock(char* name, unsigned int offset, unsigned int size);
    virtual void PrintUsageBlocks(unsigned int flags);
    virtual void FreeUsageBlocks();
    virtual void PrintZMallocStatus() {}
    virtual void CheckAndInitRefs();
    virtual void CheckAndRemoveRefs();
    virtual unsigned int SetMemColor(unsigned int color) = 0;
    virtual void OverrideMemColors(const void* ptr, unsigned int size, unsigned int color) = 0;
    virtual void PushSimpleAlloc(char* start, unsigned int size, unsigned int limit);
    virtual void PopSimpleAlloc();
    virtual bool SimpleAllocCheckAllFreed();
    virtual void DisableSimpleAlloc();
    virtual void EnableSimpleAlloc();
    virtual int SetMark(int mark) = 0;
    virtual void FreeMarked(int mark) = 0;
    virtual void PrintAllocCheck();
    virtual void Virtual6C(unsigned int, unsigned int) = 0;
    // Inferred from the paired Windows and SLUS system status calls.
    virtual void PrintStatus() = 0;
    virtual void ReportAllocation(const char* message, MEMINFOCHECK* block) = 0;
    virtual void Virtual78();
    virtual void AllocCheck() = 0;
    virtual bool CheckAllocation(MEMINFOCHECK* block) = 0;
    virtual void Virtual84();
    virtual void FreeAll() = 0;
    virtual void FlushCache() = 0;
    virtual unsigned int* GetReadOutBlock() const = 0;
    virtual int SetAllocDirection(int direction) = 0;
    virtual void Virtual98();
    virtual void Virtual9C();
    virtual void* RegisterMAllocCheck(void* pointer, const char* file, int line) = 0;
    virtual void* CreateRef(void* pointer);
    virtual void* NewChecked(unsigned int size) = 0;
    virtual void MakeUniqueChecked(void* pointer, const char* file, int line) = 0;
    virtual void MakeUnique(void* pointer) = 0;
    virtual void AddLink(void* pointer) = 0;
    virtual bool SubLink(void* pointer) = 0;
    virtual bool CheckLink(void* pointer) = 0;
    virtual void ExgRefs(void* first, void* second) = 0;
    virtual void* ConvRefToPtr(REF reference);
    virtual REF NewRef(void* pointer);
    virtual bool FreeRef(int reference);
    virtual void AddRefController(void* start, void* end, pRefControlFunction* controller);
    virtual void RemoveRefController();
    virtual void PushAllocSpy(ZAllocSpy* spy);
    virtual void PopAllocSpy();

protected:
    friend REF __fastcall ConvPtr(void* pointer);
    friend void* __fastcall ResolveReference(REF ref);
    void UpdateChecksum(void* pointer);
    ALLOCREF* m_refs;
    pRefControlFunction* m_controller;
    void* m_start;
    void* m_end;
    unsigned int m_unknown_0014;
    MEMINFOCHECK* m_first;
    MEMINFOCHECK* m_last;
    REFTAB* m_usage;
    unsigned int* m_usedRefs;
    void** m_pointers;
    ZAllocSpy* m_spy;
    bool m_useZMalloc;
    ZMalloc* m_allocator;
    ZMallocSimple* m_simple[2];
    char* m_simpleStarts[2];
    unsigned int m_depth;
    int m_disabled;
public:
    bool m_printToOverlay;
    bool m_showGeomMem;
};
#pragma pack(pop)

inline void ZSysMem::Virtual78()
{
}

// Startup shares the global directly. File-local linkage keeps the
// CRT's type_info deleting destructor bound to LIBC's free wrapper.
#if !defined(REH2_RENDER_D3D) && !defined(REH2_GAME_IMPORT_VIEW)
#include <malloc.h>
static void __cdecl operator delete(void* pointer)
{
    if (g_pSysMem != 0)
    {
        g_pSysMem->Delete(pointer);
        return;
    }
    free(pointer);
}
#endif

// PS2 sysmemnew.h, 0x10c030. VC6 leaves both condition-list calls out of line.
#ifndef REH2_CONVPTR_OUT_OF_LINE
inline
#endif
static REF __fastcall ConvPtr(void* pointer)
{
    if (!pointer)
        return 0;
    if (g_pSysMem->IsMallocSimple((char*)pointer))
        return 0;
    if (g_pSysMem->m_controller && g_pSysMem->m_start <= pointer && pointer < g_pSysMem->m_end)
        return g_pSysMem->m_controller(pointer);
    MEMINFO* header = (MEMINFO*)pointer - 1;
    if (!header->Ref)
        g_pSysMem->CreateRef(pointer);
    return header->Ref;
}

#if defined(REH2_RENDER_D3D) || defined(REH2_GAME_IMPORT_VIEW)
// The imported view must call the ordinary EXE definition. A load
// from the import slot would introduce another level of indirection.
void* __fastcall ResolveReference(REF ref);
#else
enum { RefIndexBits = 18, RefCapacity = 1 << RefIndexBits };

// Windows 0x40d7d0. The name and original implementation language
// are provisional. REF arrives in ECX and the result is returned in EAX.
// Compare the generation before fetching the pointer. The virtual method
// also rejects zero, which can differ after the first slot is retired.
inline __declspec(naked) void* __fastcall ResolveReference(REF ref)
{
    __asm
    {
        push ebx
        mov eax, g_pSysMem
        mov edx, ecx
        and ecx, RefCapacity - 1
        mov ebx, [eax]ZSysMem.m_usedRefs
        shr edx, RefIndexBits
        mov ebx, [ebx + ecx * TYPE REF]
        shr ebx, RefIndexBits
        cmp edx, ebx
        je active
        xor eax, eax
        pop ebx
        ret
    active:
        mov eax, [eax]ZSysMem.m_pointers
        pop ebx
        mov eax, [eax + ecx * 4]
        ret
    }
}
#endif

#endif
