#ifndef REH2_ZIKLNKOBJ_H
#define REH2_ZIKLNKOBJ_H

#include "zlnkobj.h"
#include "engine/ref.h"
#include "ziklnkobjactions.h"

#pragma pack(push, 1)
// VC6 needs the forward declaration here. The callback has the
// 16-byte representation for an incomplete class on Windows.
class ZIKLNKOBJ;
class ZMaterialDesc;

class ZTARGET
{
public:
    typedef void (ZIKLNKOBJ::*CallBack)();

    ZTARGET(const ZIKLNKOBJ* owner);
    void Clear();
    bool Save(ZSaveGame* game, const ZIKLNKOBJ* owner);
    bool Load(ZLoadGame* game, const ZIKLNKOBJ* owner);
    void Update(ZIKLNKOBJ* owner);
    void SetMatPosGeom(const float* matrix, const float* position, unsigned int geom);
    void SetMatPos(const float* matrix, const float* position);
    void SetTime(float time, bool remove);
    void SetCallBack(CallBack callback);
    CallBack GetCallBack() const;
    float GetTimePrc() const;
    float* Mat();
    float* Pos();
    bool GetPos(float* position) const;
    void SetGeom(unsigned int geom);
    unsigned int Geom();
    void SetStartTime(TIMETYPE time);
    TIMETYPE StartTime() const;
    bool IsEnabled() const;
    bool Enable(bool enabled);
    float Time() const;
    bool Removing() const;
    void CallBackIfTime(ZIKLNKOBJ* owner);
    void CallBackAndRemove(ZIKLNKOBJ* owner);
    void Remove(ZIKLNKOBJ* owner, float time, CallBack callback);

private:
    // The member names are provisional. A negative start marks removal.
    bool m_enabled;
    float m_matrix[9];
    float m_position[3];
    float m_time;
    TIMETYPE m_start;
    unsigned int m_geom;
    CallBack m_callback;
};

class ZIKLNKOBJ : public ZLNKOBJ
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x200027 };

    virtual ~ZIKLNKOBJ();
    ZIKLNKOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void ClassFrameUpdate();
    virtual void CopyGeometryFrom(ZGEOM* source);
    virtual void PushState();
    virtual void PopState();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CalcShadowProjectPlane(float* plane, const float* matrix, const float* position) const;
    virtual void CalcTightCenSize(float* center, float* size) const;
    virtual bool ActivateRagdoll(bool enable, bool timeout, bool special);
    virtual void HitRagdoll(const float* position, const float* direction, float force);
    virtual void CalcAnimRemapNames();
    virtual AnimHeader* FindBestAnim(const char* name) const;
    virtual void EnableIK();
    virtual void DisableIK();
    virtual void DisableControls() {}
    virtual void EnableControls() {}
    virtual void MoveToMatPos(const float* matrix, const float* position);
    virtual void ForceFacing(const float* target);
    virtual void GetFocalPoint(float* point);
    virtual bool CanPlayAnimSegment(AnimHeader*, float, float, const float*, const float*, float, float);
    virtual void Reset();
    virtual void GetRootCenter(float* matrix, float* position) const;
    // PS2 collision animation signatures identify the nested type.
    // Field names are provisional. Windows returns two packed bytes.
    struct SIKBoneCollision
    {
        unsigned char bodyPart;
        bool positive;
    };

    virtual SIKBoneCollision GetBoneCollision(const float* point, const float* direction);
    virtual float GetOwnerMoveSpeed() const;
    virtual bool GetIKBoneMatPos(int index, float* matrix, float* position) const;
    virtual bool GetIKBoneMat(int index, float* matrix) const;
    virtual bool GetIKBonePos(int index, float* position) const;
    virtual void SetHeadTarget(unsigned int geom);
    virtual void SetHeadTarget(const float* matrix, const float* position);
    virtual unsigned int GetHeadTarget() const { return 0; }
    virtual void RemoveHeadTarget();
    virtual int HeadBoneIndex() const;
    virtual int NeckBoneIndex() const;
    virtual int PelvisBoneIndex() const;
    virtual int LHandBoneIndex() const;
    virtual int RHandBoneIndex() const;
    virtual int LToeBoneIndex() const;
    virtual int RToeBoneIndex() const;
    virtual unsigned int IKTargetCallBackToId(ZTARGET::CallBack callback) const;
    virtual ZTARGET::CallBack IKTargetIdToCallBack(unsigned int id) const;
    virtual void SetFacingTarget(unsigned int geom, float time, ZTARGET::CallBack callback);
    virtual void RemoveFacingTarget(float time, ZTARGET::CallBack callback);
    virtual void DisableFacing();
    virtual void EnableFacing();
    virtual bool CheckActionQueue(int id) const;
    virtual void AddActionToQueue(ZLnkAction* action);
    virtual ZLnkAction* CreateLnkAction(unsigned int id);
    virtual void RemoveAction(ZLnkAction* action);
    virtual void RemoveAllActions();
    virtual void UpdateAction();
    virtual void CallBackActionTarget();
    virtual bool CallBackActionBone(ZBoneAnim*, float, float, unsigned int);
    virtual void DispatchNextAction();
    int GetGroundIdx();
    void SetGroundMaterial(int material);
    void SetGroundDust(const ZMaterialDesc* material);
    void SetExtendedFootstepRange(bool extend);
    int GetShoeMaterial() const { return m_shoeMaterial; }
    void SetShoeMaterial(int material) { m_shoeMaterial = material; }
    void SetClothesSound(bool enable) { m_clothesSound = enable; }
    virtual SREF PlaySoundFootStep(bool right);
    virtual SREF PlaySoundSpeech(unsigned int wave, unsigned int event, int pitch);
    virtual SREF PlaySoundAtFoot(unsigned int wave);
    virtual bool DisplayGround(bool display);
    virtual bool ShouldEmitFootDust() const;
    virtual void UpdateTargets();
    virtual void ResetTargets();
    virtual void RemoveTargets();

private:
    void BeginHeadTarget(const float* matrix, const float* position, unsigned int geom);
    void UpdateHead();
    void UpdateFacing();
    void EmitFootDustParticle(TIMETYPE time);

protected:
    void UpdateFootDust();

    // Provisional identity. The PS2 debug function is empty.
    void DebugActionQueue();

    // The dispatcher also ORs the raw action ID into this word.
    // The low bit therefore overlaps odd action IDs.
    enum IKFlag
    {
        HeadTarget = 1,
        IKEnabled = 0x20000,
        FacingTarget = 0x200000,
        AimFrozen = 0x400000
    };
    int m_flags;

private:
    AnimHeader* m_turnAround;
    AnimHeader* m_turnPositive;
    AnimHeader* m_turnNegative;
    AnimHeader* m_turnSmallPositive;
    AnimHeader* m_turnSmallNegative;

protected:
    bool m_notifyFootstep;
    unsigned char m_extendedFootstepRange;
    bool m_useToeBones;

private:
    int m_defaultMaterial;
    int m_groundMaterial;
    int m_shoeMaterial;
    int m_lastGroundMaterial;
    SREF m_speech;
    unsigned char m_unknown_0134;

protected:
    bool m_clothesSound;

private:
    bool m_facingDisabled;
    int m_savedFlags;
    REF m_footDust;
    float m_dustInterval;
    TIMETYPE m_nextDust;
    unsigned short m_onAdd;
    unsigned short m_onRemove;

protected:
    unsigned short m_activateObject;
    unsigned short m_cutSequenceEnd;
    REF m_cutSequenceRef;

private:
    ZTARGET m_facing;
    ZTARGET m_head;
    float m_focalHeight;
    LINKREFTAB* m_actions;
    ZActionDispatcher* m_dispatcher;
};
#pragma pack(pop)

inline ZLnkAction* ZIKLNKOBJ::CreateLnkAction(unsigned int)
{
    return 0;
}

inline int ZIKLNKOBJ::GetGroundIdx()
{
    if (m_groundMaterial)
        return m_lastGroundMaterial = m_groundMaterial;
    if (m_lastGroundMaterial)
        return m_lastGroundMaterial;
    return m_defaultMaterial;
}

#endif
