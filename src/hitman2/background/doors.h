#ifndef REH2_DOORS_H
#define REH2_DOORS_H

#include "hitman2/background/doorpickrequest.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zrunmatposanim.h"

#pragma pack(push, 1)
class ZOpeningBase
{
public:
    ZOpeningBase();
    virtual void FindReferenceNormal();
    virtual void FindGates();
    virtual ZGEOM* GetBaseGeom() const = 0;
    virtual void AdjustOpenness(float);
    virtual ~ZOpeningBase();
    virtual void Init(DBREAD&);
    virtual void Init2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*, DBREAD&);

    REFTAB m_gates;
    float m_normal[3];
    bool m_findGates;
};

class ZWindowNormal : public CBaseEvent<ZGEOM>, public ZOpeningBase
{
public:
    void RegisterMessages();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual int Command(unsigned short, void*);
    virtual DBREAD* GetStartInput() { return GetInput(); }
    virtual ZGEOM* GetBaseGeom() const { return m_geom; }

    unsigned short m_adjustSoundGraph;
};

class CAction;
struct SPeekKeyHoleRequest;
// The enumerator spellings are provisional.
enum EDoorType { DoorSwing, DoorMatPos, DoorType2 };

class CDoorAnim
{
public:
    CDoorAnim(ZBaseGeom* geom, ZBaseGeom* object) : m_object(object), m_geom(geom) {}
    virtual float CheckMovement(const float*, const float*, float*, float*);
    virtual bool Save(ZSaveGame*) = 0;
    virtual bool Load(ZLoadGame*) = 0;
    virtual float GetAnimationTime() const = 0;
    virtual float CheckAnimate(float, float) = 0;
    virtual void Animate(float) = 0;
    static CDoorAnim* __fastcall LoadDoorAnim(ZLoadGame*, ZBaseGeom*, const float*);

    ZBaseGeom* m_object;
    ZBaseGeom* m_geom;
};

class CSwingDoorAnim : public CDoorAnim
{
public:
    CSwingDoorAnim(ZBaseGeom*, ZBaseGeom*, const float*);
    virtual float GetAnimationTime() const { return 0.6f; }
    virtual float CheckAnimate(float, float);
    virtual void Animate(float);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void GetMatForTime(float*, float);

    float m_start[9];
    bool m_reverse;
};

class CMatPosDoorAnim : public CDoorAnim
{
public:
    CMatPosDoorAnim(ZBaseGeom*, ZBaseGeom*);
    virtual float GetAnimationTime() const;
    virtual float CheckAnimate(float, float);
    virtual void Animate(float);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void GetMatPosForTime(float*, float*, float);

    M33 m_matrix;
    V3 m_position;
    ZRunMatPosAnim m_anim;
};

class CDoorBase : public ZOpeningBase
{
public:
    CDoorBase();
    virtual ~CDoorBase();
    virtual void Init(DBREAD&);
    virtual void Init2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*, DBREAD&);
    virtual void SetPercentOpen(float);
    virtual ZEventBase* GetBaseEvent() const = 0;
    virtual void CreateAnimations(EDoorType) = 0;
    virtual DBREAD* GetStartInput() = 0;

    static ZBaseGeom* __fastcall FindColiObject(ZBaseGeom*);
    static void __fastcall VerifyCollision(ZBaseGeom*);
    void ExpandBounds(float*, float*, float*, ZBaseGeom*);
    void DeleteAnimations();
    void End();
    void ReadInputs(DBREAD&);
    void AddDoorPart(EDoorType, unsigned int);
    void FrameUpdate();
    int Command(unsigned short, void*);
    bool RequestOpen(ZGEOM*);
    bool RequestPickLock(ZGEOM*);
    void Lock();
    void Unlock();
    void PeekKeyHole(SPeekKeyHoleRequest*);
    void GetKeyholePos(float*);
    REFTAB* AllowedRooms() { return &m_allowed; }
    REFTAB* ExcludedRooms() { return &m_excluded; }
    ZGEOM* GetCurrentRoom();
    bool CanPlayInRoom(ZGEOM*);
    void CalcSizes();
    void CalcBox(float, float*, float*);
    ZBaseGeom* BlockingObject(int);
    bool CanOpen(ZGEOM*);
    bool CanClose(ZGEOM*);
    bool RequestClose(ZGEOM*);
    bool CanLockUnlock(ZGEOM*);
    bool IsItemInInventory(ZGEOM*, char*, bool);
    void FindDoorAction();
    void InitializePicklockAction();
    void OpenGates();
    void CloseGates();
    void OpenSound();
    void CloseSound();
    void Open(int);
    void Close();
    void OnClosed();
    void OnOpened();
    SREF PlaySound(unsigned int);
    void StopSound(SREF);

    // Names inferred from the start, restart and notification paths.
    enum StartSoundMode { PlayInSequence, PlayTogether };
    enum EndSoundMode { StopBeforeEnd, StopExtraAfterEnd };
    void PlayMotionSounds(const unsigned int& wave, const unsigned int& extra, bool resume);
    void PlayEndSound(const unsigned int& wave);
    void AddProtector(unsigned int);
    void RemoveProtector(unsigned int);

    enum DirectionMode
    {
        BySide = 0,
        ReverseSide = 1,
        AlwaysForward = 2,
        AlwaysReverse = 3
    };

    struct DoorPart
    {
        unsigned int geomRef;
        CDoorAnim* animation;
    };

    // The roles of the remaining fields are provisional.
    CAction* m_doorAction;
    CAction* m_picklockAction;
    CAction* m_peekAction;
    float m_percentOpen;
    float m_step;
    float m_normalStep;
    float m_quietStep;
    float m_pickProgress;
    bool m_picking;
    char* m_key;
    bool m_autoCull;
    int m_state;
    int m_doorState;
    unsigned int m_directionMode;
    unsigned int m_lockability;
    int m_direction;
    REFTAB* m_protectors;
    REFTAB m_parts;
    REFTAB32 m_allowed;
    REFTAB32 m_excluded;
    unsigned int m_openSound;
    unsigned int m_endOpenSound;
    unsigned int m_closeSound;
    unsigned int m_endCloseSound;
    unsigned int m_extraOpenSound;
    unsigned int m_extraCloseSound;
    int m_startSoundMode;
    int m_endSoundMode;
    SREF m_mainSound;
    SREF m_extraSound;
    SREF m_thirdSound;
    float m_forwardSize[3];
    float m_forwardCenter[3];
    float m_reverseSize[3];
    float m_reverseCenter[3];
    float m_axes[9];
    bool m_quiet;
    bool m_autoClose;
    bool m_locked;
    bool m_peekHole;
    bool m_noDefaultActions;
    bool m_unknown_0264;
    bool m_ignoreBlockers;

    static unsigned short s_msgOpen;
    static unsigned short s_msgClose;
    static unsigned short s_msgForceClose;
    static unsigned short s_msgGetStatus;
    static unsigned short s_msgProtect;
    static unsigned short s_msgUnProtect;
    static unsigned short s_msgGetInventoryList2;
    static unsigned short s_msgLockDoor;
    static unsigned short s_msgUnlockDoor;
    static unsigned short s_msgPickDoor;
    static unsigned short s_msgPeekHole;
    static unsigned short s_msgPickLockDoorUnlocked;
    static unsigned short s_msgOnSoundStopped;
    static unsigned short s_msgRequestKeyholePos;
    static unsigned short s_msgOpenBoxes;
    static unsigned short s_msgSetLockability;
    static unsigned short s_msgPicklockProgessReset;
    static unsigned short s_msgPicklockStop;
    static unsigned short s_msgPicklockStart;
};

class CDoor : public CBaseEvent<ZGEOM>, public CDoorBase
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual void End();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void FrameUpdate();
    virtual void ExpandBounds(float*, float*, float*, ZBaseGeom*);
    virtual DBREAD* GetStartInput() { return GetInput(); }
    virtual ZGEOM* GetBaseGeom() const { return m_geom; }
    virtual ZEventBase* GetBaseEvent() const { return const_cast<CDoor*>(this); }
    virtual void CreateAnimations(EDoorType);
};

class CMultiDoor : public CBaseEvent<ZGROUP>, public CDoorBase
{
public:
    virtual void Init(ZGROUP*, DBREAD&);
    virtual void Init2();
    virtual void End();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void FrameUpdate();
    virtual void ExpandBounds(float*, float*, float*, ZBaseGeom*);
    virtual DBREAD* GetStartInput() { return GetInput(); }
    virtual ZGEOM* GetBaseGeom() const { return m_geom; }
    virtual ZEventBase* GetBaseEvent() const { return const_cast<CMultiDoor*>(this); }
    virtual void CreateAnimations(EDoorType);
};
#pragma pack(pop)

#endif
