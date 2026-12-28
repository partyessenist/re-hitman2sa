#ifndef REH2_WAYPOINTROUTS_H
#define REH2_WAYPOINTROUTS_H

#include "engine/geomsbase/zstdobj.h"

// ZCoverBlock derives from ZWaypointCover in both builds. Field names
// are provisional. The two IsCover overloads have reversed slots on Windows.
#pragma pack(push, 1)
class ZWaypointCover : public ZSTDOBJ
{
public:
    enum { TypeID = 0x200420 };
    static float m_fHeightPenalty;
    static float m_fPenaltyThreshold;

    ZWaypointCover(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZWaypointCover();
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void CopyDataBlock(DBLK*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual bool IsCover(ZGEOM*, ZGEOM*, bool);
    virtual bool IsCover(float*, ZGEOM*, bool);
    virtual bool IsCoverValid(ZGEOM*);
    virtual void SetHeightPenalty(float, float);
    float GetDistance(ZGEOM*);

    int m_type;
    float m_angle;
    bool m_occupied;
};

class ZCoverBlock : public ZWaypointCover
{
public:
    enum { TypeID = 0x200423 };
    ZCoverBlock(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual void ClassInit2();
    virtual void CopyDataBlock(DBLK*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual bool IsCover(ZGEOM*, ZGEOM*, bool);
    virtual bool IsCover(float*, ZGEOM*, bool);
    virtual bool IsCoverValid(ZGEOM*);
    void CreateCover(float*);

    float m_distance;
    float m_position[3];
    float m_direction[3];
};

class ZWaypointHelp : public ZSTDOBJ
{
public:
    enum { TypeID = 0x200421 };
    ZWaypointHelp(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZWaypointHelp();
    virtual void ClassInit();
    virtual void CopyDataBlock(DBLK*);
};

class ZWaypointBeacon : public ZSTDOBJ
{
public:
    enum { TypeID = 0x200422 };
    ZWaypointBeacon(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZWaypointBeacon();
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void CopyDataBlock(DBLK*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int ClassCommand(unsigned short, void*);
    void ActivateBeacon();
    void SendBeaconLocationList();
    void SendBeaconLocation(ZGEOM*);

    unsigned short m_activate;
    unsigned short m_message;
    unsigned short m_scriptEvent;
    unsigned int m_target;
    int m_receiverCount;
};

class ZWaypointAlarm : public ZSTDOBJ
{
public:
    enum { TypeID = 0x200425 };
    ZWaypointAlarm(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZWaypointAlarm();
    virtual void ClassInit();
    virtual void CopyDataBlock(DBLK*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual float GetDistance(ZGEOM*);
    virtual int GetAlarmState() const { return m_alarmState; }
    virtual int GetAlarmType() const { return m_alarmType; }
    virtual bool IsOccupied() const { return m_occupied; }
    virtual void SetOccupied(bool occupied) { m_occupied = occupied; }

    int m_alarmState;
    int m_alarmType;
    bool m_occupied;
};

#pragma pack(pop)

#endif
