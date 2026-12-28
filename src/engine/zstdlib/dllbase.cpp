#include <windows.h>
#include <string.h>
#include "dllbase.h"
#include "engine/system/module_new.h"

ZDllBase::ZDllBase()
{
    m_pName = 0;
    m_Handle = 0;
}

ZDllBase::~ZDllBase()
{
    if (m_pName)
        delete[] m_pName;
}

bool ZDllBase::CleanupBeforeCloseDown()
{
    return true;
}

void ZDllBase::Set(HMODULE hHandle, const char* pDllName)
{
    if (m_pName)
        delete[] m_pName;
    m_pName = new char[strlen(pDllName) + 1];
    strcpy(m_pName, pDllName);
    m_Handle = hHandle;
}

void ZDllBase::FreeMem() {}
void ZDllBase::Init() {}
void ZDllBase::End() {}
void ZDllBase::PushScene(const char*) {}
void ZDllBase::PopScene() {}
void ZDllBase::AllocSequenceStart() {}
void ZDllBase::AllocSequenceEnd() {}
void ZDllBase::InsertStart() {}
void ZDllBase::InsertEnd() {}
void ZDllBase::CrashFree() {}

RenderD3DProc ZDllBase::GetAddress(const char* pProcName)
{
    HMODULE module = m_Handle;
    if (module == 0)
    {
        return 0;
    }
    return GetProcAddress(module, pProcName);
}
