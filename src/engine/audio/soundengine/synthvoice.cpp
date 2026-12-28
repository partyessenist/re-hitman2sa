#define REH2_GAME_IMPORT_VIEW
#include "engine/system/module_operators.h"
#include "engine/audio/soundengine/synthvoice_inline.h"
#include "engine/audio/soundengine/soundcommands.h"
#include "engine/audio/soundengine/synthlistener.h"
#include "engine/audio/soundengine/dieselpower.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/debugbreak.h"
#include "engine/target.h"
#include <string.h>
#include <stddef.h>

extern REH2_GAME_IMPORT void (__fastcall* g_pInt3Handler)();

class CDieselVoiceHandle
{
public:
    virtual void Slot00();
    virtual int GetPlayCursor();
    virtual char* GetData();
    virtual void Slot0C();
    virtual void Slot10();
    virtual void Slot14();
    virtual void Slot18();
    virtual void Slot1C();
    virtual void Slot20();
    virtual void Slot24();
    virtual void Slot28();
    virtual void Play(bool);
    virtual void Stop();
    virtual void SetPlayCursor(unsigned int);
    virtual void SetFrequency(int);
    virtual void SetVolume(float);
    virtual void SetPan(float);
    virtual void Slot44();
    virtual void Slot48();
    virtual void Slot4C();
    virtual void Slot50();
    virtual void Slot54();
    virtual void Slot58();
    virtual void Slot5C();
    virtual void Slot60();
    virtual void Slot64();
    virtual void Flush();
    virtual void Release();
    virtual void Slot70();
    virtual void Slot74();
    virtual void Slot78();
    virtual void Slot7C();
    virtual void Slot80();
    virtual void Slot84();
    virtual void Slot88();
    virtual void Slot8C();
    virtual void Slot90();
    virtual void Slot94();
    virtual void Slot98();
    virtual void Slot9C();
    virtual void SlotA0();
    virtual void SlotA4();
    virtual void SlotA8();
    virtual void SlotAC();
    virtual void SlotB0();
    virtual void SetDistances(float, float, float);
    virtual void SlotB8();
    virtual void SlotBC();
    virtual void SlotC0();
    virtual void SetPosition(float, float, float);
    virtual void SetVelocity(float, float, float);
    virtual void SetOrientation(float, float, float, float, float, float);
    virtual void SlotD0();
    virtual void SetCone(float, float, float);
};

CSynthVoice* CDieselPowerSynth::CreateBuffer()
{
    return new CDieselPowerVoice(this);
}

CSynthVoice* COpenALSynth::CreateBuffer()
{
    return new ZSoundBufferOpenAL(this);
}

CSynthVoice* ZSynthDS::CreateBuffer()
{
    return new _ZSoundBufferDS(this);
}

CDieselPowerVoice::CDieselPowerVoice(CDieselPowerSynth* synth)
    : CWindowsVoice(synth)
{
    m_handle = 0;
}

void CDieselPowerVoice::Free()
{
    if (m_handle)
    {
        m_handle->Stop();
        m_handle->Release();
        m_handle = 0;
    }
    CSynthVoice::Free();
}

CDieselPowerVoice::~CDieselPowerVoice()
{
    if (m_handle)
        m_handle->Release();
}

void CDieselPowerVoice::Clear()
{
    if (m_handle)
    {
        CWindowsVoice::Clear();
        m_handle->Stop();
    }
}

void CDieselPowerVoice::Pause()
{
    if (m_handle)
        m_handle->Stop();
}

CSynthVoice* CDieselPowerVoice::Duplicate()
{
    return 0;
}

int CDieselPowerVoice::GetPlayCursor()
{
    return m_handle->GetPlayCursor();
}

template<class T>
static inline bool GetHalfBufferOffset(T* voice, unsigned int* offset)
{
    unsigned int position = voice->GetPlayCursor();
    unsigned int block = position / (voice->m_size / 2);
    if (block == voice->m_lastBlock)
        return false;
    *offset = voice->m_lastBlock * (voice->m_size / 2);
    voice->m_lastBlock = block;
    return true;
}

bool CDieselPowerVoice::GetStreamOffset(unsigned int* offset)
{
    return GetHalfBufferOffset(this, offset);
}

ZSoundBufferOpenAL::ZSoundBufferOpenAL(COpenALSynth* synth)
    : CWindowsVoice(synth)
{
    m_buffers[0] = 0;
    m_buffers[1] = 0;
    m_source = 0;
}

ZSoundBufferOpenAL::~ZSoundBufferOpenAL()
{
}

CSynthVoice* ZSoundBufferOpenAL::Duplicate()
{
    return 0;
}

int ZSoundBufferOpenAL::GetPlayCursor()
{
    return 0;
}

bool ZSoundBufferOpenAL::GetStreamOffset(unsigned int* offset)
{
    *offset = 0;
    return GetNumStreamSamples() ? true : false;
}

bool _ZSoundBufferDS::GetStreamOffset(unsigned int* offset)
{
    return GetHalfBufferOffset(this, offset);
}

_ZSoundBufferDS::_ZSoundBufferDS(ZSynthDS* synth)
    : CWindowsVoice(synth)
{
    m_buffer = 0;
    m_buffer3D = 0;
    m_effects = 0;
    m_notify = 0;
}

CWindowsVoice::CWindowsVoice(ZSynthWintel* synth)
    : CSynthVoice(synth)
{
    m_streamSize = 0x40000;
}

CWindowsVoice::~CWindowsVoice()
{
}

int CWindowsVoice::GetNumStreamSamples()
{
    return 0;
}

void CWindowsVoice::Clear()
{
    CSynthVoice::Clear();
    m_decoder.Clear();
}

CSynthDecoder::CSynthDecoder()
{
    m_size = ZSoundStream::VorbisBlockBytes;
    m_state = 0;
    m_active = false;
    m_unknown_000d = 0;
    m_unknown_0011 = 0;
}

CSynthDecoder::~CSynthDecoder()
{
}

unsigned int CSynthDecoder::Copy(void* target, unsigned int size)
{
    memcpy(target, m_buffer, size);
    return size;
}

static inline void DecoderError()
{
    if (g_pInt3Handler)
        g_pInt3Handler();
    else
        ZDebugBreak();
}

bool CSynthDecoder::Initialize()
{
    if (m_active)
        return true;
    m_stream->m_loopOffset = 0xb36;
    m_limit = m_size;
    m_state = 0;
    m_unknown_000d = 0;
    m_unknown_0011 = 0;
    m_pageSize = 0;
    m_totalRead = 0;
    Reset();
    ogg_sync_init(&m_sync);
    m_unknown_0019 = 0;
    m_input = ogg_sync_buffer(&m_sync, m_size);
    int read;
    if (m_stream->GetData(m_input, m_stream->m_blockSize, &read, 0) != ZSoundStream::Data)
        DecoderError();
    m_read = read;
    m_totalRead += read;
    ogg_sync_wrote(&m_sync, read);
    if (ogg_sync_pageout(&m_sync, &m_page) != 1)
    {
        if (m_read < m_size)
        {
            DecoderError();
            return false;
        }
        return false;
    }

    m_active = true;
    int pageBytes = m_page.header_len + m_page.body_len;
    m_pageSize += pageBytes;
    ogg_stream_init(&m_packets, ogg_page_serialno(&m_page));
    vorbis_info_init(&m_info);
    vorbis_comment_init(&m_comment);
    if (ogg_stream_pagein(&m_packets, &m_page) < 0)
        DecoderError();
    if (ogg_stream_packetout(&m_packets, &m_packet) != 1)
        DecoderError();
    if (vorbis_synthesis_headerin(&m_info, &m_comment, &m_packet) < 0)
        DecoderError();

    // The Windows build retries the sync state without another read here.
    m_headers = 0;
    while (m_headers < 2)
    {
        while (m_headers < 2)
        {
            int result = ogg_sync_pageout(&m_sync, &m_page);
            pageBytes = m_page.header_len + m_page.body_len;
            m_pageSize += pageBytes;
            if (!result)
                break;
            if (result == 1)
            {
                ogg_stream_pagein(&m_packets, &m_page);
                while (m_headers < 2)
                {
                    result = ogg_stream_packetout(&m_packets, &m_packet);
                    if (!result)
                        break;
                    if (result < 0)
                        DecoderError();
                    vorbis_synthesis_headerin(&m_info, &m_comment, &m_packet);
                    ++m_headers;
                }
            }
        }
    }
    m_limit = m_size / m_info.channels;
    vorbis_synthesis_init(&m_dsp, &m_info);
    vorbis_block_init(&m_dsp, &m_block);
    m_end = false;
    // The first pass primes the decoder. Only a later call reports it ready.
    return false;
}

void CSynthDecoder::Reset()
{
    m_end = false;
    m_unknown_0011 = 0;
    m_state = 0;
    ogg_sync_reset(&m_sync);
}

int CSynthDecoder::Decode(int size, int* bytes)
{
    *bytes = 0;
    int output = 0;
    int flags = 0;
    m_limit = m_size / m_info.channels;

    // Resume either at the next PCM request or partway through the same stereo block.
    switch (m_state)
    {
    case 1:
        m_result = 1;
        goto nextSamples;
    case 3:
        goto copySamples;
    default:
        goto nextPage;
    }
nextSamples:
    while ((m_samples = vorbis_synthesis_pcmout(&m_dsp, &m_pcm)) > 0)
    {
        m_frames = m_samples < m_limit ? m_samples : m_limit;
        m_sample = 0;
    copySamples:
        float* left = m_pcm[0];
        float* right = m_pcm[1];
        for (; m_sample < m_frames; ++m_sample)
        {
            if (*bytes == size)
            {
                m_unknown_0011 = 0;
                m_state = 3;
                flags |= 2;
                return flags;
            }
            int l = left[m_sample] * 32768.0f;
            int r = right[m_sample] * 32768.0f;
            if (l < -32768)
                l = -32768;
            else if (l > 32767)
                l = 32767;
            if (r < -32768)
                r = -32768;
            else if (r > 32767)
                r = 32767;
            m_output[output * 2] = l;
            m_output[output * 2 + 1] = r;
            *bytes += 4;
            ++output;
        }
        m_state = 1;
        vorbis_synthesis_read(&m_dsp, m_frames);
    }
    m_state = 0;

nextPacket:
    m_result = ogg_stream_packetout(&m_packets, &m_packet);
    if (!m_result)
    {
    nextPage:
        m_result = ogg_sync_pageout(&m_sync, &m_page);
        if (!m_result)
        {
            if (m_end)
                Reset();
            m_input = ogg_sync_buffer(&m_sync, m_size);
            int read = 0;
            int status = m_stream->GetData(m_input, m_size, &read, 0);
            if (status == ZSoundStream::LastData)
                m_end = true;
            else if (status == ZSoundStream::Ended || status == ZSoundStream::Waiting)
                return flags;
            else if (read != m_size)
                DecoderError();
            if (!read)
                return flags;
            m_totalRead += read;
            m_read = read;
            ogg_sync_wrote(&m_sync, read);
            if (!read)
                return flags;
            m_result = ogg_sync_pageout(&m_sync, &m_page);
            m_state = 0;
        }
        m_state = 0;
        if (m_result < 0)
            goto nextPage;
        ogg_stream_pagein(&m_packets, &m_page);
        goto nextPacket;
    }
    if (m_result == 1)
    {
        if (vorbis_synthesis(&m_block, &m_packet) == 0)
            vorbis_synthesis_blockin(&m_dsp, &m_block);
        goto nextSamples;
    }
    goto nextPacket;
}

void CSynthDecoder::Clear()
{
    if (m_active)
    {
        ogg_stream_clear(&m_packets);
        vorbis_block_clear(&m_block);
        vorbis_dsp_clear(&m_dsp);
        vorbis_comment_clear(&m_comment);
        vorbis_info_clear(&m_info);
        ogg_sync_clear(&m_sync);
        if (m_unknown_000d)
            delete[] m_unknown_000d;
        m_unknown_000d = 0;
        m_active = false;
    }
}

CSynthVoice::CSynthVoice(CSynth* synth)
{
    m_synth = synth;
    m_playing = false;
    m_active = false;
    m_started = false;
    m_unknown_005d = 0;
    m_ref = 0;
    m_wave = 0;
    m_unknown_0059 = 0;
    m_unknown_0055 = 0;
    m_type = Resident;
    memset(&m_adpcm, 0, sizeof(m_adpcm));
    m_stream = 0;
    m_position = 0;
    m_previous = 0;
    m_blockCount = 1;
    m_mode = Spatial3D;
}

#if defined(REH2_SYNTH_QUEUE_STORES) || defined(REH2_SYNTH_SCALAR)
void CSynthVoice::Clear()
{
#ifdef REH2_SYNTH_QUEUE_STORES
    CSynth* synth = m_synth;
    synth->m_finished[synth->m_finishedCount++] = m_ref;
#else
    ++m_synth->m_finishedCount;
#endif
    m_playing = false;
    m_active = false;
    m_ref = 0;
#ifdef REH2_SYNTH_QUEUE_STORES
    if (m_type == Streamed && m_stream)
    {
        m_stream->m_inUse = false;
        m_stream = 0;
    }
#endif
}
#else
// Windows keeps the two loads and the type comparison, but skips
// both the finished reference store and the stream release.
__declspec(naked) void CSynthVoice::Clear()
{
    enum
    {
        Synth = offsetof(CSynthVoice, m_synth),
        Reference = offsetof(CSynthVoice, m_ref),
        VoiceType = offsetof(CSynthVoice, m_type),
        Playing = offsetof(CSynthVoice, m_playing),
        Active = offsetof(CSynthVoice, m_active),
        Stream = offsetof(CSynthVoice, m_stream),
        FinishedCount = offsetof(CSynth, m_finishedCount),
        InUse = offsetof(ZSoundStream, m_inUse),
        StreamType = CSynthVoice::Streamed
    };
    __asm
    {
        mov eax, [ecx + Synth]
        mov edx, [eax + FinishedCount]
        push esi
        mov esi, [ecx + Reference]
        // The entire seven-byte indexed store at 0x5fa33d is absent.
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        inc dword ptr [eax + FinishedCount]
        mov eax, [ecx + VoiceType]
        xor edx, edx
        cmp eax, StreamType
        mov byte ptr [ecx + Playing], dl
        mov byte ptr [ecx + Active], dl
        mov [ecx + Reference], edx
        pop esi
        jmp short done
        mov eax, [ecx + Stream]
        cmp eax, edx
        je short done
        mov byte ptr [eax + InUse], dl
        mov [ecx + Stream], edx
    done:
        ret
    }
}
#endif

void CSynthVoice::Free()
{
    if (m_type == Streamed && m_stream)
    {
        m_stream->m_inUse = false;
        m_stream = 0;
    }
    m_playing = false;
    m_active = false;
    m_started = false;
    m_unknown_005d = 0;
    m_ref = 0;
    m_wave = 0;
    m_unknown_0059 = 0;
    m_unknown_0055 = 0;
    m_type = Resident;
    memset(&m_adpcm, 0, sizeof(m_adpcm));
    m_stream = 0;
    m_size = 0;
}

bool CSynthVoice::Create(SynthWave* wave, int mode)
{
    Free();
    m_paused = false;
    m_unknown_0020 = false;
    m_wave = wave;
    m_mode = mode;
    if (wave->StreamFlag())
    {
        m_type = Streamed;
        m_blockCount = 1;
        if (wave->Format() == SynthWave::IMA_ADPCM)
        {
            if (wave->blockAlign)
                m_blockSize = ZSoundStream::ADPCMBlockBytes / wave->blockAlign * wave->samplesPerBlock * 4;
            else
                m_blockSize = 0;
        }
        else if (wave->Format() == SynthWave::Vorbis)
            m_blockSize = m_streamSize;
        else
            m_blockSize = ZSoundStream::PCMBlockBytes;
    }
    else
    {
        m_type = Resident;
        m_blockSize = wave->dataSize;
    }
    m_size = m_blockCount * m_blockSize;
    m_pending = true;
    m_started = false;
    m_active = true;
    m_stream = 0;
    memset(&m_adpcm, 0, sizeof(m_adpcm));
    m_position = m_size;

    switch (m_type)
    {
    case Resident:
    case 2:
        break;
    case Streamed:
    {
        m_block = 0;
        m_reserved[0] = false;
        m_reserved[1] = false;
        int blockSize;
        if (m_wave->Format() == SynthWave::IMA_ADPCM)
            blockSize = ZSoundStream::ADPCMBlockBytes;
        else if (m_wave->Format() == SynthWave::Vorbis)
            blockSize = ZSoundStream::VorbisBlockBytes;
        else
            blockSize = ZSoundStream::PCMBlockBytes;
        unsigned int offset = m_wave->fileOffset;
        char* path = m_synth->m_name;
        m_stream = m_synth->m_streams->Open(path, m_wave->fileSize, offset, blockSize);
        if (!m_stream)
        {
            m_active = false;
            m_started = false;
            return false;
        }
        m_stream->m_looping = m_looping;
        m_stream->Read(ZSoundStream::BlockCount);
        break;
    }
    default:
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
    return true;
}

void CSynthVoice::Update()
{
    int position = GetPlayCursor();
    m_previous = m_position;
    m_position = position;
    switch (m_type)
    {
    case Resident:
        if (m_pending)
        {
            Refill();
            m_pending = false;
            m_started = true;
        }
        break;
    case Streamed:
        if (m_stream)
        {
            if (!m_started)
            {
                if (m_stream->Ready())
                {
                    m_previous = 0;
                    m_position = m_size;
                    if (Refill())
                        m_started = true;
                }
            }
            else
                Refill();
        }
        break;
    }
}

int CSynthVoice::NextBlock()
{
    if (m_block == 1)
        return 0;
    return m_block + 1;
}

bool CSynthVoice::ReserveBlock()
{
    if (!m_reserved[m_block])
    {
        m_reserved[m_block] = true;
        return true;
    }
    if (!m_reserved[NextBlock()])
    {
        m_reserved[NextBlock()] = true;
        return true;
    }
    return false;
}

bool CSynthVoice::InCurrentBlock()
{
    if (g_pInt3Handler)
        g_pInt3Handler();
    else
        ZDebugBreak();
    int position = GetPlayCursor();
    return position >= m_blockSize * m_block && position < (m_block + 1) * m_blockSize ? true : false;
}

void CSynthVoice::Slot20()
{
    Slot2C(0);
}

bool CSynthVoice::Slot2C(int)
{
    return m_wave ? true : false;
}

void CSynthVoice::Apply(SStartSoundBase* cmd)
{
    m_chain = cmd->chain;
    m_priority = cmd->priority;
    m_looping = cmd->looping != 0;
    if (m_stream)
        m_stream->m_looping = m_looping;
    m_ref = cmd->ref;
    if (m_stream)
        m_stream->m_looping = m_looping;
    m_levels[0] = cmd->levels[0];
    m_levels[1] = cmd->levels[1];
    m_levels[2] = cmd->levels[2];
    m_levels[3] = cmd->levels[3];
    m_pitch = cmd->pitch;
    if (cmd->paused)
    {
        if (!m_paused)
        {
            m_paused = true;
            Pause();
        }
    }
    else if (m_paused)
    {
        m_paused = false;
        Resume();
    }
}

void CDieselPowerVoice::Resume()
{
    if (m_handle)
    {
        if (!m_looping && m_type != Streamed)
            m_handle->Play(false);
        else
            m_handle->Play(true);
    }
}

void CDieselPowerVoice::UnlockBuffer(void*, unsigned int, void*, unsigned int)
{
}

bool CDieselPowerVoice::LockBuffer(unsigned int offset, unsigned int size,
                                    void** data, unsigned int* bytes,
                                    void**, unsigned int*)
{
    if (!m_handle)
        return false;
    *data = m_handle->GetData() + offset;
    *bytes = size;
    return true;
}

void CWindowsVoice::Apply(SStartSoundBase* cmd)
{
    CSynthVoice::Apply(cmd);
    switch (cmd->type)
    {
    case ZDllSound::Command::Source2D:
        UpdatePan(cmd);
        break;
    case ZDllSound::Command::Source3D:
        Apply3D(cmd);
        break;
    default:
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
    m_volume = cmd->volume;
    ApplyFilters();
    ApplyParameters(cmd);
}

CWindowsSoundModule::DieselPowerDevice g_dieselPowerDevice;

void CDieselPowerVoice::Start()
{
    BeginPlayback();
    if (m_handle)
    {
        m_handle->SetPlayCursor(0);
        m_handle->Play(m_looping);
        if (g_dieselPowerDevice.flush & CWindowsSoundModule::DieselPowerDevice::FlushStart)
            m_handle->Flush();
    }
}

void CDieselPowerVoice::ApplyFilters()
{
    if (m_chain != -1)
        FilterVolume();
}

void CDieselPowerVoice::ApplyParameters(SStartSoundBase* cmd)
{
    if (m_handle)
    {
        m_handle->SetVolume(m_volume * 0.01f);
        int frequency = Frequency(cmd);
        m_handle->SetFrequency(frequency);
        if (g_dieselPowerDevice.flush & CWindowsSoundModule::DieselPowerDevice::FlushParameters)
            m_handle->Flush();
    }
}

void CDieselPowerVoice::UpdatePan(SStartSoundBase* cmd)
{
    StartSound2D* start = static_cast<StartSound2D*>(cmd);
    start->pan *= 0.0001;
    m_handle->SetPan(start->pan);
}

void CDieselPowerVoice::Apply3D(SStartSoundBase* cmd)
{
    CDieselVoiceHandle* handle = m_handle;
    StartSound3D* start = static_cast<StartSound3D*>(cmd);
    float dir[3];
    float pos[3];
    vcpy(dir, start->direction);
    vcpy(pos, start->pos);
    vscalar(pos, 0.01f);
    float minimum = start->minimum * 0.01f;
    float maximum = start->maximum * 0.01f;
    if (maximum > 6000.0f)
        maximum = 6000.0f;
    float outside = (start->coneOutsideVolume + 10000.0f) * 0.0001;
    handle->SetDistances(minimum, maximum, 1);
    handle->SetPosition(pos[0], pos[1], pos[2]);
    handle->SetOrientation(dir[0], dir[1], dir[2], 0, 0, 0);
    handle->SetCone(start->hotSpot, start->fallOff, outside);
    handle->SetVelocity(0, 0, 0);
}

class CDieselListenerHandle
{
public:
    virtual void SetPosition(float, float, float);
    virtual void SetOrientation(float, float, float, float, float, float);
    virtual void Slot08();
    virtual void Slot0C();
    virtual void Slot10();
    virtual void Slot14();
    virtual void Slot18();
    virtual void Slot1C();
    virtual void Slot20();
    virtual void Slot24();
    virtual void Flush();
};

bool CDieselPowerVoice::Create(SynthWave* wave, int mode)
{
    if (m_handle)
        m_handle->Release();
    m_handle = 0;
    m_lastBlock = 0;
    CSynthVoice::Create(wave, mode);
    CDieselPowerSynth* synth = static_cast<CDieselPowerSynth*>(m_synth);
    unsigned int bits = m_wave->bitsPerSample;
    unsigned int rate = m_wave->sampleRate;
    unsigned int channels = m_wave->channels;
    if (bits == 4)
        bits = 16;
    CDieselPowerEngine* engine = synth->m_engine;
    if (m_mode == Spatial3D)
        m_handle = engine->Create3DBuffer(m_size, rate, bits, channels);
    else
        m_handle = engine->CreateBuffer(m_size, rate, bits, channels);
    if (!m_handle)
    {
        DieselStatus();
        DieselMessage();
        return false;
    }
    return true;
}

bool CDieselPowerSynth::OpenDevice()
{
    m_engine = OpenDieselPower(1, 2, 3, 6.0f, GetWindow(), true, 0, 0);
    if (!m_engine)
    {
        DieselStatus();
        DieselMessage();
        return false;
    }
    m_engine->Slot60(1);
    m_engine->Slot64(1);
    m_engine->Slot5C();
    return true;
}

void CDieselPowerSynth::CloseDevice()
{
    if (m_engine)
        CloseDieselPower(m_engine);
    m_engine = 0;
}

void CDieselPowerListener::Update(ListenerCommand* cmd)
{
    CDieselPowerSynth* synth = static_cast<CDieselPowerSynth*>(m_synth);
    float forward[3];
    float up[3];
    float pos[3];
    vcpy(pos, cmd->pos);
    vscalar(pos, 0.01f);
    vcpy(forward, cmd->matrix);
    vcpy(up, cmd->matrix + 3);
    synth->m_engine->GetListener()->SetPosition(pos[0], pos[1], pos[2]);
    synth->m_engine->GetListener()->SetOrientation(forward[0], forward[1], forward[2], up[0], up[1], up[2]);
    if (g_dieselPowerDevice.flush & CWindowsSoundModule::DieselPowerDevice::FlushListener)
        synth->m_engine->GetListener()->Flush();
    if (g_dieselPowerDevice.flush & CWindowsSoundModule::DieselPowerDevice::FlushEngine)
        synth->m_engine->Flush();
}

int CWindowsVoice::Refill()
{
    unsigned int offset = 0;
    unsigned int size;
    if (m_type == Streamed)
    {
        if (m_started)
        {
            if (!GetStreamOffset(&offset))
                return 0;
            size = m_size / 2;
        }
        else
        {
            offset = 0;
            size = m_size;
        }
    }
    else
        size = m_wave->dataSize;
    if (!size)
        return 0;

    char* input = 0;
    int length = 0;
    void* first = 0;
    void* second = 0;
    unsigned int firstSize = 0;
    unsigned int secondSize = 0;
    ZSynthWintel* synth = static_cast<ZSynthWintel*>(m_synth);
    switch (m_type)
    {
    case Resident:
        input = synth->GetWaveBytes(m_wave->fileOffset);
        length = m_wave->dataSize;
        size = length;
        break;
    case Streamed:
        input = m_stream->BlockPointer(m_block);
        length = m_blockSize;
        break;
    }

    int read = 0;
    int result = 1;
    unsigned int format = m_wave->Format();
    if (format == SynthWave::IMA_ADPCM)
    {
        LockBuffer(offset, size, &first, &firstSize, &second, &secondSize);
        if (m_type == Resident)
        {
            int words = (m_wave->blockAlign * m_wave->channels / 4) - 1;
            int samples = m_wave->sampleCount;
            m_adpcm.input = reinterpret_cast<unsigned int*>(input);
            m_adpcm.remaining = m_wave->fileSize;
            DecodeADPCM(&m_adpcm, static_cast<short*>(first), input, false, m_wave->sampleRate,
                        words, samples, m_blockSize >> 1);
        }
        else
        {
            int words = (m_wave->blockAlign * m_wave->channels / 4) - 1;
            int samples = m_wave->sampleCount;
            int count = static_cast<int>(firstSize) >> 1;
            m_adpcm.stream = m_stream;
            read = 0;
            int remaining = DecodeADPCM(&m_adpcm, static_cast<short*>(first), m_adpcm.data,
                            m_looping, m_wave->sampleRate, words, samples, count);
            if (remaining && !secondSize)
                memset(static_cast<short*>(first) + (count - remaining), 0, remaining * 2);
            if (secondSize && !remaining)
            {
                count = static_cast<int>(secondSize) >> 1;
                read = firstSize + secondSize;
                remaining = DecodeADPCM(&m_adpcm, static_cast<short*>(second), m_adpcm.data,
                            m_looping, m_wave->sampleRate, words, samples, count);
            }
            // The release build keeps this byte count even on the ADPCM path.
            read = size - (remaining << 1);
            if (!m_started)
                m_position = 0;
        }
        UnlockBuffer(first, firstSize, second, secondSize);
    }
    else if (format == SynthWave::Vorbis)
    {
        m_decoder.m_stream = m_stream;
        m_decoder.m_output = static_cast<short*>(first);
        m_decoder.m_outputSize = m_wave->dataSize;
        if (m_decoder.Initialize())
        {
            LockBuffer(offset, size, &first, &firstSize, &second, &secondSize);
            if (size)
            {
                m_decoder.m_output = static_cast<short*>(first);
                read = 0;
                m_decoder.Decode(firstSize, &read);
                if (read != firstSize)
                    memset(static_cast<char*>(first) + read, 0, firstSize - read);
                int total = read;
                if (secondSize && read)
                {
                    m_decoder.m_output = static_cast<short*>(second);
                    m_decoder.Decode(secondSize, &read);
                    total += read;
                    if (read != secondSize)
                        memset(static_cast<char*>(second) + read, 0, secondSize - read);
                }
                read = total;
                m_position += read - size;
            }
            UnlockBuffer(first, firstSize, second, secondSize);
        }
        else
            result = 0;
    }
    else if (format == SynthWave::PCM)
    {
        LockBuffer(offset, size, &first, &firstSize, &second, &secondSize);
        if (m_type == Resident)
            memcpy(first, input, length);
        else
        {
            read = 0;
            int status = m_stream->GetData(first, firstSize, &read, 0);
            int total = read;
            if (firstSize != read && status == ZSoundStream::LastData)
                memset(static_cast<char*>(first) + read, 0, firstSize - read);
            if (secondSize)
            {
                read = 0;
                status = m_stream->GetData(second, secondSize, &read, 0);
                if (secondSize != read && status == ZSoundStream::Ended)
                    memset(static_cast<char*>(second) + read, 0, secondSize - read);
                read += total;
            }
            m_position += read - size;
        }
        UnlockBuffer(first, firstSize, second, secondSize);
    }

    return result;
}

// Standard 89-entry IMA ADPCM step-size table.
extern const int g_imaStep[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31,
    34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
    157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544,
    598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707,
    1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
    5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635,
    13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

static inline int ReadADPCMBlock(SynthADPCM* state, const unsigned int*& input)
{
    if (!state->stream)
        return 0;
    int read;
    state->stream->GetData(state->data, state->stream->m_blockSize, &read, 0);
    input = reinterpret_cast<unsigned int*>(state->data);
    state->remaining = read;
    return read;
}

int __fastcall DecodeADPCM(SynthADPCM* state, short* output, const void*,
                           bool loop, int, int words, int size, int count)
{
    int predictor = state->predictor;
    int index = state->index;
    int word = state->word;
    unsigned int bits = state->bits;
    int nibble = state->nibble;
    const unsigned int* input = state->input;
    int samples = state->samples;
    // The even nibble starts each sample pair. The odd nibble writes it.
    int pair;
restart:
    while (count)
    {
        if (!word)
        {
            if (!state->remaining && !ReadADPCMBlock(state, input))
                break;
            word = 1;
            unsigned int header = *input++;
            state->remaining -= 4;
            predictor = static_cast<short>(header);
            index = (header >> 16) & 255;
            *output++ = static_cast<short>(header);
            ++samples;
            --count;
            nibble = 0;
        }
        while (word < words + 1)
        {
            if (samples >= size)
            {
                if (!loop)
                {
                    memset(output, 0, count * 2);
                    goto done;
                }
                samples = 0;
                goto restart;
            }
            while (nibble < 8)
            {
                if (count < 1)
                    goto done;
                if (!nibble)
                {
                    if (!state->remaining && !ReadADPCMBlock(state, input))
                        goto done;
                    bits = *input++;
                    state->remaining -= 4;
                }
                unsigned char code = static_cast<unsigned char>(bits >> ((nibble & ~1) * 4));
                if (nibble & 1)
                    code >>= 4;
                else
                    code &= 15;
                int step = g_imaStep[index];
                int delta = step >> 3;
                if (code & 4)
                    delta += step;
                if (code & 2)
                    delta += step >> 1;
                if (code & 1)
                    delta += step >> 2;
                if (code & 8)
                    delta = -delta;
                int value = predictor + delta;
                if (value > 32767)
                    value = 32767;
                else if (value < -32768)
                    value = -32768;
                if (nibble & 1)
                {
                    if (count == 1)
                    {
                        *output = static_cast<short>(pair);
                        count = 0;
                        ++samples;
                    }
                    else
                    {
                        pair |= static_cast<unsigned int>(value) << 16;
                        output[1] = static_cast<short>(pair >> 16);
                        output[0] = static_cast<short>(pair);
                        output += 2;
                        count -= 2;
                        samples += 2;
                    }
                }
                else
                    pair = value & 0xffff;
                int magnitude = code & 7;
                if (magnitude < 4)
                    --index;
                else
                    index += magnitude * 2 - 6;
                if (index > 88)
                    index = 88;
                else if (index < 0)
                    index = 0;
                predictor = value;
                ++nibble;
            }
            nibble = 0;
            ++word;
        }
        word = 0;
    }
done:
    state->predictor = predictor;
    state->index = index;
    state->word = word;
    state->bits = bits;
    state->nibble = nibble;
    state->input = input;
    state->samples = samples;
    return count;
}
