#define REH2_GAME_IMPORT_VIEW
#define WIN32_LEAN_AND_MEAN
#include "engine/system/module_operators.h"
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "engine/audio/synth/_wintel/directsound/eax.h"

const GUID DSPROPSETID_EAX30_ListenerProperties = {
    0xa8fa6882, 0xb476, 0x11d3, { 0xbd, 0xb9, 0x00, 0xc0, 0xf0, 0x2d, 0xdf, 0x87 }
};
const GUID DSPROPSETID_EAX30_BufferProperties = {
    0xa8fa6881, 0xb476, 0x11d3, { 0xbd, 0xb9, 0x00, 0xc0, 0xf0, 0x2d, 0xdf, 0x87 }
};

bool __fastcall ProbeEffects(IKsPropertySet* properties)
{
    bool supported = false;
    if (!properties)
        return false;
    ULONG flags;
    if (SUCCEEDED(properties->QuerySupport(DSPROPSETID_EAX30_ListenerProperties,
                                           EAX_ALLPARAMETERS, &flags))
        && (flags & KSPROPERTY_SUPPORT_GET) && (flags & KSPROPERTY_SUPPORT_SET)
        && SUCCEEDED(properties->QuerySupport(DSPROPSETID_EAX30_BufferProperties,
                                               EAX_ALLPARAMETERS, &flags))
        && (flags & KSPROPERTY_SUPPORT_GET) && (flags & KSPROPERTY_SUPPORT_SET))
    {
        supported = true;
        LONG room = -10000;
        if (FAILED(properties->Set(DSPROPSETID_EAX30_ListenerProperties,
                                    EAX_ROOM, 0, 0, &room, sizeof(room))))
            supported = false;
    }
    return supported;
}

int __fastcall QueryListenerProperties(IKsPropertySet* properties, ULONG property)
{
    ULONG flags = 0;
    if (FAILED(properties->QuerySupport(DSPROPSETID_EAX30_ListenerProperties, property, &flags)))
        return 0;
    return (static_cast<BYTE>(flags) & (KSPROPERTY_SUPPORT_GET | KSPROPERTY_SUPPORT_SET))
        == (KSPROPERTY_SUPPORT_GET | KSPROPERTY_SUPPORT_SET);
}

CSynthPropertySet::CSynthPropertySet()
{
    m_properties = 0;
}

CSynthPropertySet::~CSynthPropertySet()
{
    if (m_properties)
        m_properties->Release();
}

bool CSynthPropertySet::Supported()
{
    if (!m_properties)
        return false;
    ProbeEffects(m_properties);
    return QueryListenerProperties(m_properties, EAX_ALLPARAMETERS) ? true : false;
}

int CSynthPropertySet::Bind(IDirectSoundBuffer* buffer, bool defaults)
{
    if (FAILED(buffer->QueryInterface(IID_IKsPropertySet, reinterpret_cast<void**>(&m_properties))))
        return 0;
    if (defaults)
        SetDefaults();
    return 1;
}

ZEaxListener::ZEaxListener()
{
    m_buffer = 0;
}

ZEaxListener::~ZEaxListener()
{
    if (m_buffer)
        m_buffer->Release();
}

static inline void zeroPan(EAXVECTOR& pan)
{
    pan.x = pan.y = pan.z = 0.f;
}

void ZEaxListener::SetDefaults()
{
    if (m_properties)
    {
        m_current.environmentSize = 7.5f;
        m_current.room = -1000;
        m_current.roomHF = -100;
        m_current.roomLF = 0;
        m_current.decayTime = 1.49f;
        m_current.decayHFRatio = 0.83f;
        m_current.reflections = -2602;
        m_current.reflectionsDelay = 0.007f;
        m_current.reverb = 200;
        m_current.reverbDelay = 0.011f;
        m_current.echoDepth = 0;
        m_current.modulationDepth = 0;
        m_current.airAbsorptionHF = -5;
        m_current.hfReference = 5000;
        m_current.lfReference = 250;
        m_current.roomRolloff = 0;
        m_current.flags = 0x3f;
        m_current.environment = 0;
        m_current.diffusion = 1;
        m_current.decayLFRatio = 1;
        m_current.echoTime = 0.25f;
        m_current.modulationTime = 0.25f;
        zeroPan(m_current.reflectionsPan);
        zeroPan(m_current.reverbPan);
        m_properties->Set(DSPROPSETID_EAX30_ListenerProperties, EAX_ALLPARAMETERS | EAX_DEFERRED,
                          0, 0, &m_current, sizeof(m_current));
    }
}

int ZEaxListener::Init(IDirectSound8* device, IDirectSoundBuffer* buffer, bool defaults)
{
    m_target.environment = 1;
    m_target.flags = 0;
    m_target.airAbsorptionHF = 0;
    m_target.decayHFRatio = 0;
    m_target.decayTime = 1;
    m_target.diffusion = 1;
    m_target.environmentSize = 1;
    m_target.reflectionsDelay = 0;
    m_target.reverbDelay = 0;
    m_target.roomRolloff = 0;
    m_target.reflections = 0;
    m_target.reverb = 0;
    m_target.roomHF = 0;
    m_target.room = 0;

    if (!buffer)
    {
        WAVEFORMATEX wave;
        DSBUFFERDESC desc;
        memset(&wave, 0, sizeof(wave));
        memset(&desc, 0, sizeof(desc));
        wave.wFormatTag = WAVE_FORMAT_PCM;
        wave.nChannels = 1;
        wave.nSamplesPerSec = 44100;
        wave.wBitsPerSample = 16;
        wave.nBlockAlign = 2;
        wave.nAvgBytesPerSec = 88200;

        desc.dwSize = sizeof(desc);
        desc.dwFlags = DSBCAPS_CTRL3D | DSBCAPS_LOCHARDWARE;
        desc.dwBufferBytes = 64;
        desc.lpwfxFormat = &wave;
        if (device->CreateSoundBuffer(&desc, &m_buffer, 0) != DS_OK)
            return 0;
        buffer = m_buffer;
    }

    if (!CSynthPropertySet::Bind(buffer, defaults))
        return 0;
    QueryListenerProperties(m_properties, EAX_ALLPARAMETERS);
    return 1;
}

void ZEaxListener::Set(unsigned int environment)
{
    m_environment = environment;
    SetRoom(environment);
}

void ZEaxListener::Update()
{
    m_current.flags = 0x3f;
    if (m_properties)
    {
        m_properties->Set(DSPROPSETID_EAX30_ListenerProperties, EAX_ALLPARAMETERS,
                          0, 0, &m_current, sizeof(m_current));
    }
}

int ZEaxListener::SetRoom(unsigned int environment)
{
    if (!m_properties)
        return 0;
    return SUCCEEDED(m_properties->Set(DSPROPSETID_EAX30_ListenerProperties, EAX_ENVIRONMENT,
                                        0, 0, &environment, sizeof(environment)));
}

bool ZEaxListener::Apply(float size)
{
    if (!m_properties)
        return false;
    return SUCCEEDED(m_properties->Set(DSPROPSETID_EAX30_ListenerProperties,
                                        EAX_ENVIRONMENTSIZE | EAX_DEFERRED,
                                        0, 0, &size, sizeof(size))) ? true : false;
}

float ZEaxListener::Approach(float target, float value, float step)
{
    if (target == value)
        return target;
    if (target > value)
    {
        if (target - value > step)
            return value + step;
    }
    else if (value - target > step)
        return value - step;
    return target;
}

int ZEaxListener::Approach(int target, int value, int step)
{
    if (target == value)
        return target;
    if (target > value)
    {
        if (target - value > step)
            return value + step;
    }
    else if (value - target > step)
        return value - step;
    return target;
}

ZEaxSource::~ZEaxSource()
{
}

ZEaxSource::ZEaxSource()
{
    memset(&m_environment, 0, sizeof(m_environment));
    m_environment.outsideVolumeHF = 0;
    m_environment.flags = 0;
    m_environment.occlusionLF = 0.25f;
    m_environment.occlusionRoom = 0.5f;
}

void ZEaxSource::SetDefaults()
{
    if (m_properties)
    {
        m_environment.direct = 0;
        m_environment.directHF = 0;
        m_environment.room = 0;
        m_environment.roomHF = 0;
        m_environment.obstruction = 0;
        m_environment.obstructionLF = 0;
        m_environment.occlusion = 0;
        m_environment.occlusionLF = 0.25f;
        m_environment.occlusionRoom = 1.5f;
        m_environment.occlusionDirect = 1.0f;
        m_environment.exclusion = 0;
        m_environment.exclusionLF = 1.0f;
        m_environment.outsideVolumeHF = 0;
        m_environment.doppler = 0;
        m_environment.roomRolloff = 0;
        m_environment.airAbsorption = 1;
        m_environment.flags = 7;
        m_environment.rolloff = 2;
        m_properties->Set(DSPROPSETID_EAX30_BufferProperties, EAX_ALLPARAMETERS | EAX_DEFERRED,
                          0, 0, &m_environment, sizeof(m_environment));
    }
}

void ZEaxSource::Update()
{
    if (m_properties)
    {
        m_environment.flags = 7;
        m_properties->Set(DSPROPSETID_EAX30_BufferProperties, EAX_ALLPARAMETERS | EAX_DEFERRED,
                          0, 0, &m_environment, sizeof(m_environment));
    }
}

// Provisional identifier. These are the EAX environment constants in ID order.
static const char* eaxEnvironmentNames[] = {
    "GENERIC", "PADDEDCELL", "ROOM", "BATHROOM", "LIVINGROOM", "STONEROOM",
    "AUDITORIUM", "CONCERTHALL", "CAVE", "ARENA", "HANGAR", "CARPETEDHALLWAY",
    "HALLWAY", "STONECORRIDOR", "ALLEY", "FOREST", "CITY", "MOUNTAINS", "QUARRY",
    "PLAIN", "PARKINGLOT", "SEWERPIPE", "UNDERWATER", "DRUGGED", "DIZZY", "PSYCHOTIC"
};
