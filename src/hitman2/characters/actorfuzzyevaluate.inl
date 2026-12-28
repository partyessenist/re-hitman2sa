// SLUS attributes this definition to actorfuzzystate.h in the track link interface unit.
// Provisional overloads for the time expressions in the actor script.
inline TIMETYPE __fastcall operator+(float seconds, const TIMETYPE& time)
{
    return time + TIMETYPE::FromSeconds(seconds);
}

inline TIMETYPE __fastcall operator+=(TIMETYPE& time, float seconds)
{
    return time += TIMETYPE(seconds);
}

inline void ActorFuzzyState::SetFuzzyMode(int mode)
{
    m_mode = mode;
    switch (Difficulty::Get())
    {
    case Difficulty::Easy:
        m_multiplier = 2.0f;
        break;
    case Difficulty::Medium:
        m_multiplier = 1.5f;
        break;
    default:
        m_multiplier = 1.0f;
    }
}

inline ActorFuzzyStateOutput* ActorFuzzyState::EvaluateFuzzy(ZGEOM* actor, ActorFuzzyStateInput* input)
{
    if (!m_player)
    {
        m_playerRef = (int)CComRead(g_pSysInterface->m_engine->GetSceneCom(), "HitmanGround");
        m_player = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_playerRef));
    }

    FuzzyState* state = m_player->m_fuzzy;
    Fuzzy changing(state->values[FuzzyState::ChangingClothes]);
    Fuzzy dragging(state->values[FuzzyState::DraggingBody]);
    Fuzzy running(state->values[FuzzyState::Running]);
    Fuzzy sneaking(state->values[FuzzyState::Sneaking]);
    Fuzzy restricted(input->values[3]);
    Fuzzy lock(state->pickingLock);
    Fuzzy trespass = lock | (restricted & state->values[FuzzyState::Trespassing]);

    m_output.state = 0;
    TIMETYPE now = g_pSysInterface->m_frameTime;
    Fuzzy seen(0.0f);
    if (input->state)
    {
        seen = 1.0f;
        m_lastSeenTime = now;
    }
    else
        seen = fade(m_lastSeenTime, 2.0f, 10.0f);

    float pos[3] = {0, 0, 0};
    m_player->GetRootPoint(pos);
    actor->GetLocalPoint(pos);
    float distance = vlen(pos);
    Fuzzy close = membership(TIMETYPE(distance), 170.0f, 100.0f);
    close = close & input->values[0];
    Fuzzy medium = membership(TIMETYPE(distance), 620.0f, 450.0f);
    Fuzzy range = membership(TIMETYPE(distance), 2500.0f, 2000.0f);
    // Both builds also compute this time before querying the angle.
    (void)(m_turnTime + 3.0f);
    float absAngle = fast_fabs(actor->GetAngleToObject(m_playerRef));
    Fuzzy behind = membership(TIMETYPE(absAngle), 40.0f, 100.0f);
    Fuzzy turn = behind & seen & medium & !fade(m_turnTime, 0.5f, 3.0f);
    if (turn > 0.5f)
    {
        m_turnTime = now;
        m_output.state = 1;
        actor->Parent();
        actor->ScriptCommand("Thread_TurnAround", 0);
    }

    Fuzzy alerted = fade(m_alertTime, 20.0f, 30.0f);
    Fuzzy interest = range & seen & (alerted | close | (running & input->values[1]) |
        (sneaking & input->values[2]) | trespass);
    if (running > 0.5)
        distance = (float)((1.1 - running) * distance * 2);
    Fuzzy inRadius = membership(TIMETYPE(distance), input->values[7] + 200, input->values[7] - 200);
    Fuzzy known(input->values[5]);
    Fuzzy examine = seen & !(sneaking & (behind | !range)) & (inRadius | (range & !known));

    if (m_mode > 1)
    {
        Fuzzy anger(0.0f);
        if (m_mode == 2)
        {
            Fuzzy ready(1.0f);
            if (m_checkUntil.secs >= now.secs && running < 0.8)
                ready = 0.0f;
            Fuzzy angryTime = fade(m_angerTime, 60.0f, 90.0f);
            Fuzzy checking = fade(m_checkUntil, 6.0f, 9.0f) | angryTime;
            Fuzzy responded = fade(m_responseTime, 4.0f, 7.0f) | angryTime;
            Fuzzy investigate = !checking & examine & known;
            if (investigate > 0.2f)
            {
                m_checkUntil = (m_multiplier * (1250.0f / input->values[7])) + now;
                m_checkDuration = TIMETYPE(0.0f);
                m_output.state = 2;
                actor->ScriptCommand("Thread_ExamineHitman", 0);
                ready = 0.0f;
            }
            if ((m_checkUntil.secs > now.secs || m_checkDuration > TIMETYPE(0.75f)) && known == 1.0f &&
                (examine > 0.4f || (examine > 0.2f && running > 0.0f) ||
                 (running > 0.0f && m_checkDuration > TIMETYPE(0.75f))))
            {
                float rate = 1.0f;
                float scale = input->values[7] / distance;
                if (running != 0.0f)
                    rate = running * 3.0f + 1.0f;
                float delta = input->values[7] * 0.0001f;
                delta *= rate;
                m_checkDuration += delta * scale;
                if (m_checkDuration > TIMETYPE(1.0f))
                {
                    actor->ScriptCommand("Thread_Recognized", 0);
                    m_checkDuration = TIMETYPE(0.0f);
                }
            }

            Fuzzy tooClose = seen & close & !responded & !behind;
            Fuzzy protective = seen & !responded & trespass;
            anger = seen & ((examine & (known | input->values[4])) |
                (changing & alerted) | dragging | trespass | input->values[6]);
            Fuzzy strange = seen & range & !angryTime & !responded &
                ((running & input->values[1]) | (sneaking & input->values[2]));
            m_intermediate[0] = anger;
            m_intermediate[1] = examine;
            m_intermediate[2] = known;
            m_intermediate[3] = trespass;
            m_intermediate[5] = range;
            m_intermediate[4] = behind;
            m_intermediate[6] = investigate;
            if ((seen & anger & ready & !angryTime) > 0.8f)
            {
                m_angerTime = now;
                actor->Parent();
                m_output.state = 3;
                actor->ScriptCommand("Thread_Angry", 0);
            }
            else if (tooClose > 0.8f)
            {
                m_responseTime = now;
                m_output.state = 4;
                actor->ScriptCommand("Thread_TooClose", 0);
            }
            else if (protective > 0.4f)
            {
                m_responseTime = now;
                m_output.state = 5;
                actor->ScriptCommand("Thread_Protective", 0);
            }
            else if (strange > 0.3f)
            {
                m_responseTime = now;
                m_output.state = 6;
                actor->ScriptCommand("Thread_ActingStrange", 0);
            }
            anger = anger | angryTime;
        }
        else if (m_mode == 3)
        {
            Fuzzy responded = fade(m_responseTime, 1.5f, 2.5f);
            Fuzzy tooClose = seen & close & !responded & !behind;
            anger = (seen & (dragging | changing)) | input->values[6];
            if (anger > 0.9f)
            {
                m_output.state = 3;
                actor->ScriptCommand("Thread_Angry", 0);
            }
            else if (tooClose > 0.8f)
            {
                m_responseTime = now;
                m_output.state = 4;
                actor->ScriptCommand("Thread_TooClose", 0);
            }
        }

        unsigned int ref = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "LevelControlCode");
        CLevelControl* level = static_cast<CLevelControl*>(ResolveReference(ref));
        if (level)
            level->SetActorAnger(g_pSysInterface->m_engine->GeomPtrToRef(actor), (int)(anger * 100.0f));
    }

    m_output.values[0] = seen;
    m_output.values[1] = interest;
    m_output.values[2] = trespass;
    m_output.values[3] = close;
    m_output.values[4] = medium;
    m_output.values[5] = range;
    return &m_output;
}
