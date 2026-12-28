class ZSysMem;
class ZSysCom;
class ZSysFile;
class ZSysInterface;
class ZSysInput;
class ZCLASSINFO;
class ZDllBase;

__declspec(dllexport) ZSysMem* g_pSysMem = 0;
__declspec(dllexport) ZSysCom* g_pSysCom = 0;
__declspec(dllexport) ZSysFile* g_pSysFile = 0;
__declspec(dllexport) ZSysInterface* g_pSysInterface = 0;
__declspec(dllexport) ZSysInput* g_pSysInput = 0;

__declspec(dllexport) int GlobalEngineVersion = 192;

__declspec(dllexport) ZCLASSINFO* g_pClassFirst = 0;
__declspec(dllexport) ZCLASSINFO* g_pClassLast = 0;
__declspec(dllexport) ZCLASSINFO* g_pGeomResourceFirst = 0;
__declspec(dllexport) ZCLASSINFO* g_pGeomResourceLast = 0;
__declspec(dllexport) ZDllBase* g_pScriptDll = 0;
__declspec(dllexport) ZDllBase* g_pScriptIfDll = 0;
__declspec(dllexport) void* g_pGlobalCom = 0;
__declspec(dllexport) void (__fastcall* g_pInt3Handler)() = 0;
