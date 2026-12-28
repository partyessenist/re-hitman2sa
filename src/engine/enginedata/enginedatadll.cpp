#include "enginedatadll.h"
#include "enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/system/sysfile.h"

extern "C" __declspec(dllexport) ZDllBase* Create()
{
    return new CEngineDataObject;
}

bool CEngineDataObject::CleanupBeforeCloseDown()
{
    return false;
}

void CEngineDataObject::End()
{
    g_pSysInterface->SetEngineData(0);
}

const char* GetEngineDataPath()
{
    const char* path = g_pSysInterface->m_defaultScene;
    if (!*path)
        return g_pSysInterface->m_projectFile;
    return path;
}

void CEngineDataObject::Init()
{
    const char* path = GetEngineDataPath();
    g_pSysFile->RemoveLoadFilter(".anm");
    g_pSysInterface->SetEngineData(new ZEngineDataBase(path));
}
