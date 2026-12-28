#ifndef REH2_SYNTH_EFFECTS_H
#define REH2_SYNTH_EFFECTS_H

#include "engine/audio/soundengine/environment.h"

enum
{
    EAX_DEFERRED = 0x80000000,
    EAX_ALLPARAMETERS = 1,
    EAX_ENVIRONMENT = 2,
    EAX_ENVIRONMENTSIZE = 3,
    EAX_ROOM = 5,
    EAX_BUFFER_ROOM = 7,
    EAX_BUFFER_ROOMHF = 8
};

struct IDirectSound8;
struct IDirectSoundBuffer;
struct IKsPropertySet;
struct _GUID;

extern const _GUID DSPROPSETID_EAX30_ListenerProperties;
extern const _GUID DSPROPSETID_EAX30_BufferProperties;

// Earlier Windows diagnostics identify ZEaxListener and ZEaxSource.
// The property set base name and the retail header path are provisional.
class CSynthPropertySet
{
public:
    CSynthPropertySet();
    virtual ~CSynthPropertySet();
    virtual int Bind(IDirectSoundBuffer*, bool);
    virtual void Update() {}
    virtual bool Supported();
    virtual void SetDefaults() = 0;

    IKsPropertySet* m_properties;
};

class ZEaxListener : public CSynthPropertySet
{
public:
    ZEaxListener();
    virtual ~ZEaxListener();
    virtual void Update();
    virtual void SetDefaults();
    virtual int Init(IDirectSound8*, IDirectSoundBuffer*, bool);
    virtual int SetRoom(unsigned int);
    virtual bool Apply(float);
    virtual void Set(unsigned int);
    virtual float Approach(float, float, float);
    virtual int Approach(int, int, int);

    IDirectSoundBuffer* m_buffer;
    unsigned int m_environment;
    EAXLISTENERPROPERTIES m_current;
    // The second record is partially initialized. Its role remains uncertain.
    EAXLISTENERPROPERTIES m_target;
    unsigned int m_unknown_00f0;
};

struct BufferEnvironment
{
    int direct;
    int directHF;
    int room;
    int roomHF;
    int obstruction;
    float obstructionLF;
    int occlusion;
    float occlusionLF;
    float occlusionRoom;
    float occlusionDirect;
    int exclusion;
    float exclusionLF;
    int outsideVolumeHF;
    float doppler;
    float rolloff;
    float roomRolloff;
    float airAbsorption;
    unsigned int flags;
};

class ZEaxSource : public CSynthPropertySet
{
public:
    ZEaxSource();
    virtual ~ZEaxSource();
    virtual void Update();
    virtual void SetDefaults();

    BufferEnvironment m_environment;
};

#endif
