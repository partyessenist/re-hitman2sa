#ifndef REH2_DIALOG_IF_H
#define REH2_DIALOG_IF_H

#include "engine/SDL_Shared/opaque_type.h"
#include "engine/timetype.h"
#include "engine/ref.h"

class ZGEOM;

#pragma pack(push, 1)
class ZScriptDialogInterface_t : public OpaqueType_t
{
public:
    typedef void (ZScriptDialogInterface_t::*CallMethod)(OpaqueCallParameters_t&);
    ZScriptDialogInterface_t();
    ZScriptDialogInterface_t(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZScriptDialogInterface_t();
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
    virtual const char* getTypeName() { return "Dialog_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void registerCallMethod(CallMethod method);
    void getRegisterInfo();
    void SetSound(OpaqueCallParameters_t&);
    void SetActorA(OpaqueCallParameters_t&);
    void TurnActorA(OpaqueCallParameters_t&);
    void SetActorB(OpaqueCallParameters_t&);
    void TurnActorB(OpaqueCallParameters_t&);
    void SetDlgControl(OpaqueCallParameters_t&);
    void DlgInProgress(OpaqueCallParameters_t&);
    void RequestEnter(OpaqueCallParameters_t&);
    void Enter(OpaqueCallParameters_t&);
    void EnterToggle(OpaqueCallParameters_t&);
    void Leave(OpaqueCallParameters_t&);
    void ToggleCamera(OpaqueCallParameters_t&);
    float DoShowText(const char*, bool, REF, float, float);
    void RemoveText();
    void ShowText(OpaqueCallParameters_t&);
    void ShowText3D(OpaqueCallParameters_t&);
    void OneLiner(OpaqueCallParameters_t&);
    void RemoveText(OpaqueCallParameters_t&);
    void ResourceExists(OpaqueCallParameters_t&);
    void GetResource(OpaqueCallParameters_t&);
    void IsShowingText(OpaqueCallParameters_t&);
    void ShowSoundText(OpaqueCallParameters_t&);
    void DisableMapAndDrag(OpaqueCallParameters_t&);

    bool turnActorA, turnActorB;
    float positionA[3], positionB[3];
    float orientationA[9], orientationB[9];
    unsigned int headTargetA, headTargetB;
    bool inProgress, subtitlesActive, cameraToggled;
    unsigned int control;
    ZGEOM* actorA;
    ZGEOM* actorB;
    float value85, value89;
    unsigned short unknown8D;
    unsigned short choiceCancel, clearSubtitles, writeSubtitle;
    ZGEOM* osd;
    int osdRef;
    unsigned short displayShow;
    ZGEOM* camera;
    unsigned short cameraSetup, cameraStop, cameraSwitch;
    float textDuration;
    TIMETYPE time;
    SREF soundRef;
    float soundA, soundB;
};
#pragma pack(pop)

#endif
