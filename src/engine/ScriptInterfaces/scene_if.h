#ifndef REH2_SCENE_IF_H
#define REH2_SCENE_IF_H

#include "engine/SDL_Shared/opaque_type.h"

class ZScriptSceneInterface_t : public OpaqueType_t
{
public:
    typedef void (ZScriptSceneInterface_t::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZScriptSceneInterface_t(int);
    ZScriptSceneInterface_t(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZScriptSceneInterface_t();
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
    virtual const char* getTypeName() { return "Scene_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void registerCallMethod(CallMethod method);
    void AddSceneInt(OpaqueCallParameters_t&);
    void GetSceneInt(OpaqueCallParameters_t&);
    void GetSceneString(OpaqueCallParameters_t&);
    void GetSceneFloat(OpaqueCallParameters_t&);
    void GetSceneBool(OpaqueCallParameters_t&);
    void SetSceneInt(OpaqueCallParameters_t&);
    void SetSceneString(OpaqueCallParameters_t&);
    void SetSceneFloat(OpaqueCallParameters_t&);
    void SetSceneBool(OpaqueCallParameters_t&);
    void TestAndSetSceneBool(OpaqueCallParameters_t&);
    void PushScene(OpaqueCallParameters_t&);
    void PopScene(OpaqueCallParameters_t&);
    void GetActor(OpaqueCallParameters_t&);
    void GetParentForGeom(OpaqueCallParameters_t&);
    void GetOwnerForGeom(OpaqueCallParameters_t&);
    void GetNameForObject(OpaqueCallParameters_t&);
    void GetNameForParentObject(OpaqueCallParameters_t&);
    void GetFullNameForObject(OpaqueCallParameters_t&);
    void FindGeom(OpaqueCallParameters_t&);
    void FindGeomInGroup(OpaqueCallParameters_t&);
    void DisplayWarning(OpaqueCallParameters_t&);
    void DisplayInfo(OpaqueCallParameters_t&);
    void getDistanceBetweenObjects(OpaqueCallParameters_t&);
    void getDistBetweenObjectAndPos(OpaqueCallParameters_t&);
    void CopyObjectPosDir(OpaqueCallParameters_t&);
    void RotateObjectUsingPivot(OpaqueCallParameters_t&);
    void AddGeomPosDirToGeom(OpaqueCallParameters_t&);
    void GetObjectPos(OpaqueCallParameters_t&);
    void GetObjectRelPos(OpaqueCallParameters_t&);
    void GetLinkPos(OpaqueCallParameters_t&);
    void GetObjectFacing(OpaqueCallParameters_t&);
    void HideObject(OpaqueCallParameters_t&);
    void HideRecursive(OpaqueCallParameters_t&);
    void UnhideObject(OpaqueCallParameters_t&);
    void UnhideRecursive(OpaqueCallParameters_t&);
    void MakeObjectActive(OpaqueCallParameters_t&);
    void MakeObjectInactive(OpaqueCallParameters_t&);
    void GetObjectActive(OpaqueCallParameters_t&);
    void CalcBestRoom(OpaqueCallParameters_t&);
    void Attach(OpaqueCallParameters_t&);
    void MakeDynamic(OpaqueCallParameters_t&);
    void MakeStatic(OpaqueCallParameters_t&);
    void StopSound(OpaqueCallParameters_t&);
    void PlaySoundAtObject(OpaqueCallParameters_t&);
    void CastRefToInt(OpaqueCallParameters_t&);
};

#endif
