#ifndef REH2_CONDITIONLIST_IF_H
#define REH2_CONDITIONLIST_IF_H

#include "engine/SDL_Shared/opaque_type.h"

class ZConditionList;

class ZConditionListIf : public OpaqueType_t
{
public:
    typedef void (ZConditionListIf::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZConditionListIf(ZConditionList*);
    ZConditionListIf(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZConditionListIf();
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
    virtual const char* getTypeName() { return "ConditionList_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    void ListCalcBestMove(OpaqueCallParameters_t&);
    void EnableCornerScan(OpaqueCallParameters_t&);
    void GetSeqLocation(OpaqueCallParameters_t&);
    void GetSeqLocationRev(OpaqueCallParameters_t&);
    void GetRndLocation(OpaqueCallParameters_t&);
    void GetTrailOnLocation(OpaqueCallParameters_t&);
    void GetMaxDistLocation(OpaqueCallParameters_t&);
    void FreeSafePoint(OpaqueCallParameters_t&);
    void BlockSafePoint(OpaqueCallParameters_t&);
    void GetBestSafePoint(OpaqueCallParameters_t&);
    void GetBestHelpPoint(OpaqueCallParameters_t&);
    void GetNamedLocation(OpaqueCallParameters_t&);
    void GetBestNamedLocation(OpaqueCallParameters_t&);
    void GetNearestAttackCorner(OpaqueCallParameters_t&);
    void GetAttackCorner(OpaqueCallParameters_t&);
    void GetCount(OpaqueCallParameters_t&);
    void GetRefNr(OpaqueCallParameters_t&);
    void SendScriptCommandList(OpaqueCallParameters_t&);

    ZConditionList* conditions;
};

#endif
