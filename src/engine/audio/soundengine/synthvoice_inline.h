#ifndef REH2_SYNTH_VOICE_INLINE_H
#define REH2_SYNTH_VOICE_INLINE_H

#include "engine/audio/soundengine/synthvoice.h"
#include "engine/audio/soundengine/soundgraph.h"
#include "engine/audio/synth/_wintel/directsound/eax.h"

inline void CWindowsVoice::BeginPlayback()
{
    m_playing = true;
    if (m_type >= 2 && m_type <= Streamed)
        m_looping = true;
}

inline int CWindowsVoice::Frequency(SStartSoundBase* cmd)
{
    int pitch = cmd->pitch;
    int frequency;
    if (pitch < 0)
        frequency = m_wave->sampleRate / (1.0f + (pitch * (-1.0f / 1200.0f)));
    else
        frequency = m_wave->sampleRate * (1.0f + (float)pitch / 1200.0f);
    return frequency;
}

inline void CWindowsVoice::FilterVolume()
{
    if (m_synth->m_chainCount)
    {
        SynthChain& chain = m_synth->m_chains[m_chain];
        if (chain.count)
        {
            for (int i = 0; i < chain.count; ++i)
            {
                SynthChain::Filter& filter = chain.filters[i];
                switch (filter.type)
                {
                case SoundFilter::Exit:
                    m_volume -= (1.0f - static_cast<ExitCommand*>(filter.command)->adjustment) * 50.0;
                    break;
                }
            }
            if (m_volume < 0)
                m_volume = 0;
        }
    }
}

inline void CWindowsVoice::FilterEffects(BufferEnvironment& env)
{
    env.obstruction = 0;
    env.obstructionLF = 0;
    env.occlusion = 0;
    env.occlusionLF = 0;
    env.occlusionRoom = 0;
    env.occlusionDirect = 0;
    env.exclusion = 0;
    env.exclusionLF = 1;
    if (m_synth->m_chainCount)
    {
        SynthChain& chain = m_synth->m_chains[m_chain];
        if (chain.count)
        {
            for (int i = 0; i < chain.count; ++i)
            {
                SynthChain::Filter& filter = chain.filters[i];
                switch (filter.type)
                {
                case SoundFilter::Exit:
                {
                    ExitCommand* exitCmd = static_cast<ExitCommand*>(filter.command);
                    env.occlusionLF = 0.25f;
                    env.occlusionRoom = 2.0f;
                    env.occlusion -= (1.0f - exitCmd->adjustment) * 4500.0f;
                    env.occlusionDirect = 1.0f;
                    break;
                }
                case 8:
                    env.exclusion = 0;
                    env.exclusionLF = 1;
                    break;
                }
            }
        }
    }
}

#endif
