#ifndef REH2_ITEM_IF_H
#define REH2_ITEM_IF_H

#include "engine/SDL_Shared/opaque_type.h"

class ZItem;
class ZIKLNKOBJ;

class ZScriptItemInterface_t : public OpaqueType_t
{
public:
    typedef void (ZScriptItemInterface_t::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZScriptItemInterface_t(int);
    ZScriptItemInterface_t(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZScriptItemInterface_t();
    static OpaqueType_t* __fastcall produce(int);
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    static void clean();
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual bool getStringValue(istring&) { return false; }
    virtual bool setStringValue(const char*) { return false; }
    virtual const char* getTypeName() { return "Item_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual ZItem* GetValidItem(unsigned int) const;
    virtual ZIKLNKOBJ* GetValidIKLnkObj(unsigned int) const;

    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void registerCallMethod(CallMethod method);
    void CreateItem(OpaqueCallParameters_t&);
    void DestroyItem(OpaqueCallParameters_t&);
    void GetRef(OpaqueCallParameters_t&);
    void GetName(OpaqueCallParameters_t&);
    void CheckSetOwner(OpaqueCallParameters_t&);
    void SetOwner(OpaqueCallParameters_t&);
    void GetOwner(OpaqueCallParameters_t&);
    void SetPosRel(OpaqueCallParameters_t&);
    void AttachRHand(OpaqueCallParameters_t&);
    void DetachRHand(OpaqueCallParameters_t&);
    void AttachLHand(OpaqueCallParameters_t&);
    void AttachItem(OpaqueCallParameters_t&);
    void IsItemAttached(OpaqueCallParameters_t&);
    void TransferItem(OpaqueCallParameters_t&);
    void PickUpItem(OpaqueCallParameters_t&);
    void GetLHandItem(OpaqueCallParameters_t&);
    void GetRHandItem(OpaqueCallParameters_t&);
    void AddSeeAbleItem(OpaqueCallParameters_t&);
    void DelSeeAbleItem(OpaqueCallParameters_t&);
    void EnablePickup(OpaqueCallParameters_t&);
    void PlayItemSound(OpaqueCallParameters_t&);
};

#endif
