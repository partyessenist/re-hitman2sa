#ifndef REH2_TRACKLINK_IF_H
#define REH2_TRACKLINK_IF_H

#include "engine/ScriptInterfaces/zgeom_if.h"

struct AnimHeader;

class ZIKLNKOBJ;

class ZLinkIf : public ZGeomIf
{
public:
    typedef void (ZLinkIf::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZLinkIf(ZIKLNKOBJ*);
    ZLinkIf(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZLinkIf();
    static OpaqueType_t* __fastcall produce(int);
    static void clean();
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual const char* getTypeName() { return "Link_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    virtual void PlaySound(OpaqueCallParameters_t&);
    virtual void PlaySpeech(OpaqueCallParameters_t&);
    virtual void SetFootWear(OpaqueCallParameters_t&);
    virtual void LockFacing(OpaqueCallParameters_t&);
    virtual void PlayAnimSegment(OpaqueCallParameters_t&);
    virtual void CanPlayAnim(OpaqueCallParameters_t&);
    virtual void CanPlayAnimSegment(OpaqueCallParameters_t&);
    virtual void PlayAnim(OpaqueCallParameters_t&);
    virtual void PlayAnimLoop(OpaqueCallParameters_t&);
    virtual void StopAllAnims(OpaqueCallParameters_t&);
    virtual void CheckGroundPath(OpaqueCallParameters_t&);
    virtual int PlayAnimSegment(AnimHeader*, unsigned int, float, float, float, float);
    virtual int CanPlayAnimSegment(AnimHeader*, float, float, float, float);
    virtual int CanPlayAnimSegment(AnimHeader*, float, float);
    void StopAllAnimsSound(OpaqueCallParameters_t&);
    void getAnimHandle(OpaqueCallParameters_t&);
    void CanPlayAnimExt(OpaqueCallParameters_t&);
    void CanPlayAnimSegmentExt(OpaqueCallParameters_t&);

    AnimHeader* getAnimHeader(const char* name);
    ZIKLNKOBJ* link;
};

#endif
