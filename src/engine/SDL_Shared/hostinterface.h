#ifndef REH2_HOSTINTERFACE_H
#define REH2_HOSTINTERFACE_H

struct Process_t;
class ScriptEventFactory_t;
class OpaqueFactory_t;
class OpaqueType_t;
class OpaqueUserType_t;
class ScriptEvent_t;
class SerialInfo_t;
class OpaqueObjectSerialBuffer_t;

class ScriptHostInterface_t
{
public:
    static ScriptHostInterface_t* __fastcall getHostInterface();
    ScriptHostInterface_t();
    virtual ~ScriptHostInterface_t();
    virtual float getCurrentTime() = 0;
    virtual char* loadFile(const char* name, int& size) = 0;
    virtual void __cdecl printf(const char* format, ...) = 0;
    virtual int __cdecl vsprintf(char* buffer, const char* format, char* args) = 0;
    virtual int __cdecl sprintf(char* buffer, const char* format, ...) = 0;
    virtual int stricmpwild(const char* value, const char* pattern) = 0;
    virtual const char* getNameForHostObject(unsigned int ref) = 0;
    virtual void notifyRecycleProcess(Process_t* process) = 0;
    virtual void* allocCheck(unsigned int size, const char* name) = 0;
    virtual void freeCheck(void* pointer) = 0;
    virtual void* alloc(unsigned int size) = 0;
    virtual void free(void* pointer) = 0;
    virtual OpaqueType_t* produceOpaque(OpaqueFactory_t* factory, const char* name, int value) = 0;
    virtual void consumeOpaque(OpaqueType_t* object) = 0;
    virtual OpaqueUserType_t* produceOpaqueUserTypeFromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer) = 0;
    virtual ScriptEvent_t* produceScriptEventFromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer) = 0;
    virtual ScriptEvent_t* produceScriptEvent(ScriptEventFactory_t* factory, const char* name, int value) = 0;
    virtual void consumeScriptEvent(ScriptEvent_t* event) = 0;

private:
    static ScriptHostInterface_t* hostIf;
};

#endif
