#ifndef REH2_ZGEOM_IF_H
#define REH2_ZGEOM_IF_H

#include "engine/SDL_Shared/opaque_type.h"

class ZGEOM;

class ZGeomIf : public OpaqueType_t
{
public:
    typedef void (ZGeomIf::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZGeomIf(ZGEOM*);
    ZGeomIf(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZGeomIf();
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
    virtual const char* getTypeName() { return "Geom_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    void Script_GetPosition(OpaqueCallParameters_t&);
    void Script_SetPosition(OpaqueCallParameters_t&);
    void Script_SetFacing(OpaqueCallParameters_t&);
    void Script_SetFacingPoint(OpaqueCallParameters_t&);
    void Script_FaceObject(OpaqueCallParameters_t&);
    void Script_IsInsideList(OpaqueCallParameters_t&);
    void BoxCheckInside(OpaqueCallParameters_t&);
    void BoxCheckInside2(OpaqueCallParameters_t&);
    void GetDistanceToObject(OpaqueCallParameters_t&);
    void GetDistanceToPos(OpaqueCallParameters_t&);
    void GetAngleToObject(OpaqueCallParameters_t&);
    void GetAngleToPos(OpaqueCallParameters_t&);
    void Script_RotateRelativeYZ(OpaqueCallParameters_t&);
    void Script_RotateRelativeXZ(OpaqueCallParameters_t&);
    void Script_RotateRelativeXY(OpaqueCallParameters_t&);
    void Script_RotateRelativeAxis(OpaqueCallParameters_t&);
    void Script_GetObjectContextRef(OpaqueCallParameters_t&);
    void MakeInactive(OpaqueCallParameters_t&);
    void MakeActive(OpaqueCallParameters_t&);
    void EnableCameraMessages(OpaqueCallParameters_t&);
    void DisableCameraMessages(OpaqueCallParameters_t&);
    void Script_SendCommand(OpaqueCallParameters_t&);
    void Script_SendCommand_i(OpaqueCallParameters_t&);
    void Script_SendCommand_ii(OpaqueCallParameters_t&);
    void Script_SendCommand_if(OpaqueCallParameters_t&);
    void Script_SendCommand_iff(OpaqueCallParameters_t&);
    void Script_SendCommand_f(OpaqueCallParameters_t&);
    void Script_SendCommand_fff(OpaqueCallParameters_t&);
    void Script_SendCommand_sz(OpaqueCallParameters_t&);
    void Script_SendCommand_is(OpaqueCallParameters_t&);
    void Script_SendCommandRecursive_i(OpaqueCallParameters_t&);
    void StopSound(OpaqueCallParameters_t&);
    void Script_SendScriptCommand(OpaqueCallParameters_t&);
    void Script_SendScriptCommand_i(OpaqueCallParameters_t&);
    void Script_SendScriptCommand_sz(OpaqueCallParameters_t&);
    void Script_SendScriptCommand_ii(OpaqueCallParameters_t&);
    void Script_SendScriptCommand_iii(OpaqueCallParameters_t&);
    void Script_SendScriptCommand_iiii(OpaqueCallParameters_t&);
    void Script_SendScriptCommand_iiiii(OpaqueCallParameters_t&);
    void Script_SendScriptCommand_ffff(OpaqueCallParameters_t&);
    void GetAngleBetweenObject(OpaqueCallParameters_t&);

    // Inferred helpers for the rotation and facing callbacks.
    void SetFacing(const float* direction, const float* position);
    void ApplyRotation(float* matrix, const float* position, const float* rotation);
    void RotateRelative(OpaqueCallParameters_t& args, int row);

    ZGEOM* geometry;
    unsigned int unknown_10;
};

#endif
