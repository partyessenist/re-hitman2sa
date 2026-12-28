#include "modules.h"
#include "engine/system/_wintel/ExceptionRuntime.h"
#include "engine/SDL_Engine/Glacier/scriptdll.h"
#include "engine/SDL_Engine/scriptengine.h"
#include "engine/system/_wintel/timestamp.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsextend/zactor.h"

class Hitman2ScriptScheduler_t : public ExternalScheduler_t
{
public:
    Hitman2ScriptScheduler_t() : index(0)
    {
        schedule = &Hitman2ScriptScheduler_t::scheduleProcessOnce;
    }

private:
    void scheduleProcessOnce(DynamicStack_t<Process_t*>& processes)
    {
        ReadTimeStamp();
        if (index >= processes.getNumStacked())
            index = 0;
        for (; index < processes.getNumStacked(); ++index)
            run(processes[index]);
        schedule = &Hitman2ScriptScheduler_t::scheduleProcessesVisible;
    }

    static bool deferActor(const ZGEOM* geom)
    {
        return geom->IsDerivedFrom(ZActor::TypeID) &&
            !(geom->m_pBaseGeom->Control() & BaseGeomControl::InDrawSet);
    }

    void scheduleProcessesVisible(DynamicStack_t<Process_t*>& processes)
    {
        ReadTimeStamp();
        for (unsigned int i = 0; i < processes.getNumStacked(); ++i)
        {
            Process_t* process = processes[i];
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(process->geomRef);
            if (geom && !deferActor(geom))
                run(process);
        }
        ReadTimeStamp();
        if (index >= processes.getNumStacked())
            index = 0;
        ReadTimeStamp();
        unsigned __int64 deadline = ReadTimeStamp() + g_pSysInterface->m_tickRate * 0.005f;
        int count = 0;
        for (; index < processes.getNumStacked(); ++index)
        {
            Process_t* process = processes[index];
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(process->geomRef);
            if (geom && deferActor(geom))
            {
                if (count > 3 && ReadTimeStamp() > deadline)
                    break;
                ++count;
                run(process);
            }
        }
        ReadTimeStamp();
    }

    void run(Process_t* process)
    {
        engine->runProcess(process);
        if (process->cpu.flags & Process_t::CPU_State_t::Terminate)
            engine->recycle(process);
    }

    unsigned int index;
    void (Hitman2ScriptScheduler_t::*schedule)(DynamicStack_t<Process_t*>& processes);

public:
    virtual void scheduleProcesses(DynamicStack_t<Process_t*>& processes)
    {
        (this->*schedule)(processes);
    }
    virtual unsigned int opaqueCallCycleThreshold() { return 1000000; }
};

// The two pointers occupy consecutive Windows words. Placement of the
// exception logger's path in project startup is provisional.
Hitman2ScriptScheduler_t* g_pHM2Scheduler;
MYSTR* g_errorLogPath;

void InitializeProjectInterfaces()
{
    g_pHM2Scheduler = new Hitman2ScriptScheduler_t;
    static_cast<ZScriptDll*>(g_pScriptDll)->ConfigureScheduler(g_pHM2Scheduler);
}

void DestroyProjectInterfaces()
{
    delete g_pHM2Scheduler;
    g_pHM2Scheduler = 0;
}
