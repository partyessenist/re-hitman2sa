#ifndef REH2_ZCONDITIONLIST_INLINE_H
#define REH2_ZCONDITIONLIST_INLINE_H

#include "zconditionlist.h"
#include "engine/SDL_Shared/serialize.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/zstdlib/zstring.h"
#include <string.h>

inline unsigned int ZConditionList::SCornerWeights::getBestCorner(
    float* matrix, float* origin, float* position, int, float now, float delay)
{
    float direction[3];
    vsub(direction, origin, position);
    vnorm(direction);
    // Keep the three components local for the first dot product.
    float d0 = direction[0];
    float d1 = direction[1];
    float d2 = direction[2];
    bool reverse = false;
    if ((d0 * matrix[0] + d1 * matrix[1] + d2 * matrix[2]) < 0.0f)
        reverse = true;
    int index = -1;
    float best = -1.0e38f;
    float point[3];
    for (int i = 0; i < SCornerWeights::CornerCount; ++i)
    {
        if (corners[i].available.secs >= TIMETYPE(now).secs)
            continue;
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(corners[i].reference);
        if (!geom)
            continue;
        OriginInRoot(point, geom);
        vsub(point, position);
        vnorm(point);
        if (vdot(direction, point) > -0.7f)
        {
            if (reverse)
            {
                if (stristr(objectName(geom), "attack"))
                    score = 80.0f / corners[i].weight;
                else
                    score = 1.0f / corners[i].weight;
            }
            else
            {
                if (stristr(objectName(geom), "attack"))
                    score = corners[i].weight * (1.0f / 30.0f);
                else
                    score = corners[i].weight;
            }
            if (score > best)
            {
                best = score;
                index = i;
            }
        }
    }
    if (index >= 0)
    {
        TIMETYPE available(now + delay);
        corners[index].available = available;
        return corners[index].reference;
    }
    return 0;
}

inline unsigned int ZConditionList::SCornerWeights::CornerWeight::serialSize()
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(reference);
    if (!geom)
        return 5;
    return strlen(geom->CalcTotalName(true)) + 5;
}

inline unsigned int ZConditionList::SCornerWeights::serialSize()
{
    unsigned int bytes = 0;
    for (int i = 0; i != CornerCount; ++i)
        bytes += corners[i].serialSize();
    ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(reference);
    if (owner)
        return bytes + strlen(owner->CalcTotalName(true)) + 1;
    return 0;
}

inline void ZConditionList::SCornerWeights::CornerWeight::toSerial(SerialInfo_t& serial)
{
    serial.savefloat(weight);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(reference);
    if (!geom)
        serial.savecharptr("");
    else
        serial.savecharptr(geom->CalcTotalName(true));
}

inline void ZConditionList::SCornerWeights::toSerial(SerialInfo_t& serial)
{
    for (int i = 0; i != CornerCount; ++i)
        corners[i].toSerial(serial);
    ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(reference);
    if (!owner)
        serial.savecharptr("");
    else
        serial.savecharptr(owner->CalcTotalName(true));
}

inline void ZConditionList::SCornerWeights::CornerWeight::fromSerial(SerialInfo_t& serial)
{
    serial.loadfloat(weight);
    const char* name;
    serial.loadcharptr(name);
    if (*name)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->m_pRoot->FindGeom(name, 0);
        if (geom)
        {
            reference = ConvPtr(geom);
            return;
        }
    }
    reference = 0;
}

inline void ZConditionList::SCornerWeights::fromSerial(SerialInfo_t& serial)
{
    for (int i = 0; i != CornerCount; ++i)
        corners[i].fromSerial(serial);
    const char* name;
    serial.loadcharptr(name);
    ZGEOM* geom = g_pSysInterface->m_engine->m_pRoot->FindGeom(name, 0);
    if (!geom)
        reference = 0;
    else
        reference = ConvPtr(geom);
}

#endif
