#define REH2_GAME_IMPORT_VIEW
#define WIN32_LEAN_AND_MEAN
#include "engine/system/module_operators.h"
#include <windows.h>
#include <stdio.h>
#include "engine/audio/soundengine/synthvoice_inline.h"
#include "engine/audio/soundengine/synthlistener.h"
#include "engine/audio/soundengine/synthlistener_inline.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

struct ALCdevice;
struct ALCcontext;

CWindowsSoundModule::Device g_openALDevice = { 0, "OpenAL", "OpenAL", 0, false };

typedef int (__cdecl* EAXProc)(const GUID*, unsigned int, unsigned int, void*, unsigned int);

EAXProc g_eaxSetProc = 0;
EAXProc g_eaxGetProc = 0;
EAXProc zEAXSet = 0;
EAXProc zEAXGet = 0;
HMODULE g_openAL = 0;

// Only recovered call sites need typed signatures.
FARPROC zalcGetString;
FARPROC zalcGetIntegerv;
ALCdevice* (__cdecl* zalcOpenDevice)(const char*);
char (__cdecl* zalcCloseDevice)(ALCdevice*);
ALCcontext* (__cdecl* zalcCreateContext)(ALCdevice*, const int*);
char (__cdecl* zalcMakeContextCurrent)(ALCcontext*);
FARPROC zalcProcessContext;
ALCcontext* (__cdecl* zalcGetCurrentContext)();
ALCdevice* (__cdecl* zalcGetContextsDevice)(ALCcontext*);
FARPROC zalcSuspendContext;
void (__cdecl* zalcDestroyContext)(ALCcontext*);
int (__cdecl* zalcGetError)(ALCdevice*);
FARPROC zalcIsExtensionPresent;
FARPROC zalcGetProcAddress;
FARPROC zalcGetEnumValue;
FARPROC zalEnable;
FARPROC zalDisable;
FARPROC zalIsEnabled;
FARPROC zalHint;
FARPROC zalGetBoolean;
FARPROC zalGetInteger;
FARPROC zalGetFloat;
FARPROC zalGetDouble;
FARPROC zalGetBooleanv;
FARPROC zalGetIntegerv;
FARPROC zalGetFloatv;
FARPROC zalGetDoublev;
const char* (__cdecl* zalGetString)(int);
int (__cdecl* zalGetError)();
char (__cdecl* zalIsExtensionPresent)(const char*);
void* (__cdecl* zalGetProcAddress)(const char*);
FARPROC zalGetEnumValue;
FARPROC zalListeneri;
FARPROC zalListenerf;
FARPROC zalListener3f;
void (__cdecl* zalListenerfv)(int, const float*);
FARPROC zalGetListeneri;
FARPROC zalGetListenerf;
FARPROC zalGetListener3f;
FARPROC zalGetListenerfv;
void (__cdecl* zalGenSources)(int, unsigned int*);
void (__cdecl* zalDeleteSources)(int, const unsigned int*);
FARPROC zalIsSource;
void (__cdecl* zalSourcei)(unsigned int, int, int);
void (__cdecl* zalSourcef)(unsigned int, int, float);
FARPROC zalSource3f;
void (__cdecl* zalSourcefv)(unsigned int, int, const float*);
void (__cdecl* zalGetSourcei)(unsigned int, int, int*);
FARPROC zalGetSourcef;
FARPROC zalGetSource3f;
FARPROC zalGetSourcefv;
FARPROC zalSourcePlayv;
FARPROC zalSourcePausev;
FARPROC zalSourceStopv;
FARPROC zalSourceRewindv;
void (__cdecl* zalSourcePlay)(unsigned int);
void (__cdecl* zalSourcePause)(unsigned int);
void (__cdecl* zalSourceStop)(unsigned int);
FARPROC zalSourceRewind;
void (__cdecl* zalGenBuffers)(int, unsigned int*);
void (__cdecl* zalDeleteBuffers)(int, const unsigned int*);
FARPROC zalIsBuffer;
void (__cdecl* zalBufferData)(unsigned int, int, const void*, int, int);
FARPROC zalGetBufferi;
FARPROC zalGetBufferf;
void (__cdecl* zalSourceQueueBuffers)(unsigned int, int, const unsigned int*);
void (__cdecl* zalSourceUnqueueBuffers)(unsigned int, int, unsigned int*);
void (__cdecl* zalDistanceModel)(int);
FARPROC zalDopplerFactor;
FARPROC zalDopplerVelocity;

enum
{
    AL_SOURCE_RELATIVE = 0x0202,
    AL_CONE_INNER_ANGLE = 0x1001,
    AL_CONE_OUTER_ANGLE = 0x1002,
    AL_PITCH = 0x1003,
    AL_POSITION = 0x1004,
    AL_DIRECTION = 0x1005,
    AL_VELOCITY = 0x1006,
    AL_LOOPING = 0x1007,
    AL_GAIN = 0x100a,
    AL_MAX_GAIN = 0x100e,
    AL_ORIENTATION = 0x100f,
    AL_SOURCE_STATE = 0x1010,
    AL_BUFFERS_QUEUED = 0x1015,
    AL_BUFFERS_PROCESSED = 0x1016,
    AL_REFERENCE_DISTANCE = 0x1020,
    AL_MAX_DISTANCE = 0x1023,
    AL_FORMAT_MONO8 = 0x1100,
    AL_FORMAT_STEREO8 = 0x1102,
    AL_INVERSE_DISTANCE_CLAMPED = 0xd002
};

void UnloadOpenAL()
{
    if (g_openAL)
        FreeLibrary(g_openAL);
    g_openAL = 0;
}

template<class T>
static inline void ResolveAL(T& entry, const char* name)
{
    entry = reinterpret_cast<T>(GetProcAddress(g_openAL, name));
}

bool LoadOpenAL()
{
    g_openAL = LoadLibraryA("openal32.dll");
    if (!g_openAL)
        return false;
#define LOAD_AL(name) ResolveAL(z##name, #name)
    LOAD_AL(alcGetString);
    LOAD_AL(alcGetIntegerv);
    LOAD_AL(alcOpenDevice);
    LOAD_AL(alcCloseDevice);
    LOAD_AL(alcCreateContext);
    LOAD_AL(alcMakeContextCurrent);
    LOAD_AL(alcProcessContext);
    LOAD_AL(alcGetCurrentContext);
    LOAD_AL(alcGetContextsDevice);
    LOAD_AL(alcSuspendContext);
    LOAD_AL(alcDestroyContext);
    LOAD_AL(alcGetError);
    LOAD_AL(alcIsExtensionPresent);
    LOAD_AL(alcGetProcAddress);
    LOAD_AL(alcGetEnumValue);
    LOAD_AL(alEnable);
    LOAD_AL(alDisable);
    LOAD_AL(alIsEnabled);
    LOAD_AL(alHint);
    LOAD_AL(alGetBoolean);
    LOAD_AL(alGetInteger);
    LOAD_AL(alGetFloat);
    LOAD_AL(alGetDouble);
    LOAD_AL(alGetBooleanv);
    LOAD_AL(alGetIntegerv);
    LOAD_AL(alGetFloatv);
    LOAD_AL(alGetDoublev);
    LOAD_AL(alGetString);
    LOAD_AL(alGetError);
    LOAD_AL(alIsExtensionPresent);
    LOAD_AL(alGetProcAddress);
    LOAD_AL(alGetEnumValue);
    LOAD_AL(alListeneri);
    LOAD_AL(alListenerf);
    LOAD_AL(alListener3f);
    LOAD_AL(alListenerfv);
    LOAD_AL(alGetListeneri);
    LOAD_AL(alGetListenerf);
    LOAD_AL(alGetListener3f);
    LOAD_AL(alGetListenerfv);
    LOAD_AL(alGenSources);
    LOAD_AL(alDeleteSources);
    LOAD_AL(alIsSource);
    LOAD_AL(alSourcei);
    LOAD_AL(alSourcef);
    LOAD_AL(alSource3f);
    LOAD_AL(alSourcefv);
    LOAD_AL(alGetSourcei);
    LOAD_AL(alGetSourcef);
    LOAD_AL(alGetSource3f);
    LOAD_AL(alGetSourcefv);
    LOAD_AL(alSourcePlayv);
    LOAD_AL(alSourcePausev);
    LOAD_AL(alSourceStopv);
    LOAD_AL(alSourceRewindv);
    LOAD_AL(alSourcePlay);
    LOAD_AL(alSourcePause);
    LOAD_AL(alSourceStop);
    LOAD_AL(alSourceRewind);
    LOAD_AL(alGenBuffers);
    LOAD_AL(alDeleteBuffers);
    LOAD_AL(alIsBuffer);
    LOAD_AL(alBufferData);
    LOAD_AL(alGetBufferi);
    LOAD_AL(alGetBufferf);
    LOAD_AL(alSourceQueueBuffers);
    LOAD_AL(alSourceUnqueueBuffers);
    LOAD_AL(alDistanceModel);
    LOAD_AL(alDopplerFactor);
    LOAD_AL(alDopplerVelocity);
#undef LOAD_AL
    return true;
}

void __fastcall ReportOpenALError(const char* message, int error)
{
    const char* text = zalGetString(error);
    // The Windows code compares the string address with the next error value.
    if (zalGetError() != reinterpret_cast<int>(text))
        zalGetString(error);
}

static int error;

static inline bool CheckOpenAL(const char* message)
{
    error = zalGetError();
    if (error)
    {
        ReportOpenALError(message, error);
        return false;
    }
    return true;
}

bool COpenALSynth::SupportsEAX()
{
    if (zalIsExtensionPresent("EAX3.0") || zalIsExtensionPresent("EAX3.0Emulated")
        || zalIsExtensionPresent("EAX2.0"))
        return true;
    return false;
}

bool COpenALSynth::Probe()
{
    if (!OpenDevice())
        return false;
    g_openALDevice.supportsEAX = SupportsEAX() ? true : false;
    CSynthVoice* voices[128];
    int count = 0;
    while (count < 128)
    {
        SynthWave wave;
        wave.InitTestWave(1);
        CSynthVoice* voice = CreateBuffer();
        if (!voice->Create(&wave, CSynthVoice::Spatial3D))
        {
            delete voice;
            break;
        }
        voices[count++] = voice;
    }
    for (int i = 0; i < count; ++i)
    {
        voices[i]->Free();
        delete voices[i];
    }
    g_openALDevice.maxBuffers = count;
    CloseDevice();
    return true;
}

bool COpenALSynth::OpenDevice()
{
    if (!LoadOpenAL())
        return false;
    ALCdevice* device = zalcOpenDevice(0);
    if (!device)
    {
        printf("Failed to Initialize Open AL\n");
        return false;
    }
    ALCcontext* context = zalcCreateContext(device, 0);
    if (zalcGetError(device))
        return false;
    zalcMakeContextCurrent(context);
    if (zalcGetError(device))
        return false;
    if (SupportsEAX())
    {
        char set[] = "EAXSet";
        char get[] = "EAXGet";
        g_eaxSetProc = reinterpret_cast<EAXProc>(zalGetProcAddress(set));
        g_eaxGetProc = reinterpret_cast<EAXProc>(zalGetProcAddress(get));
        zEAXSet = g_eaxSetProc;
        zEAXGet = g_eaxGetProc;
    }
    zalDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);
    zalGetError();
    return true;
}

void COpenALSynth::CloseDevice()
{
    ALCcontext* context = zalcGetCurrentContext();
    ALCdevice* device = zalcGetContextsDevice(context);
    zalcMakeContextCurrent(0);
    zalcDestroyContext(context);
    zalcCloseDevice(device);
    UnloadOpenAL();
}

static inline void DeleteOpenALBuffer(unsigned int& source, unsigned int& buffer, const char* message)
{
    if (buffer)
    {
        int queued;
        zalGetSourcei(source, AL_BUFFERS_QUEUED, &queued);
        if (queued)
        {
            zalSourceUnqueueBuffers(source, 1, &buffer);
            CheckOpenAL("ZSoundBufferOpenAL::Free():");
        }
        zalDeleteBuffers(1, &buffer);
        CheckOpenAL(message);
    }
}

void ZSoundBufferOpenAL::Free()
{
    if (m_source)
    {
        zalSourceStop(m_source);
        CheckOpenAL("ZSoundBufferOpenAL::Free() - stop : ");
    }
    DeleteOpenALBuffer(m_source, m_buffers[0], "ZSoundBufferOpenAL::Free() - delete buffer 0 : ");
    DeleteOpenALBuffer(m_source, m_buffers[1], "ZSoundBufferOpenAL::Free() - delete buffer 1 : ");
    if (m_source)
    {
        zalDeleteSources(1, &m_source);
        CheckOpenAL("ZSoundBufferOpenAL::Free() - delete source : ");
    }
    m_buffers[0] = 0;
    m_buffers[1] = 0;
    m_source = 0;
    CSynthVoice::Free();
}

bool ZSoundBufferOpenAL::Create(SynthWave* wave, int mode)
{
    CSynthVoice::Create(wave, mode);
    zalGenSources(1, &m_source);
    if (!CheckOpenAL("ZSoundBufferOpenAL::Create - Gen sources"))
        return false;
    zalGenBuffers(2, m_buffers);
    if (!CheckOpenAL("ZSoundBufferOpenAL::Create - Gen buffers"))
        return false;
    m_currentBuffer = m_buffers[0];
    if (m_mode != Spatial3D)
    {
        zalSourcei(m_source, AL_SOURCE_RELATIVE, 1);
        if (!CheckOpenAL("ZSoundBufferOpenAL::Create - set AL_SOURCE_RELATIVE"))
            return false;
    }
    return true;
}

void ZSoundBufferOpenAL::Pause()
{
    if (m_source)
        zalSourcePause(m_source);
}

void ZSoundBufferOpenAL::Resume()
{
    if (m_source)
    {
        zalSourcePlay(m_source);
        CheckOpenAL("ZSoundBufferOpenAL::Resume() : ");
    }
}

void ZSoundBufferOpenAL::Start()
{
    BeginPlayback();
    zalSourceStop(m_source);
    if (m_looping && m_type != Streamed)
        zalSourcei(m_source, AL_LOOPING, 1);
    else
        zalSourcei(m_source, AL_LOOPING, 0);
    CheckOpenAL("ZSoundBufferOpenAL::Start() : ");
    zalSourcePlay(m_source);
    CheckOpenAL("ZSoundBufferOpenAL::Start: zalSourcePlay failed ");
}

void ZSoundBufferOpenAL::Clear()
{
    if (m_source)
        zalSourceStop(m_source);
    CWindowsVoice::Clear();
}

int ZSoundBufferOpenAL::GetNumStreamSamples()
{
    if (m_paused)
        return 0;
    int queued, processed;
    zalGetSourcei(m_source, AL_BUFFERS_QUEUED, &queued);
    zalGetSourcei(m_source, AL_BUFFERS_PROCESSED, &processed);
    if (processed > 0)
    {
        if (processed == 2)
        {
            zalSourceUnqueueBuffers(m_source, 2, m_buffers);
            // The Windows recovery path repeats the unqueue after restarting.
            Start();
            CheckOpenAL("ZSoundBufferOpenAL::GetNumStreamSamples() Unqueue:");
            zalSourceUnqueueBuffers(m_source, 2, m_buffers);
            CheckOpenAL("ZSoundBufferOpenAL::GetNumStreamSamples():");
            zalGetSourcei(m_source, AL_BUFFERS_QUEUED, &queued);
            zalGetSourcei(m_source, AL_BUFFERS_PROCESSED, &processed);
            int state;
            zalGetSourcei(m_source, AL_SOURCE_STATE, &state);
            m_currentBuffer = m_buffers[0];
        }
        else
        {
            zalSourceUnqueueBuffers(m_source, 1, &m_currentBuffer);
            CheckOpenAL("ZSoundBufferOpenAL::GetNumStreamSamples() Unqueue:");
        }
        return m_size / 2;
    }
    return 0;
}

void ZSoundBufferOpenAL::ApplyParameters(SStartSoundBase* cmd)
{
    float gain = m_volume * 0.01f;
    zalSourcef(m_source, AL_MAX_GAIN, gain);
    zalSourcef(m_source, AL_GAIN, gain * 0.5);
    CheckOpenAL("alSourcef 0 AL_GAIN : ");
    zalSourcef(m_source, AL_PITCH, 1 + (float)cmd->pitch / 1200.0f);
}

void ZSoundBufferOpenAL::UpdatePan(SStartSoundBase*)
{
    if (zEAXSet && zEAXGet)
    {
        int value = -10000;
        zEAXSet(&DSPROPSETID_EAX30_BufferProperties, EAX_DEFERRED | EAX_BUFFER_ROOM, m_source, &value, sizeof(value));
        zEAXSet(&DSPROPSETID_EAX30_BufferProperties, EAX_DEFERRED | EAX_BUFFER_ROOMHF, m_source, &value, sizeof(value));
    }
    float pos[3];
    pos[0] = pos[1] = pos[2] = 0;
    zalSourcefv(m_source, AL_POSITION, pos);
}

void ZSoundBufferOpenAL::Apply3D(SStartSoundBase* cmd)
{
    StartSound3D* start = static_cast<StartSound3D*>(cmd);
    float pos[3];
    float dir[3];
    float velocity[3];
    vcpy(pos, start->pos);
    vcpy(dir, start->direction);
    vscalar(pos, 0.01f);
    velocity[0] = 0;
    velocity[1] = 0;
    velocity[2] = 0;
    zalSourcefv(m_source, AL_POSITION, pos);
    zalSourcefv(m_source, AL_DIRECTION, dir);
    zalSourcefv(m_source, AL_VELOCITY, velocity);
    zalSourcef(m_source, AL_CONE_INNER_ANGLE, start->hotSpot);
    zalSourcef(m_source, AL_CONE_OUTER_ANGLE, start->fallOff);
    zalSourcef(m_source, AL_REFERENCE_DISTANCE, start->minimum * 0.01f);
    zalSourcef(m_source, AL_MAX_DISTANCE, start->maximum * 0.01f);
}

void ZSoundBufferOpenAL::ApplyFilters()
{
    if (m_chain != -1 && zEAXSet && zEAXGet && m_mode == Spatial3D)
    {
        // The Windows backend fills only the filter fields before submitting the record.
        BufferEnvironment env;
        FilterEffects(env);
        zEAXSet(&DSPROPSETID_EAX30_BufferProperties, EAX_DEFERRED | EAX_ALLPARAMETERS, m_source, &env, sizeof(env));
    }
}

void ZSoundBufferOpenAL::UnlockBuffer(void* data, unsigned int size, void*, unsigned int)
{
    int format = AL_FORMAT_MONO8;
    if (m_wave->channels == 2)
        format = AL_FORMAT_STEREO8;
    if (m_wave->bitsPerSample == 16 || m_wave->bitsPerSample == 4)
        format |= 1;
    if (size == m_size)
    {
        int half = static_cast<int>(size) >> 1;
        int second = half + (half & 1);
        half &= ~1;
        zalBufferData(m_buffers[0], format, data, half, m_wave->sampleRate);
        CheckOpenAL("ZSoundBufferOpenAL::UnlockBuffer bufferdata failed 1:");
        zalBufferData(m_buffers[1], format, static_cast<char*>(data) + half, second, m_wave->sampleRate);
        CheckOpenAL("ZSoundBufferOpenAL::UnlockBuffer bufferdata failed 2:");
        zalSourceQueueBuffers(m_source, 2, m_buffers);
        CheckOpenAL("ZSoundBufferOpenAL::UnlockBuffer queue failed:");
    }
    else
    {
        zalBufferData(m_currentBuffer, format, data, size, m_wave->sampleRate);
        CheckOpenAL("ZSoundBufferOpenAL::UnlockBuffer : ");
        zalSourceQueueBuffers(m_source, 1, &m_currentBuffer);
        CheckOpenAL("ZSoundBufferOpenAL::UnlockBuffer  queue buffer failed: ");
    }
    delete[] static_cast<char*>(data);
}

bool ZSoundBufferOpenAL::LockBuffer(unsigned int, unsigned int size,
                                    void** data, unsigned int* bytes, void** second, unsigned int* secondBytes)
{
    *data = new char[size];
    *bytes = size;
    *second = 0;
    *secondBytes = 0;
    return true;
}

void COpenALListener::Update(ListenerCommand* cmd)
{
    float orientation[6];
    float pos[3];
    float velocity[3];
    vcpy(orientation, cmd->matrix);
    vcpy(orientation + 3, cmd->matrix + 3);
    vcpy(pos, cmd->pos);
    vscalar(pos, 0.01f);
    vscalar(orientation + 3, -1.0f);
    velocity[0] = 0;
    velocity[1] = 0;
    velocity[2] = 0;
    zalListenerfv(AL_POSITION, pos);
    if (!CheckOpenAL("alListenerfv POSITION : "))
        return;
    zalListenerfv(AL_ORIENTATION, orientation);
    if (!CheckOpenAL("alListenerfv ORIENTATION : "))
        return;
    zalListenerfv(AL_VELOCITY, velocity);
    if (!CheckOpenAL("alListenerfv VELOCITY : "))
        return;

    EAXLISTENERPROPERTIES env;
    SynthChain& chain = m_synth->m_chains[0];
    if (chain.count)
    {
        for (int i = 0; i < chain.count; ++i)
        {
            SynthChain::Filter& filter = chain.filters[i];
            switch (filter.type)
            {
            case SoundFilter::DefaultReverb:
                SET_LISTENER_PRESET_17(env, 1.49f, 0);
                break;
            case SoundFilter::Reverb:
            {
                EnvironmentCommand* environment = static_cast<EnvironmentCommand*>(filter.command);
                if (environment)
                    static_cast<ZSynthWintel*>(m_synth)->ExpandEnvironment(&env, &environment->environment);
                break;
            }
            }
        }
    }

    if (g_eaxSetProc && g_eaxGetProc)
    {
        env.flags = 0x3f;
        zEAXSet(&DSPROPSETID_EAX30_ListenerProperties, EAX_DEFERRED | EAX_ALLPARAMETERS, 0, &env, sizeof(env));
        zEAXSet(&DSPROPSETID_EAX30_ListenerProperties, 0, 0, 0, 0);
    }
}

CSynthVoice* COpenALSynth::DuplicateBuffer(CSynthVoice*)
{
    return 0;
}

int COpenALSynth::SlotB0(unsigned int)
{
    return 0;
}

int COpenALSynth::SlotB8(unsigned int)
{
    return 0;
}
