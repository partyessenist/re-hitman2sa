#define REH2_GAME_IMPORT_VIEW
#define WIN32_LEAN_AND_MEAN
#include "engine/system/module_operators.h"
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "engine/audio/soundengine/synthvoice_inline.h"
#include "engine/audio/soundengine/soundcommands.h"
#include "engine/audio/soundengine/synthlistener.h"
#include "engine/audio/soundengine/synthlistener_inline.h"

#include "engine/zstdlib/zmath.h"
#include "engine/system/debugbreak.h"
#include "engine/target.h"

extern REH2_GAME_IMPORT void (__fastcall* g_pInt3Handler)();

extern "C" __declspec(dllimport) HRESULT WINAPI EAXDirectSoundCreate8(
    LPCGUID guid, LPDIRECTSOUND8* device, LPUNKNOWN outer);

void __fastcall ReportSoundError(HRESULT result, const char* message);

CWindowsSoundModule::DirectSoundDevice g_directSoundDevice;

BOOL CALLBACK EnumerateSoundDevices(LPGUID, LPCSTR, LPCSTR, LPVOID)
{
    return TRUE;
}

// Duplicate reads this pointer. No assignment has been identified.
IDirectSound8* g_directSoundBufferDevice;

static inline bool Is3DBuffer(int mode)
{
    return mode != CSynthVoice::Panned2D && mode != 2 && mode != 4;
}

static inline HRESULT CopyDirectSoundBuffer(IDirectSound8* const& device, _ZSoundBufferDS* source,
                                            _ZSoundBufferDS* buffer)
{
    buffer->m_wave = source->m_wave;
    buffer->m_mode = source->m_mode;
    return device->DuplicateSoundBuffer(source->m_buffer, &buffer->m_buffer);
}

static inline HRESULT Query3DBuffer(_ZSoundBufferDS* buffer)
{
    return buffer->m_buffer->QueryInterface(IID_IDirectSound3DBuffer,
                                            reinterpret_cast<void**>(&buffer->m_buffer3D));
}

static inline CSynthVoice* FailDuplicate(_ZSoundBufferDS* buffer, HRESULT result, const char* message)
{
    ReportSoundError(result, message);
    delete buffer;
    return 0;
}

bool _ZSoundBufferDS::Create(SynthWave* wave, int mode)
{
    CSynthVoice::Create(wave, mode);
    ZSynthDS* synth = static_cast<ZSynthDS*>(m_synth);
    m_unknown_63b9 = false;
    m_lastBlock = 0;
    m_wave = wave;
    WAVEFORMATEX format;
    memset(&format, 0, sizeof(format));
    format.cbSize = 0;
    format.nBlockAlign = m_wave->channels * 2;
    format.nAvgBytesPerSec = m_wave->sampleRate * format.nBlockAlign;
    format.nChannels = m_wave->channels;
    format.nSamplesPerSec = m_wave->sampleRate;
    format.wBitsPerSample = 16;
    format.wFormatTag = WAVE_FORMAT_PCM;

    bool spatial = false;
    bool hardware = false;
    DSBUFFERDESC desc;
    memset(&desc, 0, sizeof(desc));
    DWORD caps;
    if (synth->m_hardware && m_type != Streamed)
    {
        caps = DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLVOLUME | DSBCAPS_LOCHARDWARE;
        hardware = true;
    }
    else
        caps = DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLVOLUME;
    if (m_mode == Spatial3D)
        caps |= DSBCAPS_CTRL3D | DSBCAPS_MUTE3DATMAXDISTANCE;
    else
        caps |= DSBCAPS_CTRLPAN;

    caps |= DSBCAPS_GETCURRENTPOSITION2;
    desc.dwSize = sizeof(desc);
    desc.dwFlags = caps;
    desc.dwBufferBytes = m_size;
    desc.dwReserved = 0;
    desc.lpwfxFormat = &format;
    HRESULT result = synth->GetDirectSound()->CreateSoundBuffer(&desc, &m_buffer, 0);
    if (result != DS_OK)
    {
        ReportSoundError(result, "create buffer failed");
        return false;
    }
    if (m_mode == Spatial3D)
    {
        spatial = true;
        result = m_buffer->QueryInterface(IID_IDirectSound3DBuffer, reinterpret_cast<void**>(&m_buffer3D));
        if (result != DS_OK)
        {
            m_buffer->Release();
            m_buffer = 0;
            ReportSoundError(result, "Query 3d buffer interface failed");
            return false;
        }
    }
    if (caps & DSBCAPS_CTRLPOSITIONNOTIFY)
    {
        result = m_buffer->QueryInterface(IID_IDirectSoundNotify, reinterpret_cast<void**>(&m_notify));
        if (SUCCEEDED(result))
        {
            DSBPOSITIONNOTIFY events[2];
            events[0].dwOffset = 0;
            events[0].hEventNotify = m_events[0];
            events[1].dwOffset = m_size / 2;
            events[1].hEventNotify = m_events[1];
            m_notify->SetNotificationPositions(2, events);
        }
        else
        {
            ReportSoundError(result, "Query notify failed");
            return false;
        }
    }
    if (synth->GetUseEAX() && spatial && hardware)
    {
        m_effects = new ZEaxSource;
        if (!m_effects->Bind(m_buffer, true))
        {
            delete m_effects;
            m_effects = 0;
        }
        else
            m_effects->Update();
    }
    return true;
}

bool ZSynthDS::Probe()
{
    strcpy(g_directSoundDevice.name, "DirectSound");
    strcpy(g_directSoundDevice.description, "Direct Sound");
    if (!OpenDevice())
        return false;
    m_hardware = true;
    _ZSoundBufferDS* buffers[128];
    int count = 0;
    g_directSoundDevice.hardware = true;
    for (; count != 128; ++count)
    {
        _ZSoundBufferDS* buffer = CreateTestBuffer();
        if (!buffer)
            break;
        buffers[count] = buffer;
    }
    if (!count)
    {
        strcat(g_directSoundDevice.description, " (SW)");
        g_directSoundDevice.hardware = false;
        m_hardware = false;
        for (; count < 64; ++count)
        {
            _ZSoundBufferDS* buffer = CreateTestBuffer();
            if (!buffer)
                break;
            buffers[count] = buffer;
        }
    }
    g_directSoundDevice.maxBuffers = count;
    for (int i = 0; i < count; ++i)
    {
        buffers[i]->Free();
        delete buffers[i];
    }
    g_directSoundDevice.supportsEAX = false;
    if (g_directSoundDevice.hardware && g_directSoundDevice.enableEAX)
    {
        _ZSoundBufferDS* buffer = CreateTestBuffer();
        ZEaxSource* effects = new ZEaxSource;
        if (effects->Bind(buffer->m_buffer, false) && effects->Supported())
            g_directSoundDevice.supportsEAX = true;
        delete effects;
        buffer->Free();
        delete buffer;
    }
    CloseDevice();
    return true;
}

_ZSoundBufferDS* ZSynthDS::CreateTestBuffer()
{
    SynthWave wave;
    wave.InitTestWave(1);
    _ZSoundBufferDS* buffer = static_cast<_ZSoundBufferDS*>(CreateBuffer());
    if (!buffer->Create(&wave, CSynthVoice::Spatial3D))
    {
        delete buffer;
        return 0;
    }
    return buffer;
}

bool ZSynthDS::OpenDevice()
{
    if (DirectSoundEnumerateA(EnumerateSoundDevices, 0) != DS_OK)
        return false;
    HRESULT result = EAXDirectSoundCreate8(0, &m_device, 0);
    if (result != DS_OK)
    {
        ReportSoundError(result, "ZSynthDS::Initialize - Create DS-Object failed");
        return false;
    }
    HWND window = GetWindow();
    result = m_device->SetCooperativeLevel(window, DSSCL_PRIORITY);
    if (result != DS_OK)
    {
        ReportSoundError(result, "Set coop level failed");
        return false;
    }
    DSCAPS caps;
    caps.dwSize = sizeof(caps);
    result = m_device->GetCaps(&caps);
    if (result != DS_OK)
    {
        ReportSoundError(result, "Get caps failed");
        return false;
    }
    return CreatePrimaryBuffer() ? true : false;
}

CSynthVoice* ZSynthDS::DuplicateBuffer(CSynthVoice* source)
{
    _ZSoundBufferDS* buffer = new _ZSoundBufferDS(this);
    HRESULT result = CopyDirectSoundBuffer(m_device, static_cast<_ZSoundBufferDS*>(source), buffer);
    if (result != DS_OK)
    {
        return FailDuplicate(buffer, result, "duplicate buffer failed ");
    }
    buffer->m_buffer->SetVolume(DSBVOLUME_MIN);
    if (Is3DBuffer(source->m_mode))
    {
        result = Query3DBuffer(buffer);
        if (result != DS_OK)
        {
            return FailDuplicate(buffer, result, "ZSoundSourceDS - Duplicate Query 3d buffer interface failed");
        }
        if (GetUseEAX())
        {
            buffer->m_effects = new ZEaxSource;
            buffer->m_effects->Bind(buffer->m_buffer, true);
        }
    }
    return buffer;
}

bool CDirectSoundListener::Initialize()
{
    HRESULT result = m_buffer->QueryInterface(IID_IDirectSound3DListener,
                                              reinterpret_cast<void**>(&m_listener));
    if (result != DS_OK)
    {
        ReportSoundError(result, "Query listener failed");
        return false;
    }
    ZSynthDS* synth = static_cast<ZSynthDS*>(m_synth);
    if (synth->GetUseEAX())
    {
        m_effects = new ZEaxListener;
        m_voice = m_synth->CreateBuffer();
        SynthWave wave;
        wave.InitTestWave(2);
        if (m_voice->Create(&wave, CSynthVoice::Spatial3D)
            && !m_effects->Init(static_cast<ZSynthDS*>(m_synth)->GetDirectSound(),
                                      static_cast<_ZSoundBufferDS*>(m_voice)->m_buffer, true))
        {
            delete m_effects;
            m_effects = 0;
            m_voice->Free();
            delete m_voice;
            m_voice = 0;
        }
    }
    ResetEnvironment(0);
    return true;
}

void CDirectSoundListener::Close()
{
    if (m_voice)
    {
        m_voice->Free();
        delete m_voice;
        m_voice = 0;
    }
    delete m_effects;
    m_effects = 0;
    if (m_listener)
        m_listener->Release();
    m_listener = 0;
}

void CDirectSoundListener::Update(ListenerCommand* cmd)
{
    SynthChain& chain = m_synth->m_chains[0];
    if (chain.count)
    {
        for (int i = 0; i < chain.count; ++i)
        {
            SynthChain::Filter& filter = chain.filters[i];
            switch (filter.type)
            {
            case SoundFilter::MorphReverb:
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
                break;
            case SoundFilter::DefaultReverb:
                if (m_effects)
                {
                    SET_LISTENER_PRESET_17(m_effects->m_current, 0.85f, 1);
                }
                // Fall through.
            case SoundFilter::Reverb:
            {
                EnvironmentCommand* environment = static_cast<EnvironmentCommand*>(filter.command);
                if (m_effects && environment)
                {
                    static_cast<ZSynthWintel*>(m_synth)->ExpandEnvironment(&m_effects->m_current,
                                                                             &environment->environment);
                    if (m_effects->m_current.roomRolloff == 0)
                        m_effects->m_current.roomRolloff = 1;
                }
                break;
            }
            }
        }
        if (m_effects)
            m_effects->Update();
    }

    DS3DLISTENER params;
    D3DVECTOR forward;
    D3DVECTOR up;
    forward.x = cmd->matrix[0];
    forward.y = cmd->matrix[1];
    forward.z = cmd->matrix[2];
    up.x = cmd->matrix[3];
    up.y = cmd->matrix[4];
    up.z = cmd->matrix[5];

    params.dwSize = sizeof(params);
    params.flDistanceFactor = 0.01f;
    params.flDopplerFactor = 1;
    params.flRolloffFactor = 1;
    params.vOrientFront.x = forward.x;
    params.vOrientFront.y = forward.y;
    params.vOrientFront.z = forward.z;
    params.vOrientTop.x = up.x;
    params.vOrientTop.y = up.y;
    params.vOrientTop.z = up.z;
    params.vPosition.x = cmd->pos[0];
    params.vPosition.y = cmd->pos[1];
    params.vPosition.z = cmd->pos[2];
    params.vVelocity.x = cmd->velocity[0];
    params.vVelocity.y = cmd->velocity[1];
    params.vVelocity.z = cmd->velocity[2];
    HRESULT result = m_listener->SetAllParameters(&params, DS3D_DEFERRED);
    if (result != DS_OK)
    {
        ReportSoundError(result, "Listener - Set Parameters failed");
        return;
    }
    result = m_listener->CommitDeferredSettings();
    if (result != DS_OK)
        ReportSoundError(result, "Listener - Commit Deferred Settings failed");
}

void ZSynthDS::CloseDevice()
{
    if (m_primaryBuffer)
    {
        m_primaryBuffer->Stop();
        m_primaryBuffer->Release();
        m_primaryBuffer = 0;
    }
    if (m_device)
        m_device->Release();
    m_device = 0;
}

void ZSynthDS::GetCaps()
{
    DSCAPS caps;
    caps.dwSize = sizeof(caps);
    HRESULT result = m_device->GetCaps(&caps);
    if (result != DS_OK)
        ReportSoundError(result, "Get caps failed");
}

bool ZSynthDS::GetUseEAX()
{
    return m_useEAX;
}

void ZSynthDS::EnableHardware(bool enable)
{
    m_hardware = enable;
}

void ZSynthDS::EnableEAX(bool enable)
{
    m_useEAX = enable;
}

bool ZSynthDS::CreatePrimaryBuffer()
{
    DSBUFFERDESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D | DSBCAPS_CTRLVOLUME;
    desc.dwBufferBytes = 0;
    desc.dwReserved = 0;
    desc.lpwfxFormat = 0;
    HRESULT result = m_device->CreateSoundBuffer(&desc, &m_primaryBuffer, 0);
    if (result != DS_OK)
    {
        ReportSoundError(result, "create primary buffer failed");
        desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
        result = m_device->CreateSoundBuffer(&desc, &m_primaryBuffer, 0);
        if (result != DS_OK)
        {
            ReportSoundError(result, "create primary buffer failed");
            return false;
        }
    }

    WAVEFORMATEX format;
    memset(&format, 0, sizeof(format));
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = 44100;
    format.wBitsPerSample = 16;
    format.nBlockAlign = format.nChannels * format.wBitsPerSample / 8;
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
    format.cbSize = sizeof(format);
    result = m_primaryBuffer->SetFormat(&format);
    if (result != DS_OK)
    {
        ReportSoundError(result, "Set format failed");
        return false;
    }
    result = m_primaryBuffer->Play(0, 0, DSBPLAY_LOOPING);
    if (result != DS_OK)
    {
        ReportSoundError(result, "ZSynthDS::CreatePrimaryBuffer() - play failed");
        return false;
    }
    return true;
}

int ZSynthDS::SlotB4(unsigned int)
{
    return 1;
}

int ZSynthDS::SlotBC(unsigned int)
{
    return 1;
}

static inline void StopBuffer(IDirectSoundBuffer* buffer)
{
    if (buffer)
    {
        HRESULT result = buffer->Stop();
        if (result != DS_OK)
            ReportSoundError(result, "~_ZSoundBufferDS() : Stopbuffer failed");
    }
}

_ZSoundBufferDS::~_ZSoundBufferDS()
{
    StopBuffer(m_buffer);
    if (m_buffer3D)
        m_buffer3D->Release();
    delete m_effects;
    m_buffer3D = 0;
    if (m_buffer)
    {
        m_buffer->Release();
        m_buffer = 0;
    }
}

void _ZSoundBufferDS::Free()
{
    StopBuffer(m_buffer);
    if (m_notify)
        m_notify->Release();
    m_notify = 0;
    if (m_buffer3D)
        m_buffer3D->Release();
    if (m_effects)
    {
        delete m_effects;
        m_effects = 0;
    }
    m_buffer3D = 0;
    if (m_buffer)
    {
        m_buffer->Release();
        m_buffer = 0;
    }
    CSynthVoice::Free();
}

int _ZSoundBufferDS::GetPlayCursor()
{
    DWORD position, write;
    HRESULT result = m_buffer->GetCurrentPosition(&position, &write);
    if (result != DS_OK)
        ReportSoundError(result, "ERROR: _ZSoundBufferDS::GetPlayCursor() - GetCurrentPosition failed");
    return position;
}

bool _ZSoundBufferDS::LockBuffer(unsigned int offset, unsigned int size,
                                void** data, unsigned int* bytes,
                                void** second, unsigned int* secondBytes)
{
    HRESULT result = m_buffer->Lock(offset, size, data, reinterpret_cast<DWORD*>(bytes),
                                    second, reinterpret_cast<DWORD*>(secondBytes), 0);
    if (result != DS_OK)
    {
        ReportSoundError(result, "ERROR: _ZSoundBufferDS::LockBuffer");
        return false;
    }
    return true;
}

void _ZSoundBufferDS::UnlockBuffer(void* data, unsigned int bytes,
                                  void* second, unsigned int secondBytes)
{
    HRESULT result = m_buffer->Unlock(data, bytes, second, secondBytes);
    if (result != DS_OK)
        ReportSoundError(result, "ERROR: _ZSoundBufferDS::LockBuffer");
}

static inline void PlayBuffer(IDirectSoundBuffer* const& buffer, bool loop)
{
    HRESULT result;
    if (loop)
        result = buffer->Play(0, 0, DSBPLAY_LOOPING);
    else
        result = buffer->Play(0, 0, 0);
    if (result != DS_OK)
        ReportSoundError(result, "_ZSoundBufferDS::Start, Play failed");
}

void _ZSoundBufferDS::Start()
{
    BeginPlayback();
    m_buffer->SetCurrentPosition(0);
    PlayBuffer(m_buffer, m_looping);
}

void _ZSoundBufferDS::StartLoop(bool loop)
{
    m_playing = true;
    Slot2C(1);
    m_buffer->SetCurrentPosition(0);
    PlayBuffer(m_buffer, loop);
}

void _ZSoundBufferDS::Clear()
{
    if (m_buffer)
        m_buffer->Stop();
    CWindowsVoice::Clear();
}

void _ZSoundBufferDS::Pause()
{
    if (m_buffer)
        m_buffer->Stop();
}

void _ZSoundBufferDS::Resume()
{
    if (m_buffer)
    {
        if (!m_looping && m_type != Streamed)
            m_buffer->Play(0, 0, 0);
        else
            m_buffer->Play(0, 0, DSBPLAY_LOOPING);
    }
}

void _ZSoundBufferDS::ApplyParameters(SStartSoundBase* cmd)
{
    float level = DSBVOLUME_MIN;
    if (m_volume <= 0.001f)
        m_volume = 0;
    else if (m_volume > 100)
        m_volume = 100;
    if (m_volume != 0)
    {
        float volume = m_volume * 0.01;
        level = SoundLog10(volume) * 2000.0f;
    }
    m_buffer->SetVolume(level);

    int frequency = Frequency(cmd);
    if (frequency > 100000)
        frequency = 100000;
    else if (frequency < DSBFREQUENCY_MIN)
        frequency = DSBFREQUENCY_MIN;
    m_buffer->SetFrequency(frequency);
}

static inline void SetPan(IDirectSoundBuffer* buffer, int pan)
{
    HRESULT result = buffer->SetPan(pan);
    if (FAILED(result))
        ReportSoundError(result, "_ZSoundBufferDS::UpdatePan: ");
}

void _ZSoundBufferDS::UpdatePan(SStartSoundBase* cmd)
{
    int pan = static_cast<StartSound2D*>(cmd)->pan;
    if (pan < 0)
    {
        if (pan < DSBPAN_LEFT)
            pan = DSBPAN_LEFT;
        SetPan(m_buffer, pan);
    }
    else if (pan > 0)
    {
        if (pan > DSBPAN_RIGHT)
            pan = DSBPAN_RIGHT;
        SetPan(m_buffer, pan);
    }
    else
        SetPan(m_buffer, DSBPAN_CENTER);
}

void _ZSoundBufferDS::Apply3D(SStartSoundBase* cmd)
{
    if (!m_buffer3D)
        return;
    StartSound3D* start = static_cast<StartSound3D*>(cmd);
    DS3DBUFFER params;
    D3DVECTOR direction;
    direction.x = start->direction[0];
    direction.y = start->direction[1];
    direction.z = start->direction[2];
    params.dwSize = sizeof(params);
    params.dwInsideConeAngle = start->hotSpot;
    params.dwOutsideConeAngle = start->fallOff;
    params.flMaxDistance = start->maximum;
    params.flMinDistance = start->minimum;
    params.lConeOutsideVolume = start->coneOutsideVolume;
    params.vConeOrientation.x = direction.x;
    params.vConeOrientation.y = direction.y;
    params.vConeOrientation.z = direction.z;
    params.vPosition.x = start->pos[0];
    params.vPosition.y = start->pos[1];
    params.vPosition.z = start->pos[2];
    params.vVelocity.x = start->velocity[0];
    params.vVelocity.y = start->velocity[1];
    params.vVelocity.z = start->velocity[2];
    params.dwMode = DS3DMODE_NORMAL;
    m_buffer3D->SetAllParameters(&params, DS3D_DEFERRED);
}

void _ZSoundBufferDS::ApplyFilters()
{
    if (m_chain == -1)
        return;
    if (m_effects && m_mode == Spatial3D)
    {
        BufferEnvironment& env = m_effects->m_environment;
        FilterEffects(env);
        m_effects->Update();
    }
    else
        FilterVolume();
}

CSynthVoice* _ZSoundBufferDS::Duplicate()
{
    _ZSoundBufferDS* buffer = new _ZSoundBufferDS(static_cast<ZSynthDS*>(m_synth));
    HRESULT result = CopyDirectSoundBuffer(g_directSoundBufferDevice, this, buffer);
    if (result != DS_OK)
    {
        return FailDuplicate(buffer, result, "duplicate buffer failed ");
    }
    buffer->m_buffer->SetVolume(DSBVOLUME_MIN);
    if (Is3DBuffer(m_mode))
    {
        result = Query3DBuffer(buffer);
        if (result != DS_OK)
        {
            return FailDuplicate(buffer, result, "ZSoundSourceDS - Duplicate Query 3d buffer interface failed");
        }
        if (static_cast<ZSynthDS*>(m_synth)->GetUseEAX())
        {
            buffer->m_effects = new ZEaxSource;
            buffer->m_effects->Bind(buffer->m_buffer, true);
        }
    }
    return buffer;
}

IDirectSound8* ZSynthDS::GetDirectSound()
{
    return m_device;
}
