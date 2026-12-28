#define REH2_STRING_INLINE_BASE
#define REH2_STRING_INLINE_INITIALIZE
#define REH2_SOURCE_FILE "Z:\\code\\engine\\SDL_Engine\\Glacier\\scriptdll.cpp"

#include "engine/system/module_operators.h"
#include "scriptdll.h"
#include "engine/enginedata/savetables.h"
#include "engine/system/sysfile.h"
#include "unidentified/hitman2/NifRegistry.h"
#include "engine/zstdlib/consolecommand.h"
// This depth keeps the typed allocator and string copy helpers out of line.
#pragma inline_depth(4)
#include "saveload.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/zstring.h"
#include "scriptdata.h"
#include "engine/SDL_Engine/scriptlist.h"
#include <stdio.h>
#include "engine/zstdlib/dbread.h"
#include "engine/zstdlib/reftab.h"

class CDumpNifLibCommand;
static CDumpNifLibCommand* dumpNifLib;
unsigned short msgScriptEvent;
static char ppoText[65000];

// These two console commands and their names are Windows-specific.
// The script plot command keeps a reference to the current filter.
class CScriptPlotCommand : public CConsoleCommand
{
public:
    explicit CScriptPlotCommand(MYSTR& name)
        : CConsoleCommand("ScriptPlot",
              "Show status of all running scripts (value is a wildcard, which is matched against the name of the script)"),
          m_name(name) {}

    virtual void Execute(char* value) { m_name = value; }

private:
    MYSTR& m_name;
};

class CDumpNifLibCommand : public CConsoleCommand
{
public:
    CDumpNifLibCommand()
        : CConsoleCommand("DumpNifLib",
              "DumpNifLib: Dumps NIF Library to specified file location. USAGE: dumpniflib [optional FQPN]") {}

    virtual void Execute(char* value) { ScriptDll()->DumpNifLib(value, false); }
};

void ZScriptDll::DumpNifLib(const char* name, bool normalStdio)
{
    SerialInfo_t* serial = ExportNifLib();
    if (serial)
    {
        char path[260];
        const char* filename = 0;
        if (name && (strchr(name, ':') || *name == '\\'))
            filename = name;
        else
        {
            NifRegistry registry(false);
            if (registry.Open("IO Interactive\\Sdl Compiler") && registry.GetString("Library Path", path))
            {
                if (name)
                {
                    strcat(path, "\\");
                    strcat(path, name);
                    strcat(path, ".nil");
                }
                else
                    strcat(path, "\\std.nil");
                filename = path;
            }
        }
        if (filename)
        {
            if (normalStdio)
            {
                FILE* file = fopen(filename, "wb");
                if (file)
                {
                    fwrite(serial->getBulk(), 1, serial->getBulkSize(), file);
                    fclose(file);
                }
                else
                    printf("Error: Cannot create file '%s'\n", filename);
            }
            else
                g_pSysFile->Save(filename, serial->getBulk(), serial->getBulkSize(), 0);
        }
        delete serial;
    }
}

void ZScriptDll::Init()
{
    data->scriptPlot = new CScriptPlotCommand(data->name);
    g_pSysInterface->RegisterCommand(data->scriptPlot);
    ZDllBase::Init();
    dumpNifLib = new CDumpNifLibCommand;
    g_pSysInterface->RegisterCommand(dumpNifLib);
    msgScriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 186);
    InitRunTimeTypes();
}

void ZScriptDll::InitRunTimeTypes()
{
    AddTypeToRunTimeLib("Bool", "LONG", "", "", UsageValue, 4, 1, 0);
    AddTypeToRunTimeLib("Int", "LONG", "", "float,bool", UsageValue, 4, 1, 0);
    AddTypeToRunTimeLib("Float", "FLOAT", "", "int", UsageValue, 4, 1, 0);
    AddTypeToRunTimeLib("Fuzzy", "FLOAT", "", "", UsageValue, 4, 1, 0);
    AddTypeToRunTimeLib("StateRef", 0, 0, 0, UsageValue, 4, 1, 0);
    AddTypeToRunTimeLib("String", "STRING", "", "", UsageOpaque, 4, 1, &data->factories->stringFactory);
    AddTypeToRunTimeLib("UserType", 0, 0, 0, UsageOpaque, 0, 1, &data->factories->userTypeFactory);
    AddHandleToRunTimeLib("SceneRef", "", "ZGEOMREF", "Int", "");
    AddHandleToRunTimeLib("ActorRef", "SceneRef", "ZGEOMREF", "Int", "SceneRef");
    AddHandleToRunTimeLib("SoundRef", "", "SndRef", 0, 0);
    AddHandleToRunTimeLib("SoundSetRef", "", "SndSetRef", 0, 0);
    AddHandleToRunTimeLib("AnimHandle", "", "ZGEOMREF", 0, 0);
}

void ZScriptDll::RamNuked()
{
    OpaqueString_t::clean();
    OpaqueUserType_t::clean();
}

void ZScriptDll::End()
{
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(data->scriptPlot);
    delete data->scriptPlot;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(dumpNifLib);
    delete dumpNifLib;
    data->engine->cleanMrProper();
}

bool ZScriptDll::CleanupBeforeCloseDown()
{
    return false;
}

// Provisional Windows method name. The file must contain its terminator.
const char* ZScriptDll::ReadPpoText(const char* name, void*)
{
    istring path(name);
    path = path.substr(0, path.find_last_of("."));
    path += ".ppo";
    ppoText[0] = 0;
    FILE* file = fopen(path.c_str(), "rb");
    if (file)
    {
        fseek(file, 0, SEEK_END);
        int size = ftell(file);
        char* text = new char[size];
        fseek(file, 0, SEEK_SET);
        fread(text, 1, size, file);
        fclose(file);
        if (strlen(text) >= sizeof(ppoText))
            ZDebugBreak();
        strcpy(ppoText, text);
        delete[] text;
    }
    return ppoText;
}

void ZScriptDll::KillScript(Process_t* process)
{
    data->engine->recycle(process);
}

void ZScriptDll::ForkProcess(Process_t* process)
{
    data->engine->forkProcess(process);
}

Process_t* ZScriptDll::AddScript(const char* name, CSdlDataExchange* exchange, unsigned int ref)
{
    Process_t* process = data->engine->addScript(name, exchange, false, 0);
    if (ref && process)
        process->geomRef = ref;
    return process;
}

void ZScriptDll::ScheduleProcesses()
{
    data->engine->scheduleProcesses();
    unsigned int count = 0;
    if (data->name.Length())
        count = PlotScripts(data->name);
    while (data->plotCount > count)
        --data->plotCount;
    data->plotCount = count;
}

unsigned short ZScriptDll::GetScriptEventMsg()
{
    return msgScriptEvent;
}

void ZScriptDll::PushScene(const char* name)
{
    if (!g_pSysInterface->m_engine->GetPackTime())
    {
        if (data->engineNif)
            data->engineNif->PushScene(name);
        if (data->gameNif)
            data->gameNif->PushScene(name);
    }
    ++data->sceneDepth;
    msgScriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 370);
}

void ZScriptDll::PopScene()
{
    --data->sceneDepth;
    if (!data->sceneDepth)
        data->engine->recycleAllProcesses();
    if (!g_pSysInterface->m_engine->GetPackTime())
    {
        if (data->engineNif)
            data->engineNif->PopScene();
        if (data->gameNif)
            data->gameNif->PopScene();
    }
    msgScriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 387);
}

void ZScriptDll::AllocSequenceEnd()
{
}

SerialInfo_t* ZScriptDll::ExportNifLib()
{
    return data->engine->exportNifLib();
}

void ZScriptDll::AddEventTranslator(const char* name, ScriptEventTranslator_t* translator)
{
    data->events.registerEvent(name, translator);
}

unsigned int ZScriptDll::PlotScripts(const MYSTR& name)
{
    unsigned int count = 0;
    unsigned int i = 0;
    Process_t* process;
    while (data->engine->getStatusString(i++, process))
    {
        if (!process || !striwcmp(process->getHostObjectName(), name))
            ++count;
    }
    return count;
}

const char* ZScriptDll::getStatusString(Process_t* process)
{
    return data->engine->getStatusString(process);
}

void ZScriptDll::FillImportData(CSdlDataExchange* exchange, const char* input)
{
    const char* first = input + 1;
    const char* params = first + strlen(first) + 2;
    DBREAD read;
    read.SetDataBlock((void*)(params + strlen(params) + 1));
    MYSTR list(params);
    char* start = list;
    char* end;
    while ((end = strchr(start, ';')) != 0)
    {
        *end = 0;
        char* name = strrchr(start, ' ');
        if (!name)
            break;
        ++name;
        start = end + 1;
        char* value = strrchr(name, '=');
        if (value)
            *value = 0;
        union { double d[64]; float f[64]; int i[64]; } values;
        switch (read.GetType())
        {
        case 4:
        {
            char* text = read;
            exchange->setExportSymbol(name, text);
            break;
        }
        case 5:
            (char*)read;
            break;
        case 1:
        {
            read.GetArray(values.d);
            break;
        }
        case 2:
        {
            read.GetArray(values.f);
            exchange->setExportSymbol(name, values.f[0]);
            break;
        }
        case 3:
        {
            read.GetArray(values.i);
            exchange->setExportSymbol(name, values.i[0]);
            break;
        }
        case 8:
        {
            unsigned int geom = read;
            exchange->setExportSymbol(name, (int)geom);
            break;
        }
        case 11:
        {
            unsigned int sound = read;
            exchange->setExportSymbol(name, (int)sound);
            break;
        }
        case 10:
            (unsigned int)read;
            break;
        case 9:
        {
            REFTAB refs(32);
            read.GetRefTab(&refs);
            break;
        }
        case 7:
            read.Next();
            break;
        default:
            return;
        }
    }
}

CSdlDataExchange* ZScriptDll::ProduceNewDataExchange()
{
    return new CSdlDataExchange;
}

void ZScriptDll::ConsumeDataExchange(CSdlDataExchange* exchange)
{
    delete exchange;
}

void ZScriptDll::NotifyRecycleProcess(Process_t* process)
{
    if (!process->parent)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(process->geomRef);
        if (geom && geom->m_events && geom->m_events->script)
            geom->m_events->clearAttachedScripts();
    }
}

void ZScriptDll::Save(ZSaveGame* game)
{
    game->SetBufferNr(ST_SCRIPTS);
    *game << data->name << data->plotCount << data->sceneDepth;
    SaveSerialInfo_t serial(*game);
    serial.allocBulk(1000000);
    data->engine->toSerial(serial);
}

void ZScriptDll::Load(ZLoadGame* game)
{
    data->engine->recycleAllProcesses();
    game->SetBufferNr(ST_SCRIPTS);
    *game >> data->name >> data->plotCount >> data->sceneDepth;
    LoadSerialInfo_t serial(*game);
    data->engine->fromSerial(serial);
    for (unsigned int i = 0; i < data->engine->getNumProcesses(); ++i)
    {
        Process_t* process = data->engine->getProcess(i);
        if (!process->parent)
        {
            unsigned int ref = process->geomRef;
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (geom)
            {
                if (!geom->m_events)
                    geom->CreateExData();
                if (!geom->m_events->script)
                {
                    geom->m_events->script = new ExGeomData::SScriptControl;
                    geom->m_events->script->pSP = new ExGeomData::SScriptControl::SScriptProcess;
                }
                ExGeomData::SScriptControl::SScriptProcess* binding = geom->m_events->script->pSP;
                binding->m_pScript = process;
            }
        }
    }
}

void ZScriptDll::ForceStdio(bool enabled)
{
    if (data->host)
        data->host->forceNormalStdio(enabled);
    else
        ModuleDebugBreak();
}

bool ZScriptDll::IsExportingNif()
{
    return data->host->normalStdio;
}

void ZScriptDll::RegisterNifInterfaceDll(NifDllType_e type, ZDllBase* dll)
{
    switch (type)
    {
    case EngineNif: data->engineNif = dll; break;
    case GameNif: data->gameNif = dll; break;
    }
}

void ZScriptDll::UnRegisterNifInterfaceDll(NifDllType_e type)
{
    switch (type)
    {
    case EngineNif: data->engineNif = 0; break;
    case GameNif: data->gameNif = 0; break;
    }
}

void ZScriptDll::DumpCurrentScriptCallStack(int)
{
    ModuleDebugBreak();
}

int ZScriptDll::GetProcNum()
{
    ModuleDebugBreak();
    return -1;
}

void ZScriptDll::GetDebugInfoForProcess(Process_t* process, unsigned int& ip, const char*& state)
{
    state = "<Invalid process>";
    ip = 0x0fffffff;
    if (data->engine->checkValidProcess(process))
    {
        state = process->getCurrentStateName();
        ip = process->getCurrentIP();
    }
}

void ZScriptDll::AddTypeToRunTimeLib(const char* name, const char* a, const char* b,
                                    const char* c, TypeUsage_t usage, unsigned int bytes,
                                    unsigned int mask, OpaqueFactory_t* factory)
{
    data->engine->types->addNewType(name, a, b, c, usage, bytes, mask, factory);
}

void ZScriptDll::AddTypeToRunTimeLib(const char* name, const char* a, unsigned int bytes,
                                    unsigned int mask, OpaqueFactory_t* factory, TypeContext_t context)
{
    data->engine->types->addNifType(name, a, bytes, mask, factory, context);
}

void ZScriptDll::AddHandleToRunTimeLib(const char* name, const char* a, const char* b,
                                      const char* c, const char* d)
{
    data->engine->types->addNewHandle(name, a, b, c, d);
}

void ZScriptDll::SendEvent(Process_t* process, const char* name, void* data)
{
    this->data->events.sendEvent(process, name, data);
}

void ZScriptDll::SendEvent(Process_t* process, unsigned short msg, void* data)
{
    const char* name = g_pSysInterface->m_engine->GetZMsgName(msg);
    if (name && process)
        this->data->events.sendEvent(process, name, data);
}

void ZScriptDll::ConfigureScheduler(ExternalScheduler_t* scheduler)
{
    if (scheduler)
        scheduler->engine = data->engine;
    data->engine->configureScheduler(scheduler);
}

bool ZScriptDll::IsScriptDerivedFrom(const char*, const char*)
{
    return false;
}

void ZScriptDll::CountParamsToScriptInScript(const char*)
{
}

template class zstd::list<istring, zstd::member_glacier_allocator>;
