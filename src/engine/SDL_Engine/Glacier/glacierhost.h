#ifndef REH2_GLACIERHOST_H
#define REH2_GLACIERHOST_H

#include "engine/SDL_Shared/hostinterface.h"
#include "engine/SDL_Shared/dynamicarray.h"
#include "../hostdeif.h"

#pragma pack(push, 1)
class CHostInterface : public ScriptHostInterface_t
{
public:
    CHostInterface();
    virtual ~CHostInterface();
    virtual float getCurrentTime();
    virtual char* loadFile(const char* name, int& size);
    virtual void __cdecl printf(const char* format, ...);
    virtual int __cdecl vsprintf(char* buffer, const char* format, char* args);
    virtual int __cdecl sprintf(char* buffer, const char* format, ...);
    virtual int stricmpwild(const char* value, const char* pattern);
    virtual const char* getNameForHostObject(unsigned int ref);
    virtual void notifyRecycleProcess(Process_t* process);
    virtual void* allocCheck(unsigned int size, const char* name);
    virtual void freeCheck(void* pointer);
    virtual void* alloc(unsigned int size);
    virtual void free(void* pointer);
    virtual OpaqueType_t* produceOpaque(OpaqueFactory_t* factory, const char* name, int value);
    virtual void consumeOpaque(OpaqueType_t* object);
    virtual OpaqueUserType_t* produceOpaqueUserTypeFromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer);
    virtual ScriptEvent_t* produceScriptEventFromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer);
    virtual ScriptEvent_t* produceScriptEvent(ScriptEventFactory_t* factory, const char* name, int value);
    virtual void consumeScriptEvent(ScriptEvent_t* event);
    void forceNormalStdio(bool enabled);

private:
    struct AllocInfo
    {
        ~AllocInfo() { delete[] name; }
        char* name;
        int size;
        char* data;
    };

    DynamicStack_t<AllocInfo*> allocations;
    // The host and PPO constructors both store the stack address and
    // a zero index here. No subsequent use proves the host iterator type.
    DynamicStackIterator_t<AllocInfo*> view;

public:
    bool normalStdio;
};
#pragma pack(pop)

class CSdlDataExchangeTypeMap;
class CSdlDataExchange : public SdlHostDataExchange_t
{
public:
    CSdlDataExchange() : symbols(20) {}
    virtual int getExportSymbolInt(const char*);
    virtual float getExportSymbolFloat(const char*);
    virtual char* getExportSymbolCharPtr(const char*);
    virtual void* getExportSymbolNifHandle(const istring&, const istring&);
    virtual void* getExportSymbolOpaqueNif(const char*, const istring&, OpaqueFactory_t*);
    virtual ZGEOM* getExportSymbolRef(const char*);
    virtual void setExportSymbol(const char*, int);
    virtual void setExportSymbol(const char*, float);
    virtual void setExportSymbol(const char*, const char*);
    virtual void setExportSymbol(const char*, void*, const char*);
    virtual ~CSdlDataExchange();

private:
    DynamicStack_t<CSdlDataExchangeTypeMap*> symbols;
};

#endif
