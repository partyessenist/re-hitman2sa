#ifndef REH2_SCRIPTENGINE_H
#define REH2_SCRIPTENGINE_H

#include "engine/SDL_Shared/dynamicarray.h"
#include "scriptvm.h"
#include "engine/SDL_Shared/ppo.h"
#include "engine/SDL_Shared/runtime_typelib.h"

namespace SDL { template<class T> class List; }
class SdlHostDataExchange_t;

class PPOLibrary_t
{
public:
    PPOLibrary_t() { clearLibrary(); }

    struct PPOAndVMImage_t
    {
        PPO_t ppo;
        VMImageInfo_t image;
    };

    void fromSerialPatchData(Process_t*, SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    void toSerialPatchData(Process_t*, SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    void collectOpaqueObjectInfo(Process_t*, OpaqueObjectSerialBuffer_t&);
    const char* getFilenameOfVMImage(VMImageInfo_t*);
    PPOAndVMImage_t* loadDependencies(const char*, SDL::List<istring>*);
    void patchPrecompiledBinary(PPO_t&, Process_t*, SdlHostDataExchange_t*);
    void clearLibrary();
    Process_t* loadProcess(const char* name, SdlHostDataExchange_t* exchange,
                           bool flag, SDL::List<istring>* names);
    void removePatchObjects(Process_t* process);

    typedef SDL::Map<istring, PPOAndVMImage_t*, 0> ImageMap;
    ImageMap images;
};

class ScriptEngine_t;
class ScriptHostInterface_t;
class ZScriptDll;
class SerialInfo_t;

class ExternalScheduler_t
{
public:
    virtual void scheduleProcesses(DynamicStack_t<Process_t*>& processes) = 0;
    virtual unsigned int opaqueCallCycleThreshold() = 0;

protected:
    friend class ZScriptDll;
    ScriptEngine_t* engine;
};

class ScriptEngine_t
{
public:
    ScriptEngine_t(ScriptHostInterface_t& host, unsigned int);
    ~ScriptEngine_t();
    void forkProcessThread(Process_t*, int address);
    void configureScheduler(ExternalScheduler_t* scheduler);
    int importNativeInt(const istring& name, SdlHostDataExchange_t* exchange);
    float importNativeFloat(const istring& name, SdlHostDataExchange_t* exchange);
    char* importNativeString(const istring& name, SdlHostDataExchange_t* exchange);
    void* importNativeInterface(const istring& name, const istring& type, SdlHostDataExchange_t* exchange);
    void jitBindOpaqueObject(Process_t*, PPO_t::PPOPatch_t*);
    void forkProcess(Process_t* process);
    void dumpOOUsage();
    void throwDivideByZero(Process_t* process);
    void runProcess(Process_t* process);
    void recycle(Process_t* process);
    void scheduleProcesses();
    const char* getStatusString(Process_t* process);
    const char* getNextStatusString(bool reset, const char* filter);
    const char* getStatusString(unsigned int index, Process_t*& process);
    const char* getStatusString();
    const char* getLastStatusString();
    void handleEventsForProcess(Process_t* process);
    bool checkValidProcess(Process_t* process);
    void recycleAllProcesses();
    void cleanMrProper();
    Process_t* addScript(const char* name, SdlHostDataExchange_t* exchange,
                         bool flag, SDL::List<istring>* names);
    SerialInfo_t* exportNifLib();
    unsigned int getNumProcesses();
    int getProcessNum(Process_t* process);
    void dumpCurrentScriptCallStack(int index);
    void toSerial(SerialInfo_t& serial);
    void fromSerial(SerialInfo_t& serial);

private:
    Process_t* getProcess(unsigned int i) { return processes[i]; }
    friend class ZScriptDll;
    RunTimeTypeLibrary_t* types;
    PPOLibrary_t* library;
    // SLUS getLastStatusString and getNextStatusString identify these
    // roles. The indexed Windows getter uses a separate static buffer.
    istring lastStatusString;
    int statusIndex;
    DynamicStack_t<Process_t*> processes;
    DynamicStack_t<Process_t*> activeProcesses;
    ScriptHostInterface_t& host;
    unsigned int unknown_0034;
    unsigned int unknown_0038;
    ExternalScheduler_t* scheduler;
    istring unknown_0040;

    static ScriptEngine_t* currentScriptInstance;
};

#endif
