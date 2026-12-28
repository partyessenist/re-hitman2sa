#ifndef REH2_ZPATHFINDERBLOCKER_H
#define REH2_ZPATHFINDERBLOCKER_H

class ZGEOM;
class ZLNKOBJ;

#pragma pack(push, 1)
class CPathUserProfile
{
public:
    CPathUserProfile();
    explicit CPathUserProfile(ZLNKOBJ* user);
    explicit CPathUserProfile(unsigned int ref);
    virtual bool CanOpenDoor(ZGEOM* door) const;
    virtual bool CanPassPerson(ZLNKOBJ*) const;
    virtual ZLNKOBJ* GetUser() const { return m_user; }

    unsigned short m_canOpen;
    ZLNKOBJ* m_user;
    bool m_forceLock;
    bool m_forceOpen;
};

class SuperUserPathFinder : public CPathUserProfile
{
public:
    SuperUserPathFinder();
    explicit SuperUserPathFinder(ZLNKOBJ* user);
    explicit SuperUserPathFinder(unsigned int ref);
    virtual bool CanOpenDoor(ZGEOM*) const;
    virtual bool CanPassPerson(ZLNKOBJ*) const;
};

class CDoorBlocker
{
public:
    CDoorBlocker() { m_door = 0; }
    virtual bool isOpen(const CPathUserProfile* profile);
    virtual void Activate(const CPathUserProfile* profile);
    virtual void GetPos(float* pos) const;
    virtual int GetType() const { return 1; }

    ZGEOM* GetDoor() const { return m_door; }
    ZGEOM* m_door;
};

// The two SLUS tables match the CDoorBlocker slot layout.
// SLUS supplies the GetType values. The position queries only prove
// a geometry pointer at +4, not its most specific type or a common base.
class CPersonBlocker
{
public:
    virtual bool isOpen(const CPathUserProfile*);
    virtual void Activate(const CPathUserProfile* profile);
    virtual void GetPos(float* pos) const;
    virtual int GetType() const { return 2; }

    ZGEOM* m_geom;
};

class CLiftBlocker
{
public:
    virtual bool isOpen(const CPathUserProfile*);
    virtual void Activate(const CPathUserProfile* profile);
    virtual void GetPos(float* pos) const;
    virtual int GetType() const { return 3; }

    ZGEOM* m_geom;
};
#pragma pack(pop)

#endif
