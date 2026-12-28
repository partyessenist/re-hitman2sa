#ifndef REH2_ACTORFUZZYSTATE_H
#define REH2_ACTORFUZZYSTATE_H

#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"

class Fuzzy;
class ZHITMAN2;
class ZLoadGame;
class ZSaveGame;

// Channel names, output type name and access are provisional.
struct ActorFuzzyStateInput
{
    int state;
    float values[8];
};

struct ActorFuzzyStateOutput
{
    int state;
    float values[6];
};

class ActorFuzzyState
{
public:
    ActorFuzzyState()
    {
        m_player = 0;
        m_mode = 1;
        m_turnTime = m_angerTime = m_responseTime = m_checkUntil =
            m_alertTime = m_lastSeenTime = TIMETYPE::FromSeconds(-10000.0f);
        m_multiplier = 1.0f;
    }

    void Load(ZLoadGame* game);
    void Save(ZSaveGame* game);
    void SetFuzzyMode(int mode);

    ActorFuzzyStateOutput* EvaluateFuzzy(ZGEOM*, ActorFuzzyStateInput*);
    Fuzzy membership(TIMETYPE, float, float);
    Fuzzy fade(TIMETYPE, float, float);

private:
    TIMETYPE m_turnTime;
    TIMETYPE m_angerTime;
    TIMETYPE m_responseTime;
    TIMETYPE m_checkUntil;
    TIMETYPE m_checkDuration;
    TIMETYPE m_alertTime;
    TIMETYPE m_lastSeenTime;
    int m_mode;
    float m_multiplier;
    unsigned char m_unknown_0024[4];
    ZHITMAN2* m_player;
    unsigned int m_playerRef;
    ActorFuzzyStateOutput m_output;
    float m_intermediate[7];
};

#endif
