#ifndef REH2_OPAQUETYPE_STRING_H
#define REH2_OPAQUETYPE_STRING_H

#include "engine/SDL_Shared/opaque_type.h"
#include "engine/SDL_Shared/opaque_factory.h"
#include "engine/system/module_debug.h"

#pragma pack(push, 1)
class OpaqueString_t : public OpaqueType_t
{
public:
    typedef void (OpaqueString_t::*CallMethod)(OpaqueCallParameters_t&);
    OpaqueString_t();
    OpaqueString_t(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~OpaqueString_t();
    virtual void consume(OpaqueType_t* object) { delete object; }
    virtual unsigned int serialSize()
    {
        ModuleDebugBreak();
        return 0;
    }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);
    virtual OpaqueType_t* copy()
    {
        ModuleDebugBreak();
        return 0;
    }
    virtual bool getStringValue(istring& out)
    {
        out = text;
        return true;
    }
    virtual bool setStringValue(const char* value)
    {
        if (strlen(value) > capacity - 1)
        {
            delete[] text;
            capacity = strlen(value) + 1;
            text = new char[capacity];
        }
        strcpy(text, value);
        return true;
    }
    virtual const char* getConstStringValue() { return text; }
    virtual const char* getTypeName() { return "String"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    static OpaqueString_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    static void clean();
    const char* data() const { return text; }

private:
    void buildCMM();
    static void cleanCMM();
    void registerCallMethod(CallMethod);
    void toUpper(OpaqueCallParameters_t&);
    void startsWith(OpaqueCallParameters_t&);
    void endsWith(OpaqueCallParameters_t&);
    void contains(OpaqueCallParameters_t&);
    void constAssign(OpaqueCallParameters_t&);
    void varAssign(OpaqueCallParameters_t&);
    void concatString(OpaqueCallParameters_t&);
    void assignWithTypeCheck(OpaqueCallParameters_t&);
    void compare(OpaqueCallParameters_t&);

    char* text;
    unsigned short capacity;
};
#pragma pack(pop)

DECLARE_OPAQUE_FACTORY(OpaqueStringFactory_t);

// Provisional name for the allocation helper shared with the factory.
inline OpaqueString_t* __fastcall NewString()
{
    return new OpaqueString_t;
}

inline OpaqueType_t* OpaqueStringFactory_t::produceOpaqueObject(const char*, int value)
{
    OpaqueString_t* object = NewString();
    if (object && value)
        object->setStringValue(reinterpret_cast<const char*>(value));
    return object;
}

inline DEFINE_FACTORY_CONSUME(OpaqueStringFactory_t)

#endif
