#ifndef REH2_SYNTH_LISTENER_H
#define REH2_SYNTH_LISTENER_H

#include "engine/audio/soundengine/synth.h"

struct ListenerCommand;
class ZEaxListener;
struct IDirectSound3DListener;
struct IDirectSoundBuffer;

// The four-slot base is shared by the Windows listener interfaces.
class CSynthComponent
{
public:
    CSynthComponent();
    virtual ~CSynthComponent();
    virtual bool Slot04();
    virtual void SetReference(unsigned int);
    virtual unsigned int GetReference() { return m_reference; }

    unsigned int m_reference;
};

class CSynthListener : public CSynthComponent
{
public:
    CSynthListener();
    virtual ~CSynthListener();
    virtual bool Initialize() = 0;
    virtual void Close() = 0;
    virtual bool SetEnvironmentSize(float) { return true; }
    virtual void ResetEnvironment(unsigned int) {}
    virtual void SetEnvironment(unsigned int);
    virtual unsigned int GetEnvironment() { return m_environment; }
    virtual void Update(ListenerCommand*) {}

    CSynth* m_synth;
    unsigned int m_environment;
    int m_unknown_0010;
};

// The DirectSound unwind uses a distinct forwarding destructor.
// The common Windows layer and its original name remain provisional.
class CWindowsListener : public CSynthListener
{
};

class CDieselPowerListener : public CWindowsListener
{
public:
    CDieselPowerListener();
    virtual ~CDieselPowerListener();
    virtual bool Initialize();
    virtual void Close();
    virtual void Update(ListenerCommand*);
};

class COpenALListener : public CWindowsListener
{
public:
    COpenALListener();
    virtual ~COpenALListener();
    virtual bool Initialize();
    virtual void Close();
    virtual void Update(ListenerCommand*);
};

class CDirectSoundListener : public CWindowsListener
{
public:
    CDirectSoundListener();
    virtual ~CDirectSoundListener();
    virtual bool Initialize();
    virtual void Close();
    virtual bool SetEnvironmentSize(float);
    virtual void ResetEnvironment(unsigned int);
    virtual void SetEnvironment(unsigned int);
    virtual void Update(ListenerCommand*);
    virtual void SetBuffer(IDirectSoundBuffer*);

    IDirectSound3DListener* m_listener;
    IDirectSoundBuffer* m_buffer;
    CSynthVoice* m_voice;
    ZEaxListener* m_effects;
};

#endif
