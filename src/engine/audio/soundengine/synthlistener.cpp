#define REH2_GAME_IMPORT_VIEW
#include "engine/system/module_operators.h"
#include "engine/audio/soundengine/synthlistener.h"
#include "engine/audio/synth/_wintel/directsound/eax.h"

bool CDieselPowerSynth::CreateListener()
{
    CDieselPowerListener* listener = new CDieselPowerListener;
    m_listener = listener;
    listener->m_synth = this;
    return listener->Initialize() ? true : false;
}

bool COpenALSynth::CreateListener()
{
    m_listener = new COpenALListener;
    m_listener->m_synth = this;
    return m_listener->Initialize();
}

bool ZSynthDS::CreateListener()
{
    CDirectSoundListener* listener = new CDirectSoundListener;
    m_listener = listener;
    listener->SetBuffer(m_primaryBuffer);
    listener->m_synth = this;
    return listener->Initialize() ? true : false;
}

CDieselPowerListener::CDieselPowerListener()
{
}

CDieselPowerListener::~CDieselPowerListener()
{
}

bool CDieselPowerListener::Initialize()
{
    return true;
}

void CDieselPowerListener::Close()
{
}

COpenALListener::COpenALListener()
{
}

COpenALListener::~COpenALListener()
{
}

bool COpenALListener::Initialize()
{
    return true;
}

void COpenALListener::Close()
{
}

CDirectSoundListener::CDirectSoundListener()
{
    m_effects = 0;
    m_listener = 0;
    m_voice = 0;
}

CDirectSoundListener::~CDirectSoundListener()
{
    Close();
}

void CDirectSoundListener::SetBuffer(IDirectSoundBuffer* buffer)
{
    m_buffer = buffer;
}

void CDirectSoundListener::ResetEnvironment(unsigned int value)
{
    if (m_effects)
        m_effects->SetRoom(value);
}

bool CDirectSoundListener::SetEnvironmentSize(float environment)
{
    if (!m_effects)
        return false;
    return m_effects->Apply(environment);
}

void CDirectSoundListener::SetEnvironment(unsigned int environment)
{
    CSynthListener::SetEnvironment(environment);
    if (m_effects)
        m_effects->Set(environment);
}

CSynthComponent::CSynthComponent()
{
    m_reference = 0;
}

CSynthComponent::~CSynthComponent()
{
}

void CSynthComponent::SetReference(unsigned int ref)
{
    m_reference = ref;
}

bool CSynthComponent::Slot04()
{
    return true;
}

CSynthListener::CSynthListener()
{
    m_environment = 0;
}

void CSynthListener::SetEnvironment(unsigned int environment)
{
    m_environment = environment;
}

CSynthListener::~CSynthListener()
{
}
