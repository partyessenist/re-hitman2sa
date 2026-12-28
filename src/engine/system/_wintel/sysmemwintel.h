#ifndef REH2_SYSMEMWINTEL_H
#define REH2_SYSMEMWINTEL_H

#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/zmalloc.h"

// Provisional Windows subclass name. The last two slots are Windows only.
#pragma pack(push, 1)
class ZSysMemWin : public ZSysMem
{
public:
    ZSysMemWin(char* start, int size, unsigned int itemSize);
    virtual ~ZSysMemWin();
    virtual void* New(unsigned int size);
    virtual void* NewWithRef(unsigned int size);
    virtual bool Delete(void* pointer);
    virtual void PrintZMallocStatus();
    virtual unsigned int SetMemColor(unsigned int color);
    virtual void OverrideMemColors(const void* ptr, unsigned int size, unsigned int color);
    virtual int SetMark(int mark);
    virtual void FreeMarked(int mark);
    virtual void Virtual6C(unsigned int, unsigned int);
    virtual void PrintStatus();
    virtual void ReportAllocation(const char* message, MEMINFOCHECK* block);
    virtual void Virtual78();
    virtual void AllocCheck();
    virtual bool CheckAllocation(MEMINFOCHECK* block);
    virtual void FreeAll();
    virtual void FlushCache() {}
    virtual unsigned int* GetReadOutBlock() const { return m_allocator->GetReadOutBlock(); }
    virtual int SetAllocDirection(int direction)
    {
        return m_allocator->SetAllocDirection(direction);
    }
    virtual void* RegisterMAllocCheck(void* pointer, const char* file, int line);
    virtual void* NewChecked(unsigned int size);
    virtual void MakeUniqueChecked(void* pointer, const char* file, int line);
    virtual void MakeUnique(void* pointer);
    virtual void AddLink(void* pointer);
    virtual bool SubLink(void* pointer);
    virtual bool CheckLink(void* pointer);
    virtual void ExgRefs(void* first, void* second);
    virtual void Leave();
    virtual void Enter();

private:
    bool m_initialized;
};
#pragma pack(pop)

#endif
