#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\zshotobj.cpp"

#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsbase/eventtype.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "engine/geomsbase/zboneparticle.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsextend/zitem.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysinterface.h"
#include "engine/system/sysmemnew.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/extpolymath_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zprojectmarks.h"
#include "engine/geomsextend/zlnkobj.h"
#include "engine/zstdlib/ccom.h"
#include "engine/geomsextend/zactor.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsextend/hitinfo.h"
#include "engine/geomsextend/bombactors_inline.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/texbase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/geomsbase/zmaterialdescriptor.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/audio/impactsound_inline.h"
#include "engine/audio/soundevent.h"
#include "engine/geomsextend/zplayer.h"

extern bool g_bBomb;

// Field names are provisional. The offsets use the packed Windows layout.
#pragma pack(push, 1)
class ZSHOTOBJ : public ZSTDOBJ
{
public:
    enum { TypeID = 0x200017 };

    ZSHOTOBJ(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZSHOTOBJ();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void ClassInit();
    virtual void ClassFrameUpdate();
    virtual int ClassCommand(unsigned short, void*);
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void Reset();
    virtual void Free();
    virtual void ShotImpact(COLI*);
    virtual void SetTarget(const float*, float, bool);
    virtual void SetShotInfo(REF, REF);
    virtual bool IsHeavyAmmo() const;
    bool CheckHit(float);
    bool CheckIt(float);

    // The earlier ZSHOTOBJ parameters name both groups. Only the
    // first reference is used in the release impact path.
    REF m_impactGroup;
    REF m_bulletHoleGroup;
    float m_velocity;
    float m_distance;
    float m_farRange;
    REF m_owner;
    REF m_weapon;
    REF m_penetrated;
    float m_hitDistance;
    float m_checkedDistance;
    bool m_hasHit;
    COLI* m_collision;
    float m_origin[3];
    float m_pendingDistance;
    unsigned short m_activate;
    unsigned short m_canPenetrate;
    unsigned short m_projectileHit;
    unsigned short m_hitObject;
};
#pragma pack(pop)

__declspec(dllexport) ZGEOMCLASSINFO ZSHOTOBJ_ClassInfo("ZSHOTOBJ", sizeof(ZSHOTOBJ), "ZSTDOBJ", ZSHOTOBJ::TypeID, 0, 0,
    ZGEOMAllocator<ZSHOTOBJ>::AllocOne);
static int g_lNumShots = 0;
__declspec(dllexport) float (__fastcall* DecreaseBloodAmount)(ZSTDOBJ*, float) = 0;

ZSHOTOBJ::ZSHOTOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_activate = REH2_REGISTER_MESSAGE("Activate", 39);
    m_canPenetrate = REH2_REGISTER_MESSAGE("CanPenetrate", 40);
    m_projectileHit = REH2_REGISTER_MESSAGE("ProjectileHit", 41);
    m_hitObject = REH2_REGISTER_MESSAGE("HitObject", 42);
    m_collision = new COLI;
    m_collision->m_bBothSides = true;
    ++g_lNumShots;
}

ZSHOTOBJ::~ZSHOTOBJ()
{
    delete m_collision;
    --g_lNumShots;
}

void ZSHOTOBJ::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    block->Get(&m_impactGroup, 1);
    m_bulletHoleGroup = 0;
    if (block->GetType() == DataTag::GeomRef)
        block->Get(&m_bulletHoleGroup, 1);
    block->NextBlock();
}

void ZSHOTOBJ::CopyData(const ZGEOM* source)
{
    if (source->m_classInfo->Type() == ZSHOTOBJ::TypeID)
    {
        const ZSHOTOBJ* shot = static_cast<const ZSHOTOBJ*>(source);
        m_impactGroup = shot->m_impactGroup;
        m_bulletHoleGroup = shot->m_bulletHoleGroup;
    }
    ZSTDOBJ::CopyData(source);
}

void ZSHOTOBJ::ClassInit()
{
    EnableClassCall(EventType::FrameUpdate, 0);
}

void ZSHOTOBJ::Reset()
{
    m_distance = 0.0f;
    m_weapon = 0;
    m_owner = 0;
    m_penetrated = 0;
    m_hitDistance = 0.0f;
    m_checkedDistance = 0.0f;
    m_hasHit = false;
    m_velocity = 1.0f;
    m_farRange = 20000.0f;
    vcpy(m_origin, m_pBaseGeom->Pos());
    m_pendingDistance = m_velocity * 500.0f;
}

void ZSHOTOBJ::Free()
{
    MakeInactive();
}

bool ZSHOTOBJ::IsHeavyAmmo() const
{
    ZItem* weapon = REH2_RESOLVE_ITEM(m_weapon);
    if (weapon)
    {
        ZItemTemplateWeapon* info = static_cast<ZItemTemplateWeapon*>(weapon->GetItemTemplate());
        if (info)
        {
            ZItemTemplateAmmo* ammo = info->GetAmmoTemplate(0);
            if (ammo)
                return ammo->IsHeavyCaliber();
        }
    }
    return false;
}

void __fastcall BombAll(float* point)
{
    BombActorsAtPoint(point, true, REH2_SOURCE_FILE, 150);
}

static inline void GetImpactMatrix(float* matrix, float* normal, const COLI* hit, ZBaseGeom* surface)
{
    hit->Normal(normal);
    surface->GetRootVect(normal);
    createmat(matrix, normal, 0);
}

static inline void PlaceImpactEffect(ZGEOM* effect, ZGROUP* group, float* matrix, float* position)
{
    group->GetLocalMatPos(matrix, position);
    effect->DuplicateInit(group, matrix, position, 0, 0, 0, true);
}

void ZSHOTOBJ::ShotImpact(COLI* hit)
{
    ZBaseGeom* target = g_pSysInterface->m_engine->GeomRefToBasePtr(hit->ColiRef);
    unsigned int prim = g_pSysInterface->m_renderer->m_collision->GetPrimFromStripUniqueId(&hit->m_HitCache);
    ZTextureBase* texture = g_pSysInterface->m_renderer->m_frame->GetTextureFromPrim(prim);
    ZMaterialDesc* material = 0;
    if (texture)
        material = g_pSysInterface->m_engine->GetMaterialDesc(texture->GetTextureTypeId());
    ZBaseGeom* original = target;
    if (original)
    {
        ZGROUP* parent = static_cast<ZGROUP*>(original->Parent()->m_pExtraGeom);
        if (parent && g_pSysInterface->m_sound)
        {
            float position[3], direction[3];
            vcpy(position, hit->cp);
            parent->GetLocalPoint(position);
            vset(direction, 0.0f, 0.0f, 1.0f);
            int surface = ImpactMaterial(material);
            int bullet = g_pSysInterface->m_sound->FindMaterial("Bullet");
            SREF soundRef = parent->AddSound3d(direction, position, surface, bullet,
                SoundEvent::Impact, m_owner, hit->ColiRef);
            ZSoundObject* sound = REH2_RESOLVE_SOUND(soundRef);
            if (sound)
            {
                REH2_SET_IMPACT_PITCH(sound, 100.0f, 190);
                sound->AddDistDelay(true);
            }
        }
        REF marksRef = ReadSceneCom("rBulletMarks");
        if (marksRef)
        {
            ZBulletMarks* marks = static_cast<ZBulletMarks*>(g_pSysInterface->m_engine->GeomRefToPtr(marksRef));
            if (marks)
            {
                texture = g_pSysInterface->m_renderer->m_frame->GetTextureFromPrim(prim);
                if (texture && texture->GetTextureTypeId() != ZMaterialDesc::Water)
                {
                    ZMaterialDesc* mark = g_pSysInterface->m_engine->GetMaterialDesc(texture->GetTextureTypeId());
                    if (mark)
                    {
                        float size = mark->m_holeSize;
                        marks->CreateBulletMark(hit, mark->m_bulletMark, size);
                    }
                }
            }
        }
    }

    SHitInfo info;
    // The item template field is written only if the weapon resolves.
    info.shot = g_pSysInterface->m_engine->GeomPtrToRef(this);
    info.collision = hit;
    info.source = m_owner;
    ZItem* weapon = REH2_RESOLVE_ITEM(m_weapon);
    if (weapon)
    {
        info.weapon = g_pSysInterface->m_engine->GeomPtrToRef(weapon->GetItemTemplate());
        info.item = m_weapon;
    }
    else
        info.item = 0;
    // Windows assumes a resolved hit here, even after the earlier guard.
    if (target->m_pExtraGeom)
        SendCommand(target->m_pExtraGeom, m_projectileHit, &info);
    ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(m_owner);
    if (owner)
        owner->SendCommand(m_hitObject, hit, 0);
    m_penetrated = hit->ColiRef;
    // The bomb path likewise assumes a valid owner.
    if (g_bBomb && owner->IsDerivedFrom(ZPlayer::TypeID))
        BombAll(info.collision->cp);

    target = g_pSysInterface->m_engine->GeomRefToBasePtr(hit->ColiRef);
    if (!target || (hit->ColiRef && hit->ColiRef == m_owner))
        return;
    bool link = target->IsDerivedFrom(ZLNKOBJ::TypeID);
    if (!g_pSysInterface->m_blood && link)
        return;

    float matrix[9];
    if (material)
    {
        float normal[3], position[3];
        ZGEOM* effect = g_pSysInterface->m_engine->GeomRefToPtr(material->m_debrisEnter);
        ZGROUP* group = target->GetOwner(false);
        if (effect)
        {
            GetImpactMatrix(matrix, normal, hit, original);
            vcpy(position, hit->cp);
            PlaceImpactEffect(effect, group, matrix, position);
        }
        effect = g_pSysInterface->m_engine->GeomRefToPtr(material->m_debrisExit);
        if (effect)
        {
            COLI reverse;
            reverse.m_bBothSides = true;
            vcpy(reverse.ln, hit->ln);
            vsetlen(reverse.ln, 100.0f);
            vadd(reverse.lp, hit->cp, reverse.ln);
            vneg(reverse.ln);
            target->GetLocalVect(reverse.ln);
            target->GetLocalPoint(reverse.lp);
            if (target->m_pExtraGeom && target->m_pExtraGeom->ChkLineColi(&reverse, false))
            {
                vneg(normal, reverse.ln);
                vcpy(position, reverse.cp);
                target->GetRootPoint(position);
                target->GetRootVect(normal);
                createmat(matrix, normal, 0);
                PlaceImpactEffect(effect, group, matrix, position);
            }
        }
    }
    else
    {
        ZGEOM* effect = g_pSysInterface->m_engine->GeomRefToPtr(m_impactGroup);
        float normal[3];
        if (!link && effect)
        {
            GetImpactMatrix(matrix, normal, hit, original);
            float axis[3];
            vcpy(axis, matrix + 3);
            vcpy(matrix + 3, matrix);
            vcpy(matrix, axis);
            vneg(matrix + 6);
            ZGEOM* copy = effect->Duplicate(g_pSysInterface->m_engine->m_pRoot, 0, 0, 0, true);
            if (copy)
            {
                copy->SetMatPos(matrix, hit->cp);
                copy->MakeActive();
                copy->InitAll();
            }
        }
    }
}

static inline bool CheckBloodSplatter(ZBloodSplatters* splat, COLI* hit, COLI* test, ZLNKOBJ* link)
{
    if (!g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        test, GT_StdObjs, GeomCollision::Background, -1, true, false))
        return false;
    float amount = link->GetBoneVolume(link->GetBoneNrFromId((unsigned char)hit->m_BoneId)) * (1.0f / 78.0f);
    if (hit->m_BoneId == BoneId::HEAD)
        amount *= 10.0f;
    if (amount > 100.0f)
        amount = 100.0f;
    else if (amount < 10.0f)
        amount = 10.0f;
    if (!DecreaseBloodAmount || DecreaseBloodAmount(link, amount) > 0.0f)
    {
        float remaining = 1.0f - test->t;
        float strength = (1.0f - remaining * remaining) * (amount - 1.0f) + 1.0f;
        splat->CreateBloodSplatter(test,
            (unsigned int)(int)(g_pSysInterface->FRand(REH2_SOURCE_FILE, 346) * 4.0f), strength, true);
    }
    return true;
}

bool ZSHOTOBJ::CheckHit(float distance)
{
    if (distance == 0.0f)
        return false;
    if (m_distance + distance >= m_checkedDistance)
    {
        struct Ray
        {
            float start[3], end[3];
            float step;
        } ray;
        ray.step = distance;
        if (m_distance + distance > m_farRange)
            ray.step = m_farRange - m_distance;
        vcpy(ray.start, m_origin);
        vcpy(ray.end, ray.start);
        const float& displacement = -ray.step;
        vaddscalar(ray.end, m_pBaseGeom->Mat() + 6, displacement);
        Parent()->GetRootPoint(ray.start);
        Parent()->GetRootPoint(ray.end);
        ZBaseGeom* skip = g_pSysInterface->m_engine->GeomRefToBasePtr(m_penetrated);
        if (skip)
            skip->SetControl(0, GeomCollision::Shot);
        vcpy(m_collision->lp, ray.start);
        vsub(m_collision->ln, ray.end, ray.start);
        m_collision->t = 1.0f;
        m_hasHit = g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
            m_collision, GT_StdObjs, GeomCollision::Shot, -1, true, true);
        if (m_hasHit)
        {
            ZBaseGeom* hit = g_pSysInterface->m_engine->GeomRefToBasePtr(m_collision->ColiRef);
            if (g_pSysInterface->m_engine->GeomRefToBasePtr(m_owner) != hit &&
                hit->IsDerivedFrom(ZLNKOBJ::TypeID) && hit && m_collision->m_BoneId)
            {
                ZLNKOBJ* link = static_cast<ZLNKOBJ*>(hit->m_pExtraGeom);
                float blood = 1.0f;
                if (DecreaseBloodAmount)
                    blood = DecreaseBloodAmount(link, 0.0f);
                ZBloodSpray* spray = ReadSceneGeom<ZBloodSpray>("rBloodSpray");
                if (spray)
                    spray->AddBloodSpray(link, m_collision->m_BoneId, m_collision->ln, blood == 0.0f);
                if (blood != 0.0f)
                {
                    ZBloodSplatters* splat = ReadSceneGeom<ZBloodSplatters>("rBloodSplatters");
                    if (splat)
                    {
                        COLI test;
                        vcpy(test.lp, m_collision->cp);
                        vsub(test.ln, ray.end, ray.start);
                        vscalar(test.ln, 350.0 / vlen(test.ln));
                        if (!CheckBloodSplatter(splat, m_collision, &test, link))
                        {
                            vcpy(test.lp, m_collision->cp);
                            vsub(test.ln, ray.end, ray.start);
                            vscalar(test.ln, 350.0 / vlen(test.ln));
                            test.ln[1] -= 100.0;
                            CheckBloodSplatter(splat, m_collision, &test, link);
                        }
                    }
                }
            }
            if (m_collision->t == 0.0f)
            {
                m_farRange = 0.0f;
                if (skip)
                    skip->SetControl(GeomCollision::Shot, 0);
                m_penetrated = 0;
                return false;
            }
            vaddscalar(m_origin, m_pBaseGeom->Mat() + 6, -ray.step * m_collision->t);
            m_hitDistance = m_distance + ray.step * m_collision->t;
        }
        else
            vaddscalar(m_origin, m_pBaseGeom->Mat() + 6, displacement);
        if (skip)
            skip->SetControl(GeomCollision::Shot, 0);
        m_penetrated = 0;
        m_checkedDistance = m_distance + ray.step;
    }
    if (!m_hasHit)
        return false;
    if (m_distance + distance < m_hitDistance)
        return false;
    m_checkedDistance = m_hitDistance;
    return true;
}

bool ZSHOTOBJ::CheckIt(float distance)
{
    bool stop = false;
    int hits = 0;
    while (distance != 0.0f)
    {
        bool hit = CheckHit(distance);
        if (hit && !g_pSysInterface->m_engine->GeomRefToBasePtr(m_collision->ColiRef))
        {
            m_checkedDistance = m_distance;
            hit = CheckHit(distance);
        }
        if (hit)
        {
            if (++hits > 4)
            {
                stop = true;
                break;
            }
            COLI* collision = m_collision;
            ZBaseGeom* base = g_pSysInterface->m_engine->GeomRefToBasePtr(collision->ColiRef);
            SPenetrationQuery data;
            data.weapon = g_pSysInterface->m_engine->GeomRefToPtr(m_weapon);
            data.allowed = false;
            if (data.weapon)
            {
                if (base->Control() & GeomCollision::Coli3)
                    data.allowed = true;
                else if (base->m_pExtraGeom)
                    SendCommand(base->m_pExtraGeom, m_canPenetrate, &data);
            }
            bool penetrate = data.allowed;
            if (penetrate)
            {
                m_penetrated = collision->ColiRef;
                float offset = m_hitDistance - m_distance + 1.0f;
                float position[3];
                vaddscalar(position, m_pBaseGeom->Pos(), m_pBaseGeom->Mat() + 6, -offset);
                SetPos(position);
                distance -= offset;
                m_distance = m_hitDistance;
            }
            ShotImpact(collision);
            if (!penetrate)
            {
                distance = 0.0f;
                stop = true;
            }
        }
        else
        {
            m_distance += distance;
            distance = 0.0f;
        }
    }
    return stop;
}

void ZSHOTOBJ::ClassFrameUpdate()
{
    float time = g_pSysInterface->m_frameDelta;
    float distance;
    float moved = time * (m_velocity * 100.0f) + m_pendingDistance;
    if (moved < m_velocity * 10.0f)
    {
        m_pendingDistance = moved;
        distance = 0.0f;
    }
    else
    {
        distance = moved;
        m_pendingDistance = 0.0f;
    }

    bool hit = CheckIt(distance);
    if (m_distance > m_farRange || hit)
        Free();
    else
    {
        float position[3];
        vaddscalar(position, m_pBaseGeom->Pos(), m_pBaseGeom->Mat() + 6, -time * (m_velocity * 100.0f));
        SetPos(position);
    }
}

int ZSHOTOBJ::ClassCommand(unsigned short command, void* data)
{
    if (command == m_activate)
    {
        Reset();
        ZItemWeapon* weapon = static_cast<ZItemWeapon*>(data);
        ZItemTemplateWeapon* info = weapon->GetWeaponTemplate();
        SetShotInfo(g_pSysInterface->m_engine->GeomPtrToRef(weapon), g_pSysInterface->m_engine->GeomPtrToRef(weapon->GetItemOwner()));
        m_velocity = info->GetMuzzleVelocity() * 0.01f;
        m_farRange = info->GetFarRange();
        float target[3];
        if (weapon->GetTarget(target))
            SetTarget(target, weapon->GetPrecisionDegrees(), info->HasSniperMode());
        ClassFrameUpdate();
    }
    return 0;
}

bool ZSHOTOBJ::Save(ZSaveGame* game)
{
    ZSTDOBJ::Save(game);
    game->Add(&m_velocity, 4);
    game->Add(&m_distance, 4);
    game->Add(&m_owner, 4);
    game->Add(&m_weapon, 4);
    game->Add(&m_penetrated, 4);
    return true;
}

bool ZSHOTOBJ::Load(ZLoadGame* game)
{
    ZSTDOBJ::Load(game);
    game->Get(&m_velocity, 4);
    game->Get(&m_distance, 4);
    game->Get(&m_owner, 4);
    game->Get(&m_weapon, 4);
    game->Get(&m_penetrated, 4);
    m_hitDistance = 0.0f;
    m_checkedDistance = 0.0f;
    return true;
}

void ZSHOTOBJ::SetShotInfo(REF weapon, REF owner)
{
    m_weapon = weapon;
    m_owner = owner;
}

void ZSHOTOBJ::SetTarget(const float* target, float precision, bool sniper)
{
    float position[3] = { 0, 0, 0 };
    GetRootPoint(position);
    float direction[3];
    vsub(direction, target, position);
    Parent()->GetLocalPoint(direction);
    vnorm(direction);
    vneg(direction);
    float matrix[9];
    createmat(matrix, direction, 0);
    float axis[3];
    vcpy(axis, matrix + 6);
    vcpy(matrix + 6, matrix);
    vcpy(matrix, axis);
    vcpy(axis, matrix);
    vcpy(matrix, matrix + 3);
    vcpy(matrix + 3, axis);
    float rotation[9];
    mreset(rotation);
    mrotaxis(precision * g_pSysInterface->FRand1(REH2_SOURCE_FILE, 673),
        matrix[0], matrix[1], matrix[2], rotation);
    mmmul(matrix, rotation);
    mreset(rotation);
    mrotaxis(precision * g_pSysInterface->FRand1(REH2_SOURCE_FILE, 676),
        matrix[3], matrix[4], matrix[5], rotation);
    mmmul(matrix, rotation);
    SetMat(matrix);
}
