#ifndef REH2_DLLBASE_H
#define REH2_DLLBASE_H

struct HINSTANCE__;
typedef int (__stdcall* RenderD3DProc)();

#pragma pack(push, 1)
// The module-owning ancestor supplies the first fifteen virtual slots.
class ZDllBase
{
public:
    ZDllBase();
    virtual ~ZDllBase();
    virtual bool CleanupBeforeCloseDown();
    virtual void FreeMem();
    virtual void Init();
    virtual void End();
    virtual void PushScene(const char* pszName);
    virtual void PopScene();
    virtual void AllocSequenceStart();
    virtual void AllocSequenceEnd();
    virtual void InsertStart();
    virtual void InsertEnd();
    virtual void CrashFree();
    virtual void Set(HINSTANCE__* hHandle, const char* pDllName);
    virtual RenderD3DProc GetAddress(const char* pProcName);
    virtual void PrintStatus() {}

    // PS2 dllbase.cpp FDR 1780, type 373. The Windows loader also
    // accesses both fields directly.
    char* m_pName;
    HINSTANCE__* m_Handle;
};
#pragma pack(pop)

// SLUS types 369 and 374. The Windows loader passes no arguments.
typedef ZDllBase* (__cdecl *DLLCREATE)();
typedef void (__cdecl *DLLFUNCTION)();

#endif
