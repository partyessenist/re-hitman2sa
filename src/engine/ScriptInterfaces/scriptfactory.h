#ifndef REH2_SCRIPTFACTORY_H
#define REH2_SCRIPTFACTORY_H

#include "engine/zstdlib/dllbase.h"
#include "std_event_translator.h"

class OpaqueFactory_t;
class CSdlDataExchange;

#pragma pack(push, 1)
class ZScriptInterfaceDll : public ZDllBase
{
public:
    ZScriptInterfaceDll();
    virtual ~ZScriptInterfaceDll();
    virtual void Init();
    virtual void End();
    virtual bool CleanupBeforeCloseDown();
    virtual void PopScene();
    virtual void BindNativeObjectToNDE(void*, const char*, const char*, CSdlDataExchange*);
    virtual void BindNativeObjectRefToNDE(unsigned int, const char*, const char*, CSdlDataExchange*);

private:
    OpaqueFactory_t* factory;
    StdEventTranslator_t* stdEvent;
    EmptyEventTranslator_t* emptyEvent;
    LinkEventTranslator_t* linkEvent;
    SoundEventTranslator_t* soundEvent;
    VisibleEventTranslator_t* visibleEvent;
    TriggerEventTranslator_t* triggerEvent;
    StringEventTranslator_t* stringEvent;
};
#pragma pack(pop)

#endif
