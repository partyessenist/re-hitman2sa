#ifndef REH2_LIST_IF_H
#define REH2_LIST_IF_H

#include "engine/SDL_Shared/opaque_type.h"

class ZLIST;

class ZListIf : public OpaqueType_t
{
public:
    typedef void (ZListIf::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZListIf(ZLIST*);
    ZListIf(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZListIf();
    static OpaqueType_t* __fastcall produce(int);
    static void clean();
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual bool getStringValue(istring&) { return false; }
    virtual bool setStringValue(const char*) { return false; }
    virtual const char* getTypeName() { return "List_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    void GetRndLocation(OpaqueCallParameters_t&);
    void GetRndLocationEx(OpaqueCallParameters_t&);
    void GetCount(OpaqueCallParameters_t&);
    void GetRefNr(OpaqueCallParameters_t&);
    void SendCommandList(OpaqueCallParameters_t&);
    void SendCommandList_i(OpaqueCallParameters_t&);

    void SendToList(unsigned short command, void* data);
    ZLIST* list;
};

#endif
