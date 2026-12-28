// Shared by the two unoptimized closest-member broadcasts. The original
// source names and the form of code sharing are unknown.
    unsigned int selected;
    float origin[3], offset[3];
    float nearestDistance = 1.0e38f;
    float minimum = 0.0f;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!geom)
        return;
    unsigned short message = REH2_REGISTER_MESSAGE(name, MESSAGE_LINE);
    vzero(origin);
    geom->GetRootPoint(origin);
    for (; count > 0; --count)
    {
        selected = 0;
        nearestDistance = 1.0e38f;
        unsigned int member;
        if (m_refs)
        {
            RefRun iterator;
            m_refs->RunInitNxtRef(&iterator);
            for (member = m_refs->RunNxtRef(&iterator); iterator._RunPtr; member = m_refs->RunNxtRef(&iterator))
            {
                ZGEOM* other = g_pSysInterface->m_engine->GeomRefToPtr(member);
                if (!other)
                    continue;
                if (member == source)
                    continue;
                if (other->IsDerivedFrom(ZActor::TypeID) && !static_cast<ZActor*>(other)->GetActorState())
                    continue;

                vzero(offset);
                other->GetRootPoint(offset);
                vsub(offset, origin);
                float distance = vlen(offset);
                if (distance < nearestDistance && distance > minimum)
                {
                    nearestDistance = distance;
                    selected = member;
                }
            }
        }
        if (!selected)
            break;
        minimum = nearestDistance;
        // Both lookups and the temporary name survive even without a diagnostic.
        ZGEOM* recipient = g_pSysInterface->m_engine->GeomRefToPtr(selected);
        char* text = g_pSysInterface->m_engine->GeomRefToPtr(selected)->CalcTotalName(true);
        SendCommand(selected, message, MESSAGE_DATA);
    }
