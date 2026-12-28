#include "engine/ScriptInterfaces/script_factory.h"
#include "sound_if.h"
#include "engine/ScriptInterfaces/script_stack.h"
#include "engine/audio/audio.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zbasegeom.h"

DEFINE_CALL_TABLE(ZScriptSoundInterface_t, 50)

ZScriptSoundInterface_t::ZScriptSoundInterface_t(int) {}

ZScriptSoundInterface_t::~ZScriptSoundInterface_t() {}

ZScriptSoundInterface_t::ZScriptSoundInterface_t(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
    : OpaqueType_t(serial, buffer)
{
    fromSerial(serial, buffer);
}

DEFINE_SCRIPT_SERIALIZATION(ZScriptSoundInterface_t)

void ZScriptSoundInterface_t::collectOpaqueInfo(OpaqueObjectSerialBuffer_t&) {}

DEFINE_GLOBAL_FACTORY(ZScriptSoundInterface_t, pGlobalSoundIf)

OpaqueType_t* __fastcall ZScriptSoundInterface_t::produce(int arg)
{
    if (!pGlobalSoundIf)
    {
        pGlobalSoundIf = new ZScriptSoundInterface_t(arg);
        pGlobalSoundIf->buildCMM();
        return pGlobalSoundIf;
    }
    return pGlobalSoundIf->referenceCopy();
}

void ZScriptSoundInterface_t::consume(OpaqueType_t*)
{
    pGlobalSoundIf->cleanCMM();
    delete pGlobalSoundIf;
    pGlobalSoundIf = 0;
}

void ZScriptSoundInterface_t::clean() { pGlobalSoundIf = 0; }

DEFINE_SINGLETON_METHODS(ZScriptSoundInterface_t)

void ZScriptSoundInterface_t::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(FindWave, "FindWave", "Int a", "String a");
    REGISTER_SCRIPT_CALL(FindInSoundSet, "FindInSoundSet",
        "SoundSetRef result", "SoundSetRef soundSet, String sSetName");
    REGISTER_SCRIPT_CALL(Play2DSound, "Play2DSound", "SoundRef result", "Int a");
    REGISTER_SCRIPT_CALL(Play3DSound, "Play3DSound", "SoundRef result", "SoundRef sound, SceneRef ref");
    REGISTER_SCRIPT_CALL(Play3DSound2, "Play3DSound2",
        "SoundRef result", "Int rSoundObj, SceneRef ref, Int lPitch, Float fDelay");
    REGISTER_SCRIPT_CALL(StopSound, "StopSound", "", "SoundRef sound");
    REGISTER_SCRIPT_CALL(CastToInt, "CastToIdx", "Int a", "SoundSetRef soundSet");
    REGISTER_SCRIPT_CALL(CastToInt, "CastToRef", "SoundSetRef result", "Int a");
    REGISTER_SCRIPT_CALL(CastToInt, "CastToIdx2", "Int result", "SoundRef sound");
    REGISTER_SCRIPT_CALL(CastToInt, "CastToRef2", "SoundRef result", "Int index");
    REGISTER_SCRIPT_CALL(GetDuration, "GetDuration", "Float result", "Int wave");  // Inferred script name.
    REGISTER_SCRIPT_CALL(IsPlaying, "IsPlaying", "Int result", "SoundRef sound");
    REGISTER_SCRIPT_CALL(IsWave, "IsWave", "Int result", "SoundRef sound");  // Inferred script name.
    REGISTER_SCRIPT_CALL(SetVolume, "SetVolume", "", "SoundRef sound, Int a");
    REGISTER_SCRIPT_CALL(SetMinDist, "SetMinDist", "", "SoundRef sound, Float a");
    REGISTER_SCRIPT_CALL(SetGroupMusic, "SetGroupMusic", "", "SoundRef sound");
    REGISTER_SCRIPT_CALL(SetLoop, "SetLoop", "", "SoundRef sound, Int a");
    REGISTER_SCRIPT_CALL(SetPitch, "SetPitch", "", "SoundRef sound, Int a");
    REGISTER_SCRIPT_CALL(SetNotifyTarget, "SetNotifyTarget", "", "SoundRef sound, SceneRef target");
}

DEFINE_SCRIPT_DISPATCH(ZScriptSoundInterface_t)

static inline ZSoundObject* SoundObject(OpaqueCallParameters_t& args)
{
    return REH2_RESOLVE_SOUND((*args.input)[0].value);
}

static __forceinline void PlayAtObject(OpaqueCallParameters_t& args, bool extended)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    if (geom && (*args.input)[0].value)
    {
        float matrix[9], position[3];
        geom->m_pBaseGeom->GetMatPos(matrix, position);
        unsigned int ref = static_cast<ZGROUP*>(geom->Parent())->AddSound3d(matrix, position,
            (*args.input)[0].value, 0, 0, 0);
        if (extended)
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            if (sound)
            {
                sound->SetPitch((*args.input)[2].value);
                sound->m_delay = (*args.input)[3].number * 0.001f;
            }
        }
        (*args.output)[0].setInt(ref);
    }
    else
        (*args.output)[0] = 0;
}

void ZScriptSoundInterface_t::CastToInt(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (*args.input)[0].value;
}

void ZScriptSoundInterface_t::FindWave(OpaqueCallParameters_t& args)
{
    if (g_pSysInterface->m_sound)
    {
        int wave = g_pSysInterface->m_sound->FindWave((*args.input)[0].getConstStringValue());
        (*args.output)[0].setInt(wave);
    }
    else
        (*args.output)[0] = 0;
}

void ZScriptSoundInterface_t::FindInSoundSet(OpaqueCallParameters_t& args)
{
    if (!g_pSysInterface->m_sound)
    {
        (*args.output)[0] = 0;
        return;
    }
    int wave = g_pSysInterface->m_sound->FindInSoundSet((*args.input)[0].value,
        (*args.input)[1].getConstStringValue());
    (*args.output)[0].setInt(wave);
}

void ZScriptSoundInterface_t::Play2DSound(OpaqueCallParameters_t& args)
{
    unsigned int ref = g_pSysInterface->m_engine->m_pRoot->AddSound2d((*args.input)[0].value);
    REH2_RESOLVE_SOUND(ref);
    (*args.output)[0].setInt(ref);
}

void ZScriptSoundInterface_t::Play3DSound(OpaqueCallParameters_t& args)
{
    PlayAtObject(args, false);
}

void ZScriptSoundInterface_t::Play3DSound2(OpaqueCallParameters_t& args)
{
    PlayAtObject(args, true);
}

void ZScriptSoundInterface_t::StopSound(OpaqueCallParameters_t& args)
{
    delete SoundObject(args);
}

void ZScriptSoundInterface_t::GetDuration(OpaqueCallParameters_t& args)
{
    float duration = 0.0f;
    if (g_pSysInterface->m_sound)
        duration = g_pSysInterface->m_sound->GetWaveDuration((*args.input)[0].value);
    (*args.output)[0] = duration;
}

void ZScriptSoundInterface_t::IsPlaying(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    (*args.output)[0] = 0;
    if (g_pSysInterface->m_sound && ref)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound && sound->m_duration > 0.0f)
            (*args.output)[0] = 1;
    }
}

void ZScriptSoundInterface_t::IsWave(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    if (g_pSysInterface->m_sound)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
        {
            int wave = sound->m_wave;
            (*args.output)[0] = g_pSysInterface->m_sound->IsWave(wave);
            return;
        }
    }
    (*args.output)[0] = 0;
}

void ZScriptSoundInterface_t::SetVolume(OpaqueCallParameters_t& args)
{
    ZSoundObject* sound = SoundObject(args);
    if (sound)
        sound->m_volume = (float)(*args.input)[1].value;
}

void ZScriptSoundInterface_t::SetMinDist(OpaqueCallParameters_t& args)
{
    ZSoundObject* sound = SoundObject(args);
    if (sound)
        sound->SetMinDistance((*args.input)[1].number);
}

void ZScriptSoundInterface_t::SetGroupMusic(OpaqueCallParameters_t& args)
{
    ZSoundObject* sound = SoundObject(args);
    if (sound)
        sound->m_group = SoundGroup::Music;
}

void ZScriptSoundInterface_t::SetLoop(OpaqueCallParameters_t& args)
{
    ZSoundObject* sound = SoundObject(args);
    if (sound)
        sound->SetLooping((*args.input)[1].value != 0);
}

void ZScriptSoundInterface_t::SetPitch(OpaqueCallParameters_t& args)
{
    ZSoundObject* sound = SoundObject(args);
    if (sound)
        sound->SetPitch((*args.input)[1].value);
}

void ZScriptSoundInterface_t::SetNotifyTarget(OpaqueCallParameters_t& args)
{
    ZSoundObject* sound = SoundObject(args);
    if (sound)
        sound->AddNotifyTarget((*args.input)[1].value);
}
