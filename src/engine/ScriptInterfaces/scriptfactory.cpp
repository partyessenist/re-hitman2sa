#include "engine/ScriptInterfaces/nif_factory.h"
#include "engine/system/sysmemnew.h"
#include "engine/ScriptInterfaces/engine_if.h"
#include "engine/ScriptInterfaces/dialog_if.h"
#include "engine/ScriptInterfaces/item_if.h"
#include "engine/ScriptInterfaces/scene_if.h"
#include "engine/ScriptInterfaces/sound_if.h"
#include "engine/ScriptInterfaces/zgeom_if.h"
#include "engine/ScriptInterfaces/tracklink_if.h"
#include "engine/ScriptInterfaces/actor_if.h"
#include "engine/ScriptInterfaces/list_if.h"
#include "engine/ScriptInterfaces/conditionlist_if.h"

#include "scriptfactory.h"
#include "engine/SDL_Engine/Glacier/scriptdll.h"
#include "engine/SDL_Engine/Glacier/glacierhost.h"

DECLARE_OPAQUE_FACTORY(NIFFactory_t);

#define SCRIPT_TYPES(X) \
    X("Engine_If", ZScriptEngineInterface_t) \
    X("Dialog_If", ZScriptDialogInterface_t) \
    X("Item_If", ZScriptItemInterface_t) \
    X("Scene_If", ZScriptSceneInterface_t) \
    X("Sound_If", ZScriptSoundInterface_t) \
    X("Geom_If", ZGeomIf) \
    X("Link_If", ZLinkIf) \
    X("Actor_If", ZActorIf) \
    X("List_If", ZListIf) \
    X("ConditionList_If", ZConditionListIf)

DEFINE_NIF_FACTORY(NIFFactory_t, SCRIPT_TYPES)

ZScriptInterfaceDll::ZScriptInterfaceDll()
{
    factory = new NIFFactory_t;
    stdEvent = new StdEventTranslator_t;
    emptyEvent = new EmptyEventTranslator_t;
    linkEvent = new LinkEventTranslator_t;
    soundEvent = new SoundEventTranslator_t;
    visibleEvent = new VisibleEventTranslator_t;
    triggerEvent = new TriggerEventTranslator_t;
    stringEvent = new StringEventTranslator_t;
}

ZScriptInterfaceDll::~ZScriptInterfaceDll()
{
    End();
    delete stringEvent;
    delete triggerEvent;
    delete visibleEvent;
    delete soundEvent;
    delete linkEvent;
    delete emptyEvent;
    delete stdEvent;
    delete factory;
}

void ZScriptInterfaceDll::Init()
{
    ZDllBase::Init();
    ScriptDll()->RegisterNifInterfaceDll(ZScriptDll::EngineNif, this);
    ScriptDll()->AddTypeToRunTimeLib("Engine_If", 0, 4, 1, factory, ContextSingleton);
    ScriptDll()->AddTypeToRunTimeLib("Dialog_If", 0, 4, 1, factory, ContextSingleton);
    ScriptDll()->AddTypeToRunTimeLib("Item_If", 0, 4, 1, factory, ContextSingleton);
    ScriptDll()->AddTypeToRunTimeLib("Scene_If", 0, 4, 1, factory, ContextSingleton);
    ScriptDll()->AddTypeToRunTimeLib("Sound_If", 0, 4, 1, factory, ContextSingleton);
    ScriptDll()->AddTypeToRunTimeLib("Geom_If", "ZGEOMREF", 4, 1, factory, ContextValue);
    ScriptDll()->AddTypeToRunTimeLib("Link_If", "ZGEOMREF", 4, 1, factory, ContextValue);
    ScriptDll()->AddTypeToRunTimeLib("Actor_If", "ZGEOMREF", 4, 1, factory, ContextValue);
    ScriptDll()->AddTypeToRunTimeLib("List_If", "ZGEOMREF", 4, 1, factory, ContextValue);
    ScriptDll()->AddTypeToRunTimeLib("ConditionList_If", "ZGEOMREF", 4, 1, factory, ContextValue);

    ScriptDll()->AddEventTranslator("se_projectileHit", stdEvent);
    ScriptDll()->AddEventTranslator("LNKANIMEND", linkEvent);
    ScriptDll()->AddEventTranslator("ObjectVisible", visibleEvent);
    ScriptDll()->AddEventTranslator("ObjectNotVisible", visibleEvent);
    ScriptDll()->AddEventTranslator("CheckInsideEnter", triggerEvent);
    ScriptDll()->AddEventTranslator("CheckInsideLeave", triggerEvent);
    ScriptDll()->AddEventTranslator("PATHERROR", emptyEvent);
    ScriptDll()->AddEventTranslator("PATHFINISHED", emptyEvent);
    ScriptDll()->AddEventTranslator("PATHCANCELED", emptyEvent);
    ScriptDll()->AddEventTranslator("PATHREQUEST", emptyEvent);
    ScriptDll()->AddEventTranslator("SCR_PICKUPITEM", stringEvent);
}

void ZScriptInterfaceDll::PopScene()
{
    ZScriptDialogInterface_t::clean();
}

void ZScriptInterfaceDll::End()
{
#define CLEAN_INTERFACE(Name, Class) Class::clean();
    SCRIPT_TYPES(CLEAN_INTERFACE)
#undef CLEAN_INTERFACE
    if (g_pScriptDll)
        ScriptDll()->UnRegisterNifInterfaceDll(ZScriptDll::EngineNif);
}

bool ZScriptInterfaceDll::CleanupBeforeCloseDown()
{
    return false;
}

void ZScriptInterfaceDll::BindNativeObjectToNDE(void* value, const char* type, const char* name, CSdlDataExchange* exchange)
{
    exchange->setExportSymbol(name, value, type);
}

void ZScriptInterfaceDll::BindNativeObjectRefToNDE(unsigned int ref, const char* type, const char* name, CSdlDataExchange* exchange)
{
    exchange->setExportSymbol(name, reinterpret_cast<void*>(ref), type);
}
