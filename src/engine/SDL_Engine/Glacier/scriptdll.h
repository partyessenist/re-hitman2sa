#ifndef REH2_SCRIPTDLL_H
#define REH2_SCRIPTDLL_H

#include "scriptmodules.h"

#include "engine/SDL_Shared/runtime_typelib.h"

namespace SDL { template<class T> class List; }
struct Process_t;
class CSdlDataExchange;
class ScriptEventTranslator_t;
class MYSTR;
class ExternalScheduler_t;
struct ScriptData_t;
class ZLoadGame;
class ZSaveGame;

class ZScriptDll : public ZDllBase
{
public:
    // Values inferred from scriptfactory and hm2scriptfactory.
    enum NifDllType_e { EngineNif, GameNif };

    ZScriptDll();
    virtual ~ZScriptDll();
    virtual bool CleanupBeforeCloseDown();
    virtual void Init();
    virtual void End();
    virtual void PushScene(const char* name);
    virtual void PopScene();
    virtual void AllocSequenceEnd();
    virtual Process_t* AddScript(const char* name, CSdlDataExchange* exchange, unsigned int ref);
    virtual void AddEventTranslator(const char* name, ScriptEventTranslator_t* translator);
    virtual void ForkProcess(Process_t* process);
    virtual void FillImportData(CSdlDataExchange* exchange, const char* input);
    virtual void CleanMrProper();
    virtual unsigned short GetScriptEventMsg();
    virtual CSdlDataExchange* ProduceNewDataExchange();
    virtual void ConsumeDataExchange(CSdlDataExchange* exchange);
    virtual void SendEvent(Process_t* process, const char* name, void* data);
    virtual void SendEvent(Process_t* process, unsigned short msg, void* data);
    virtual void ConfigureScheduler(ExternalScheduler_t* scheduler);
    virtual void KillScript(Process_t* process);
    virtual const char* GetScriptEngineStatus() { return "Go AWAY!"; }
    virtual const char* GetNextStatusLine(bool) { return 0; }
    virtual void DumpNifLib(const char* name, bool normalStdio);
    virtual void InitRunTimeTypes();
    virtual void DumpCurrentScriptCallStack(int);
    virtual int GetProcNum();
    virtual unsigned int PlotScripts(const MYSTR& name);
    virtual const char* getStatusString(Process_t* process);
    virtual void ForceStdio(bool enabled);
    virtual bool IsExportingNif();
    virtual void GetDebugInfoForProcess(Process_t* process, unsigned int& ip, const char*& state);
    virtual void RamNuked();
    virtual void ScheduleProcesses();
    virtual void NotifyRecycleProcess(Process_t* process);
    virtual void AddTypeToRunTimeLib(const char* name, const char* a, const char* b, const char* c, TypeUsage_t usage, unsigned int bytes, unsigned int mask, OpaqueFactory_t* factory);
    virtual void AddTypeToRunTimeLib(const char* name, const char* a, unsigned int bytes, unsigned int mask, OpaqueFactory_t* factory, TypeContext_t context);
    virtual void AddHandleToRunTimeLib(const char* name, const char* a, const char* b, const char* c, const char* d);
    virtual SerialInfo_t* ExportNifLib();
    virtual bool IsScriptDerivedFrom(const char*, const char*);
    virtual void CountParamsToScriptInScript(const char*);
    virtual void RegisterNifInterfaceDll(NifDllType_e type, ZDllBase* dll);
    virtual void UnRegisterNifInterfaceDll(NifDllType_e type);
    // Windows-only slots with provisional names and second argument types.
    virtual const char* ReadPpoText(const char* name, void*);
    virtual bool CollectPpoNames(const char* name, SDL::List<istring>* names);
    virtual void Load(ZLoadGame* game);
    virtual void Save(ZSaveGame* game);

private:
    ScriptData_t* data;
};

inline ZScriptDll* ScriptDll()
{
    return static_cast<ZScriptDll*>(g_pScriptDll);
}

#endif
