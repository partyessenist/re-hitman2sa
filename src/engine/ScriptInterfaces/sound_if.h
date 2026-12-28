#ifndef REH2_SOUND_IF_H
#define REH2_SOUND_IF_H

#include "engine/SDL_Shared/opaque_type.h"

class ZScriptSoundInterface_t : public OpaqueType_t
{
public:
    typedef void (ZScriptSoundInterface_t::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZScriptSoundInterface_t(int);
    ZScriptSoundInterface_t(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZScriptSoundInterface_t();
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
    virtual const char* getTypeName() { return "Sound_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void registerCallMethod(CallMethod method);
    void FindWave(OpaqueCallParameters_t&);
    void FindInSoundSet(OpaqueCallParameters_t&);
    void Play2DSound(OpaqueCallParameters_t&);
    void Play3DSound(OpaqueCallParameters_t&);
    void Play3DSound2(OpaqueCallParameters_t&);
    void StopSound(OpaqueCallParameters_t&);
    void CastToInt(OpaqueCallParameters_t&);
    void GetDuration(OpaqueCallParameters_t&);
    void IsPlaying(OpaqueCallParameters_t&);
    void IsWave(OpaqueCallParameters_t&);
    void SetVolume(OpaqueCallParameters_t&);
    void SetMinDist(OpaqueCallParameters_t&);
    void SetGroupMusic(OpaqueCallParameters_t&);
    void SetLoop(OpaqueCallParameters_t&);
    void SetPitch(OpaqueCallParameters_t&);
    void SetNotifyTarget(OpaqueCallParameters_t&);
};

#endif
