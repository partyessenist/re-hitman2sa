#ifndef REH2_ZHITMAN2_H
#define REH2_ZHITMAN2_H

#include "engine/geomsextend/zplayer.h"
#include "damage.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zstring.h"

#pragma pack(push, 1)
class CEaseInOut
{
public:
    CEaseInOut();
    CEaseInOut(float start, float end, float rate);
    void Reset();
    void Update();
    bool Save(ZSaveGame*);
    bool Load(ZLoadGame*);

    float m_end;
    float m_start;
    float m_rate;
    float m_value;
    bool m_active;
};
#pragma pack(pop)

struct SHitInfo;
class ZItemContainer;
class ZActor;
class FuzzyState;
class ZHitman2ControlsBase;
class ZHitman2AutoAim;
class ZHM2MovementGuideToMatPos;
class ZHM2MovementFall;
class ZHM2MovementDialog;

// Provisional type and field names, shared 24-byte records on both targets.
struct WeaponRecoilInfo
{
    const char* name;
    float x;
    float y;
    float amount;
    float decay;
    int mode;
};

// These masks supplement ZPlayer movement flags. The names are inferred
// from ControlBodyStrafeBase and the HM2 movement implementations.
enum HM2MovementFlags
{
    HM2RunLeft = 4,
    HM2RunRight = 8,
    HM2Jump = 0x10,
    HM2Crouch = 0x20,
    HM2ClimbWindow = 0x100,
    HM2ClimbWall = 0x200,
    HM2Falling = 0x400
};

// ChangeDimensions retains the last pose if the proposed size collides.
enum HM2BlockedPose
{
    HM2KeepCrouch = 1,
    HM2KeepSneak = 2
};

#pragma pack(push, 1)
class ZHITMAN2 : public ZPlayer
{
    friend class ZHitman2ControlsBase;
    friend class ZHitman2ControlMouse;
    friend class ZHitman2ControlGamepadBase;
    friend class ZHitman2ControlP5;
    friend class ZTrackLnkHM2If;
    friend class ActorFuzzyState;
    friend class CIngameMap;
    friend class CLevelControl;
    friend class CTrespassBox;
    friend class ZHM2CameraClass;
    friend class ZHM2BaseCamera;
    friend class ZHM2Camera1stp;
    friend class ZHM2LookAroundCam;
    friend class ZHM2StickCam;
    friend class ZHM2ScopeCamera;
    friend class ZHM2MovementGuide;
    friend class ZHM2MovementBaseMove;
    friend class ZHM2MovementStand;
    friend class ZHM2MovementFall;
    friend class ZHM2MovementJump;
    friend class ZHM2MovementAction;
    friend class ZHitmanActionPunch;
    friend class ZHitmanActionPunchWeapon;
    friend class ZHitmanActionSlash;
    friend class ZHitmanActionStab;
    friend class ZHitmanActionPoison;
    friend class ZHitmanActionAttachBomb;
    friend class ZHitmanActionTakePicture;
    friend class ZHitmanActionTriggerRemoteBomb;
    friend class ZHitmanActionUpdateWeaponInfo;
    friend class ZHitmanActionTakeSuit;
    friend class ZHitmanActionChangeClothes;
    friend void __fastcall CreateNewSuit(ZHITMAN2*);
    friend class ZHitmanActionStrangulate;
    friend class ZHitmanActionSedateTarget;
    friend class ZHitmanActionPickLock;
    friend class ZHitmanActionChargeHit;
    friend class ZHitmanActionChargeHitPunch;
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x2003e8 };

    // Inferred from the control stack, camera quality and ControlBody.
    enum ControlScheme { Simple, Advanced, Debug };
    enum ControlMode { FirstPerson = 1, Scoped = 2, ThirdPerson = 3 };

    ZHITMAN2(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZHITMAN2();
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void GetDefaultCenterSize(float* size);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void CopyDataBlock(DBLK* block);
    virtual void ClassFrameUpdate();
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void OperateObject(CAction*);
    virtual int ControlPickup(ZItem*);
    virtual void ControlUseOneAlone(unsigned int ref);
    virtual bool Die(bool);
    virtual void SetGroupPos(const float* matrix, const float* position);
    virtual void UpdateAllDisplay();
    virtual bool GetAttachedGeomMatPos(const ZBaseGeom* geometry, float* matrix, float* position) const;

    // PS2 names the type. The individual enumerators are provisional.
    enum ECROSSHAIR { CrosshairOff, Crosshair1, Crosshair2, Crosshair3, Crosshair4 };
    virtual void ControlDrop(ZItem*);
    bool MayUseItem(const char*);
    bool MayDropItem(const char*);
    void TakeDamageBase(float);
    void OnProjectileHit(SHitInfo*);
    void OnDamageNotifyRef();
    void OnDamage(ZHM2Damage* damage)
    {
        TakeDamage(damage->scale, damage->position, damage->direction, damage->bodyPart);
    }
    void TakeDamage(float, float*, float*, unsigned int);
    virtual const char* GetAnimNameFromCollision(SIKBoneCollision*, bool, int);
    void ArmBomb(ZGEOM*);
    bool DualWeaponEquip(unsigned int, bool);
    int GetNumberOfAmmoClips(ZItemWeapon*);
    void UpdateWeaponInfo(ZItem*);
    int GetNumberOfAmmoInWeapon(bool, bool);
    bool EmptyRHand(bool);
    bool EmptyLHand(bool);
    bool DualWeaponsUnEquip();
    bool DualWeaponsPickup(ZGEOM*);
    void DualWeaponsFreeHands();
    bool DualWeaponsDrop();
    void DualWeaponsDropFromInventory(unsigned int);
    virtual void AddAction(int action, unsigned int geom);
    virtual ZLnkAction* CreateLnkAction(unsigned int id);
    virtual SREF PlaySoundFootStep(bool right);
    bool IsSolid(float* start, float* end);
    void SedationApplySedative();
    void SedationEnd();
    void PoisonAttack();
    AnimHeader* GetChargeHitPunchAnim();
    void PunchAttack();
    bool IsEnemyWithinPunchDistance();
    void ControlActions();
    void ControlHands();
    void ControlWeaponUse();
    void ResetFireWeapon();
    bool IsFiringWeapon() const;
    void ControlWeapon();
    bool ControlSpecialItems(ZItem*, ZItemTemplate*, ZItemWeapon*, ZItemTemplateWeapon*);
    void SetHitmanTruckExitEnabled(bool);
    void ToggleNightvisionGoggles();
    void ToggleBinoculars();
    void SetFireAimPos();
    void GetFireAimPos(float*);
    void ReloadWeapon(ZItemWeapon*);
    void WeaponAimWhileLyingDown();
    void ControlCloseCombat();
    void UseWeapon(ZItem*);
    void DualWeaponsLeftHandItemPickupHack(ZItem*);
    ZItemWeapon* DualWeaponsUnEquipFast();
    void SetCrosshairType(ECROSSHAIR);
    void ControlCrosshair(ZItemWeapon*, ZItemTemplateWeapon*);
    void SetCrosshairEnable(bool);
    void SetAutoAimNotTarget(unsigned int);
    unsigned int GetShotsFired() const { return m_shotsFired; }
    ZItemWeapon* GetDualWeapon() const;
    void InvalidateAmmoCount();
    unsigned int GetCloseEncounters() const { return m_encounters; }

    void CalcAutoAimFirePos(ZBaseGeom*, float*);
    void FireWeaponAtPos(float*);
    void FireWeaponAtRef(unsigned int, float*);
    bool IsAimPossible();
    void UpdateAimColi();
    void CheckInsideWaterBox();
    void UpdateHitmanActions();
    void Stab(ZItem*);
    void SetFireTime(TIMETYPE time) { m_fireTime = time; }
    float RelativeHeight(ZGEOM*) const;
    bool CanChangeClothes(ZGEOM*) const;
    bool CanDragBody(ZGEOM*) const;
    virtual void DragBody(ZGEOM*);
    void ActionChangeSuit(ZGEOM*, ZGEOM*);
    void QueryChangeSuitPostFrame();
    void SetPendingSkin(ZGEOM* skin) { m_pendingSkin = skin; }
    void SetHitmanAsClothes(const char* name);
    void ActionTakeSuit(ZGEOM*);
    void ActionPlaceItem(ZItemContainer*);
    void ChargeHitEnd();
    void PickLockInitialMatPos(ZGEOM*, float*, float*);
    void PickLockInitialMatPosGroup(ZGEOM*, float*, float*);
    void PickLockEnd();
    void SetBreathTime(float seconds);
    bool ChargetHitAxeActivate();
    bool ChargetHitClubActivate();
    bool ChargeHitSwordActivate();
    bool ChargeHitPunchActivate();
    bool IsNearestEnemyHeadLocationLow(ZGEOM*);
    bool StrangulateActivateWire();
    void StrangulateNearestEnemy();
    ZActor* GetNearestEnemy() const;
    void StrangulateEnd();
    void RemovePianoWire();
    void ForceFirstPersonMode();
    void ReleaseFirstPersonMode();
    virtual void GetSpeedModifier(float*);
    virtual void OnCollision(const float*, const float*, ZMoveNotify*);
    unsigned int IsItemInInventory(char*, bool) const;
    bool IsSmgInInventory();
    AnimHeader* GetCurrentUBAnim(unsigned int*);
    void AddItem(const char*);
    AnimHeader* GetFirstPersonAimAnim() const;
    virtual AnimHeader* GetAimAnim() const;
    virtual bool OnlyVerticalAim() const;
    void ControlRecoil();
    void UpdateRecoilInfo(ZItem*);
    float GetWeaponRecoilX();
    float GetWeaponRecoilY();
    void UpdateAimingAtTarget();
    bool IsPosFrontHitman(float*);
    virtual void CallBackAimInPosition();
    virtual void WeaponShotFired();
    virtual void ResetAllAnimBones();
    virtual void ControlBody();
    void ControlBody1stPerson();
    void ControlBodyStickCam();
    void ControlBodySniper();
    virtual void OnFootContact(const float*, const float*, bool, COLI*);

    virtual void CreateMovements();
    virtual ZMovementBase* CreateMovementBaseMove();
    virtual ZMovementBase* CreateMovementStand();
    virtual ZMovementBase* CreateMovementAction();
    virtual ZMovementBase* CreateMovementGuide();

    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    void SetupControls();
    bool SetupP5Controls();
    void SetupGamepadConfig(int config);
    bool MaySave();
    bool MayCarryWeapon();
    bool IsWeaponsAllowed();
    void ForceLookAroundMode();
    void ReleaseLookAroundMode();
    void ForceThirdPersonMode();
    void ReleaseThirdPersonMode();
    void ReleaseCameraFromForcedMode();
    void PushControlMode(unsigned int mode);
    unsigned int PopControlMode();
    bool FirstPersonModeOnStack();
    unsigned int GetHitmanCamera() const;
    void ToggleCamera(bool force);
    void SetupCameraLowPrios();
    void SetupControlVariables(unsigned int previous, unsigned int next);
    void OnEnterFirstPersonMode();
    void OnExitFirstPersonMode();
    virtual void CalcAnimRemapNames();
    virtual void AnimEnd(const char* name, int flags);
    virtual bool IsOnLadder();
    virtual bool IsOnGuide();
    virtual void ClimbOnTruckCallBackA(ZBoneAnim*);
    virtual bool ClimbOnTruckCallBackB(ZBoneAnim*, float, float, void*);
    virtual void UpdateHeadDirection(ZGEOM*);
    virtual void UpdateDefaultAction(CAction*);
    virtual void HandleDeathCutsequence();
    virtual bool RunOverCallBack(ZBoneAnim*, float, float, unsigned int);
    virtual unsigned int IKTargetCallBackToId(ZTARGET::CallBack) const;
    virtual ZTARGET::CallBack IKTargetIdToCallBack(unsigned int) const;
    virtual void ForceRHandItem(ZItem*, bool);
    void OnExitTruck();
    virtual void GetAnims();
    virtual CAction* GetNearestActionObject();
    bool IsDoorInRange(ZGEOM*, float) const;
    bool IsItemActionInRange(CAction*, int) const;
    bool IsItemActionInFront(CAction*, float) const;
    bool IsClimbingWindowPossible(ZGEOM*) const;
    bool IsClimbingWallPossible(ZGEOM*) const;
    virtual bool CanOperateObject(CAction*) const;
    virtual bool IsInCutsequence();
    virtual void MovementControl(float*, float*, float*, float*);
    virtual void ForceFacing(const float*);
    void UpdateDelayedTurn(float, const float*);
    void UpdateAutoAim();
    void ToggleAutoAim();
    void GetAimDirectionCamera(float*);
    void TurnHitmanToOrientation(float*, bool*);
    virtual void RemoveAimTarget(float time, ZTARGET::CallBack callback);
    virtual bool IsWalking() const;
    virtual bool IsSneaking() const;

    // Provisional accessor names from the corresponding level script queries.
    int HasRunFlag() const { return m_flags & MoveRun; }
    unsigned int IsDraggingBody() const { return m_flags & MoveDragBody; }
    bool IsScopeMode() const { return m_scopeMode; }
    bool IsKilling() const { return (m_flags & MoveKillAction) || IsAiming(); }
    bool IsPunching() const { return m_punching; }
    bool IsIllegal() const { return m_illegal; }
    bool IsClimbingThroughWindow() const { return m_climbingWindow; }
    int TurnSign() const { return m_turnSign; }
    float TurnAngle() const { return m_turnAngle; }
    unsigned int QuietDoorFlags() const { return (m_hm2Movement & HM2Crouch) | (m_blockedPose & HM2KeepCrouch); }
    bool IsPickingLock() const { return m_lock != 0; }
    unsigned char IsChangingClothes() const { return m_changingClothes; }

private:
    void PickLockApproach(ZGEOM*, float*, float*, bool);
    inline void SetTieAttached(bool attach);

    void LeanOut(unsigned int direction, bool shoot);
    float SampleRecoil(const float&, int);
    void RequestWeaponsAllowed(int line);
    bool IsAllowedWeapon(ZItemWeapon*);

    unsigned int m_hm2Movement;
    int m_previousHM2Movement;
    unsigned int m_blockedPose;
    unsigned int m_selfRef;
    unsigned int m_levelControl;
    int m_lastMoveFlags;
    unsigned int m_lastHM2Movement;
    CAction* m_defaultAction;
    unsigned char m_unknown_0b81[4];
    TIMETYPE m_lastPickup;
    TIMETYPE m_lastHit;
    MYSTR m_actionName;
    MYSTR m_string;
    unsigned int m_buttonActionRef;
    unsigned int m_cutRef;
    bool m_weaponCrosshair;
    bool m_unknown_0c96;
    int m_difficulty;
    bool m_frameStarted;
    unsigned int m_sneakAction;
    unsigned int m_shootLeft;
    unsigned int m_shootRight;
    unsigned int m_leanLeft;
    unsigned int m_leanRight;
    unsigned int m_jumpAction;
    unsigned int m_crouchAction;
    unsigned int m_dropBodyAction;
    unsigned int m_forwardAction;
    unsigned int m_backAction;
    unsigned int m_leftAction;
    unsigned int m_rightAction;
    unsigned int m_fireAction;
    unsigned int m_cameraAction;
    unsigned int m_autoAimAction;
    unsigned int m_runAction;
    unsigned int m_toggleRun;
    unsigned int m_cameraUp;
    unsigned int m_cameraDown;
    unsigned char m_unknown_0ce8[0xcf8 - 0xce8];
    unsigned int m_turnRight;
    unsigned int m_turnLeft;
    unsigned int m_aimSpeedAction;
    unsigned int m_aimSpeedToggle;
    unsigned int m_doAction;
    unsigned int m_reloadAction;
    unsigned char m_unknown_0d10[4];
    int m_punchEffect;
    int m_hitEffect;
    int m_sniperEffect;
    int m_effectA;
    unsigned char m_unknown_0d24[4];
    int m_effectB;
    int m_effectC;
    int m_effectD;
    TIMETYPE m_lastHeadTurn;
    bool m_turningHead;
    float m_headDirection[3];
    bool m_mapMode;
    TIMETYPE m_moveStart;
    float m_turnAngle;
    float m_turnVector[3];
    int m_turnSign;
    float m_turnSpeed;
    TIMETYPE m_bodyTime;
    float m_bodyElapsed;
    unsigned int m_previousMovement;
    TIMETYPE m_leanStart;
    float m_hitPoints;
    float m_maxHitPoints;
    TIMETYPE m_firstPersonSince;
    TIMETYPE m_fireTime;
    TIMETYPE m_lastPunch;
    bool m_useP5;
    bool m_deathCut;
    TIMETYPE m_deathTime;
    SREF m_deathSound;
    int m_gamepadConfig;
    unsigned char m_unknown_0d94[0xda4 - 0xd94];
    AnimHeader* m_UBAimRifle1P;
    AnimHeader* m_UBAimGun1P;
    AnimHeader* m_UBAimGuns1P;
    AnimHeader* m_CutThroat;
    AnimHeader* m_StrangleScareCrow;
    AnimHeader* m_Carrot;
    AnimHeader* m_runOver;
    AnimHeader* m_Stabbing;
    AnimHeader* m_UBStabKnife1P;
    AnimHeader* m_StabAxe;
    AnimHeader* m_PunchFist;
    AnimHeader* m_PunchFistDeep;
    AnimHeader* m_UbPunchFistA;
    AnimHeader* m_PunchGun;
    AnimHeader* m_PunchRifle01;
    AnimHeader* m_PunchRifle02;
    AnimHeader* m_PunchRifleClose;
    AnimHeader* m_UbPunchFistB;
    AnimHeader* m_UBTightenFist;
    AnimHeader* m_PickUpCrouch;
    AnimHeader* m_UbPoisonChampagne;
    AnimHeader* m_UbHoldChampagne;
    AnimHeader* m_UbHoldSoup;
    AnimHeader* m_UbHoldBox;
    AnimHeader* m_UbHoldPizza;
    AnimHeader* m_PlaceBombUnder;
    AnimHeader* m_PlaceBombFromLadder;
    AnimHeader* m_UbTakePicture;
    AnimHeader* m_Chloroform;
    AnimHeader* m_UBHoldChloroform;
    AnimHeader* m_UBTightenChloroform;
    AnimHeader* m_UbStabInjektionA;
    AnimHeader* m_UbDetonnate;
    AnimHeader* m_RetrieveSniperRifle;
    AnimHeader* m_Surgery;
    AnimHeader* m_UBdragbodylefthand;
    AnimHeader* m_PickLockStart;
    AnimHeader* m_PickLockLoop;
    AnimHeader* m_PickLockStop;
    AnimHeader* m_UBHoldCaseA;
    AnimHeader* m_UBReloadGunOnehHand;
    AnimHeader* m_UBHoldCaseRun;
    AnimHeader* m_ChangeClothes;
    AnimHeader* m_UbTightenAxe;
    AnimHeader* m_UbSwingAxe;
    AnimHeader* m_UBMissAxe;
    AnimHeader* m_SwingAxeLow;
    AnimHeader* m_UbTightenClub;
    AnimHeader* m_UbSwingClub;
    AnimHeader* m_UBMissClub;
    AnimHeader* m_UBSwingClubLow;
    ZAnimDefs m_UBHoldGunRight;
    ZAnimDefs m_UBHoldGunBoth;
    ZAnimDefs m_UBHoldRifle;
    ZAnimDefs m_UBHoldCaseB;
    ZAnimDefs m_UBTightenCarrot;
    AnimHeader* m_UbTightenCarrot01;
    AnimHeader* m_UBCarrotMiss;
    unsigned char m_unknown_0ef0[0xf04 - 0xef0];
    AnimHeader* m_UbStabInjektionB;
    AnimHeader* m_UbPoisonMiss;
    AnimHeader* m_UbPrepareInjektion;
    ZAnimDefs m_UBHoldCarrot;
    ZAnimDefs m_UBHoldSoup;
    unsigned char m_unknown_0f40[0xf70 - 0xf40];
    AnimHeader* m_anim;
    unsigned char m_unknown_0f74[0xf88 - 0xf74];
    AnimHeader* m_UbHoldRifleleft;
    unsigned short m_scriptEvent;
    unsigned short m_placeItem2;
    unsigned short m_changeClothes;
    unsigned short m_enableCamera;
    unsigned short m_disableCamera;
    unsigned short m_setArmorPoints;
    unsigned short m_projectileHit;
    unsigned short m_animalBite;
    unsigned short m_doorLocked;
    unsigned short m_standardShoeLeft;
    unsigned short m_standardShoeRight;
    unsigned short m_storeHitmanValues;
    unsigned short m_operateObject;
    unsigned short m_reloadWeapon;
    unsigned short m_fireWeaponAtPos;
    unsigned short m_getInventory;
    unsigned short m_pickLockDoorUnlocked;
    unsigned short m_damage;
    unsigned short m_useBinoculars;
    unsigned short m_coolioIn;
    unsigned short m_cameraDirection;
    unsigned short m_setOrientation;
    unsigned short m_controlMode;
    unsigned short m_previousControlMode;
    unsigned short m_autoAimTargetRef;
    unsigned short m_enablePidController;
    unsigned short m_activateExplosive;
    unsigned short m_canOperateObject;
    unsigned short m_climbWindow;
    unsigned short m_climbWall;
    unsigned short m_binoculars;
    unsigned short m_placeBomb;
    unsigned short m_cutSequenceLastFrame;
    unsigned short m_contextPointer;
    unsigned short m_setBreathTime;
    unsigned short m_aimMsg;
    unsigned short m_doorStatus;
    unsigned short m_forceDeath;
    unsigned short m_operateOnTarget;
    unsigned short m_suspend;
    unsigned short m_requestKeyholePos;
    unsigned short m_disableHitman;
    unsigned short m_firstPersonForce;
    unsigned short m_firstPersonRelease;
    unsigned short m_setDialogMaster;
    unsigned short m_reloadDone;
    unsigned short m_checkWaterEnter;
    unsigned short m_checkWaterExit;
    unsigned short m_deactivateDoor;
    unsigned short m_activateDoor;
    unsigned short m_pushButtonMessage;
    unsigned short m_pickLockStop;
    unsigned short m_lockInTruck;
    unsigned short m_releaseDrag;
    unsigned short m_allowDrag;
    unsigned short m_autoAimDisableOn;
    unsigned short m_autoAimDisableOff;
    unsigned short m_damageMsg;
    unsigned short m_disableDrop;
    unsigned short m_enableDrop;
    unsigned short m_addItem;
    unsigned short m_notifyUseItem;
    unsigned short m_notifyPickupItem;
    unsigned short m_notifySuit;
    int m_stabSequence;
    int m_punchSequence;  // Inferred from SLUS GetChargeHitPunchAnim.
    TIMETYPE m_crouchStart;
    bool m_forceCrouch;  // Inferred from keyhole and map views.
    bool m_dragDisabled;
    COLI m_aimColi;
    bool m_checkAim;
    unsigned int m_aimStep;
    ZHitman2AutoAim* m_autoAim;
    bool m_autoAimEnabled;
    bool m_autoAimBlocked;
    COLI m_aimResult;
    TIMETYPE m_aimTime;
    float m_aimDistance;
    float m_aimScale;
    float m_scopeZoom;
    unsigned char m_unknown_110f;
    unsigned int m_nearestEnemy;
    unsigned int m_aimTarget;
    float m_aimCopy[3];
public:
    int m_aimActorRequestMode;
private:
    // Inferred from ControlSpecialItems and its action callbacks.
    bool m_wireActive;
    bool m_pianoWire;
    bool m_wireReady;
    bool m_unknown_112b;
    bool m_wireReleasePending;
    bool m_unknown_112d;
    bool m_sedationHeld;
    TIMETYPE m_sedationTime;
    bool m_poison;
    bool m_updateLock;
    bool m_finishLock;
    int m_lockMode;
    ZGEOM* m_lock;
    ZGEOM* m_climbGeom;
    bool m_doorDisabled;
    bool m_noDrop;
    ZGEOM* m_pendingSkin;
    ZGEOM* m_currentSkin;
    ZGEOM* m_tie;
    REFTAB* m_allowedWeapons;
    bool m_suitcase;
public:
    unsigned int m_damageNotify;
private:
    class ZHitmanActionPickLock* m_lockAction;
    bool m_jumpAccepted;
    bool m_punching;
    bool m_illegal;
    bool m_sneak;
    bool m_runToggle;
    bool m_climbingWindow;
    bool m_changingClothes;
    bool m_cameraToggleBlocked;
    bool m_nightvisionEnabled;
    bool m_binocularMode;
    bool m_flagA;
    unsigned int m_refA;
    unsigned int m_refB;
    // Inferred from ControlWeaponUse and the weapon/aim callbacks.
    bool m_fireHeld;
    bool m_previousFire;
    bool m_fireReleased;
    bool m_firePressed;
    bool m_fireLatched;
    bool m_fireAimPending;
    bool m_flagB;
    bool m_emptyReload;
    int m_reloadHands;
    ECROSSHAIR m_crosshair;
    bool m_roundsChanged;
    bool m_spareAmmoDirty;
    int m_clips;
    int m_rounds;
    int m_lastRounds;
    int m_spareRounds;
    float m_weaponRecoil;
    float m_recoilSum;
    WeaponRecoilInfo m_recoilInfo;
    bool m_recoilEnabled;
    ZItemWeapon* m_recoilWeapon;
    float m_recoilHistory[3];
    ZItemWeapon* m_dualWeapon;
    unsigned int m_shotsFired;
    unsigned int m_encounters;
    float m_valueA;
    bool m_hasInput;
    unsigned char m_unknown_11d4[0x11e0 - 0x11d4];
    bool m_lookAround;
    bool m_wasFirstPersonA;
    bool m_turnToCamera;
    bool m_scopeMode;
    bool m_wasCutSequence;
    float m_stickCamPriority;
    float m_firstPersonPriority;
    bool m_wasFirstPersonB;
    bool m_climbActive;
    bool m_forcedMode;
    unsigned int m_modes[5];
    // Inferred from ControlBody, WantControl and the four camera
    // offset routines. StickCam tests two more values (4 and 8).
    enum CameraPose
    {
        CameraNeutral = 0, CameraLeanLeft = 1, CameraLeanRight = 2,
        CameraCrouch = 0x20, CameraSneak = 0x40
    };
    int m_cameraPose;
    unsigned int m_cameraIndex;
    unsigned int m_cameraSet;
    bool m_pidEnabled;
    unsigned int m_bomb;
    // Inferred from ZHM2CameraClass::Update and the scope and first-person transitions.
    bool m_drawInScene;
    bool m_drawFirstPerson;
    bool m_skipPlayerDraw;
    unsigned int m_dialogRef;
    ZGEOM* m_waterBox;
    bool m_headSubmerged;
    TIMETYPE m_submergedSince;
    TIMETYPE m_breathTime;
    float m_breathPeriod;
    bool m_inhale;
    ZHitman2ControlsBase* m_controls;
    float m_valueB;
    float m_valueC;
    int m_valueD;
    CEaseInOut* m_inputScale;
    ZMovementBase* m_baseMove;
    unsigned char m_unknown_1246[4];
    ZHM2MovementGuideToMatPos* m_guideToMatPos;
    ZHM2MovementFall* m_fall;
    ZHM2MovementDialog* m_dialogMovement;
    ZMovementGuide* m_guide;
    ZMovementBase* m_stand;
    bool m_firstPerson;
    FuzzyState* m_fuzzy;
};
#pragma pack(pop)

inline bool ZHITMAN2::IsWalking() const
{
    return (m_flags & (MoveWalk | MoveStrafe)) ? true : false;
}

inline bool ZHITMAN2::IsSneaking() const
{
    return ((m_flags & MoveSneak) | (m_blockedPose & HM2KeepSneak)) ? true : false;
}

#endif
