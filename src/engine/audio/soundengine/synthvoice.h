#ifndef REH2_SYNTH_VOICE_H
#define REH2_SYNTH_VOICE_H

#include "engine/audio/soundengine/synth.h"
#include "engine/audio/soundengine/synthstream.h"

// The embedded Ogg and Vorbis records share the decoder's byte packing.
#pragma pack(push, 1)
#include <vorbis/codec.h>
struct SStartSoundBase : ZDllSound::Command
{
    int start;
    int paused;
    int chain;
    unsigned int priority;
    int looping;
    SREF ref;
    unsigned int waveOffset;
    int pitch;
    // SLUS writes four scaled levels. Windows copies the same words
    // into the voice but supplies volume separately at +0x3c.
    unsigned int levels[4];
    unsigned int unknown_0038;
    float volume;
    unsigned char unknown_0040[0x60 - 0x40];
};

struct StartSound2D : SStartSoundBase
{
    int pan;
};

struct StartSound3D : SStartSoundBase
{
    float direction[3];
    unsigned char unknown_006c[0x84 - 0x6c];
    float pos[3];
    float velocity[3];
    float minimum;
    float maximum;
    float hotSpot;
    float fallOff;
    float coneOutsideVolume;
};

// Provisional Windows IMA ADPCM state from the decoder at 0x5fa730.
struct SynthADPCM
{
    int predictor;
    int index;
    int word;
    unsigned int bits;
    int nibble;
    const unsigned int* input;
    int samples;
    int unknown_001c;
    unsigned char data[16384];
    int remaining;
    ZSoundStream* stream;
};

int __fastcall DecodeADPCM(SynthADPCM*, short*, const void*, bool, int, int, int, int);

class CSynthVoice
{
public:
    // Creation mode and sample storage are independent Windows fields.
    enum { Spatial3D = 1, Panned2D = 3 };
    enum { Resident = 1, Streamed = 3 };

    explicit CSynthVoice(CSynth* synth);
    virtual bool GetStreamOffset(unsigned int*) { return true; }
    virtual ~CSynthVoice() {}
    virtual bool Create(SynthWave* wave, int mode);
    virtual void Slot0C() {}
    virtual void Start() {}
    virtual void Slot14(unsigned int) {}
    virtual void StartLoop(bool) {}
    virtual void Apply(SStartSoundBase*);
    virtual void Slot20();
    virtual void Clear();
    virtual CSynthVoice* Duplicate() { return 0; }
    virtual bool Slot2C(int);
    virtual int Refill() { return 3; }
    virtual int GetPlayCursor() { return 0; }
    virtual void Slot38() {}
    virtual void Update();
    virtual void Free();
    virtual bool Slot44() { return true; }
    virtual int NextBlock();
    virtual bool ReserveBlock();
    virtual bool InCurrentBlock();
    virtual void Resume() {}
    virtual void Pause() {}

    bool IsActive(SREF ref) const { return m_ref == ref && m_active; }

    unsigned int m_streamSize;
    CSynth* m_synth;
    int m_blockCount;
    unsigned int m_size;
    int m_position;
    int m_previous;
    int m_unknown_001c;
    bool m_unknown_0020;
    ZSoundStream* m_stream;
    unsigned int m_chain;
    unsigned int m_unknown_0029;
    unsigned int m_priority;
    int m_mode;
    unsigned int m_levels[4];
    int m_pitch;
    SynthWave* m_wave;
    SREF m_ref;
    unsigned int m_unknown_0051;
    unsigned int m_unknown_0055;
    unsigned int m_unknown_0059;
    unsigned int m_unknown_005d;
    int m_type;
    bool m_paused;
    bool m_playing;
    bool m_looping;
    bool m_started;
    bool m_active;
    bool m_pending;
    SynthADPCM m_adpcm;
    bool m_reserved[2];
    int m_blockSize;
    int m_block;
};

class CSynthDecoder
{
public:
    CSynthDecoder();
    virtual unsigned int Copy(void* target, unsigned int size);
    virtual ~CSynthDecoder();
    virtual bool Initialize();
    virtual int Decode(int size, int* bytes);
    virtual void Clear();
    virtual void Reset();

    bool m_end;
    ZSoundStream* m_stream;
    int m_totalRead;
    char* m_unknown_000d;
    int m_unknown_0011;
    int m_state;
    int m_unknown_0019;
    int m_headers;
    int m_result;
    float** m_pcm;
    int m_samples;
    int m_sample;
    int m_unknown_0031;
    int m_frames;
    unsigned char m_unknown_0039[0x2041 - 0x39];
    int m_limit;
    ogg_sync_state m_sync;
    ogg_stream_state m_packets;
    ogg_page m_page;
    ogg_packet m_packet;
    vorbis_info m_info;
    vorbis_comment m_comment;
    vorbis_dsp_state m_dsp;
    vorbis_block m_block;
    char* m_input;
    int m_read;
    int m_pageSize;
    bool m_active;
    int m_size;
    void* m_buffer;
    short* m_output;
    int m_outputSize;
};

struct BufferEnvironment;
class CWindowsVoice : public CSynthVoice
{
public:
    explicit CWindowsVoice(ZSynthWintel* synth);
    virtual ~CWindowsVoice();
    virtual void Apply(SStartSoundBase*);
    virtual void Clear();
    virtual int Refill();
    virtual int GetNumStreamSamples();
    virtual void Apply3D(SStartSoundBase*) = 0;
    virtual void UpdatePan(SStartSoundBase*) = 0;
    virtual void ApplyParameters(SStartSoundBase*) {}
    virtual void ApplyFilters() {}
    virtual void UnlockBuffer(void*, unsigned int, void*, unsigned int) = 0;
    virtual bool LockBuffer(unsigned int, unsigned int, void**, unsigned int*, void**, unsigned int*) = 0;

    void BeginPlayback();
    int Frequency(SStartSoundBase*);
    void FilterVolume();
    void FilterEffects(BufferEnvironment&);

    CSynthDecoder m_decoder;
    float m_volume;
};

class CDieselVoiceHandle;
class CDieselPowerVoice : public CWindowsVoice
{
public:
    explicit CDieselPowerVoice(CDieselPowerSynth* synth);
    virtual ~CDieselPowerVoice();
    virtual bool GetStreamOffset(unsigned int*);
    virtual bool Create(SynthWave*, int);
    virtual void Start();
    virtual void Clear();
    virtual CSynthVoice* Duplicate();
    virtual int GetPlayCursor();
    virtual void Free();
    virtual void Resume();
    virtual void Pause();
    virtual void Apply3D(SStartSoundBase*);
    virtual void UpdatePan(SStartSoundBase*);
    virtual void ApplyParameters(SStartSoundBase*);
    virtual void ApplyFilters();
    virtual void UnlockBuffer(void*, unsigned int, void*, unsigned int);
    virtual bool LockBuffer(unsigned int, unsigned int, void**, unsigned int*, void**, unsigned int*);

    unsigned int m_lastBlock;
    CDieselVoiceHandle* m_handle;
};

class ZSoundBufferOpenAL : public CWindowsVoice
{
public:
    explicit ZSoundBufferOpenAL(COpenALSynth* synth);
    virtual ~ZSoundBufferOpenAL();
    virtual bool GetStreamOffset(unsigned int*);
    virtual bool Create(SynthWave*, int);
    virtual void Start();
    virtual void Clear();
    virtual CSynthVoice* Duplicate();
    virtual int GetPlayCursor();
    virtual void Free();
    virtual void Resume();
    virtual void Pause();
    virtual int GetNumStreamSamples();
    virtual void Apply3D(SStartSoundBase*);
    virtual void UpdatePan(SStartSoundBase*);
    virtual void ApplyParameters(SStartSoundBase*);
    virtual void ApplyFilters();
    virtual void UnlockBuffer(void*, unsigned int, void*, unsigned int);
    virtual bool LockBuffer(unsigned int, unsigned int, void**, unsigned int*, void**, unsigned int*);

    unsigned int m_currentBuffer;
    unsigned int m_source;
    unsigned int m_buffers[2];
};

struct IDirectSoundBuffer;
struct IDirectSound3DBuffer;
struct IDirectSoundNotify;
class ZEaxSource;
class _ZSoundBufferDS : public CWindowsVoice
{
public:
    explicit _ZSoundBufferDS(ZSynthDS* synth);
    virtual ~_ZSoundBufferDS();
    virtual bool GetStreamOffset(unsigned int*);
    virtual bool Create(SynthWave*, int);
    virtual void Start();
    virtual void StartLoop(bool);
    virtual void Clear();
    virtual CSynthVoice* Duplicate();
    virtual int GetPlayCursor();
    virtual void Free();
    virtual void Resume();
    virtual void Pause();
    virtual void Apply3D(SStartSoundBase*);
    virtual void UpdatePan(SStartSoundBase*);
    virtual void ApplyParameters(SStartSoundBase*);
    virtual void ApplyFilters();
    virtual void UnlockBuffer(void*, unsigned int, void*, unsigned int);
    virtual bool LockBuffer(unsigned int, unsigned int, void**, unsigned int*, void**, unsigned int*);

    bool m_unknown_63b9;
    unsigned int m_lastBlock;
    void* m_events[2];
    IDirectSoundNotify* m_notify;
    IDirectSoundBuffer* m_buffer;
    IDirectSound3DBuffer* m_buffer3D;
    ZEaxSource* m_effects;
};
#pragma pack(pop)

#endif
