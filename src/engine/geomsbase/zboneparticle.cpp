#include "zboneparticle.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/system/module_debug.h"
#include "engine/geomsextend/zlnkobj.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/drawing/renderbase.h"

ZBoneParticle::ZBoneParticle(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
}

ZBoneParticle::~ZBoneParticle()
{
}

bool ZBoneParticle::Load(ZLoadGame* game)
{
    if (!ZSTDOBJ::Load(game))
        return false;
    ClassInit();
    return true;
}

void ZBoneParticle::SaveCleanup(bool before)
{
    if (before)
    {
        for (unsigned int i = 0; i < m_groupCount; ++i)
        {
            Group* group = m_groups[i];
            ZLNKOBJ* link = static_cast<ZLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(group->link));
            if (link)
                link->DetachBaseGeomFromBone(m_pBaseGeom, group->bone);
        }
    }
    else
    {
        for (unsigned int i = 0; i < m_groupCount; ++i)
        {
            Group* group = m_groups[i];
            ZLNKOBJ* link = static_cast<ZLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(group->link));
            if (link)
                link->AttachBaseGeomToBone(m_pBaseGeom, group->bone, 0, 0);
        }
    }
}

void ZBoneParticle::ClassInit()
{
}

void ZBoneParticle::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    block->Get(&m_primitive, 1);
    block->NextBlock();
}

unsigned int ZBoneParticle::FindParticles(ZBaseGeom* base, unsigned int bone)
{
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(base);
    for (unsigned int i = 0; i < m_groupCount; ++i)
        if (ref == m_groups[i]->link && bone == m_groups[i]->bone)
            return i;
    return -1;
}

void ZBoneParticle::OwnerDraw(ZBaseGeom* owner, unsigned int id, ZRender* render, ZCAMERA* camera,
    const float* matrix, const float* position, const void*)
{
    unsigned int index = FindParticles(owner, id);
    if (index != -1)
        RenderParticleGroup(index, owner, render, camera, matrix, position);
}

void ZBoneParticle::RemoveParticles(unsigned int index)
{
    Group* group = m_groups[index];
    ZLNKOBJ* link = static_cast<ZLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(group->link));
    if (link)
        link->DetachBaseGeomFromBone(m_pBaseGeom, group->bone);
    group->link = 0;
    --m_groupCount;
    m_groups[index] = m_groups[m_groupCount];
    m_groups[m_groupCount] = group;
}

__declspec(dllexport) ZGEOMCLASSINFO ZBreath_ClassInfo("ZBreath", sizeof(ZBreath), "ZSTDOBJ", 0x2000ec, 0, 0,
    ZGEOMAllocator<ZBreath>::AllocOne);

ZBreath::ZBreath(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZBoneParticle(info, name, base)
{
}

ZBreath::~ZBreath()
{
}

void ZBreath::ClassInit()
{
    ZBaseGeom* base = m_pBaseGeom;
    SetSceneGeomRef("rBreath", base);
    SetupGroups(m_order, m_storage, m_sprites, m_particles, 8, 8);
    m_time = TIMETYPE();
}

#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsbase\\zboneparticle.cpp"

static inline void ParticleOrigin(ZCAMERA* camera, const float* matrix, const float* position,
    float* offset, float* transform)
{
    vset(offset, 15.0f, 0.0f, 4.0f);
    mreset(transform);
    vmmul(offset, matrix);
    vadd(offset, position);
    vcpy(transform, matrix);
    camera->GetRootMatPos(transform, offset);
}

template<class Group>
static inline void RemoveParticle(Group* group, unsigned int i)
{
    --group->sprites.lNumSprites;
    group->sprites.pSprites[i] = group->sprites.pSprites[group->sprites.lNumSprites];
    group->particles[i] = group->particles[group->sprites.lNumSprites];
}

void ZBreath::RenderParticleGroup(unsigned int index, ZBaseGeom*, ZRender* render, ZCAMERA* camera,
    const float* matrix, const float* position)
{
    if (!camera)
        return;
    float offset[3], transform[9];
    ParticleOrigin(camera, matrix, position, offset, transform);
    Group* group = m_groups[index];
    while (group->count)
    {
        --group->count;
        if (group->sprites.lNumSprites > 4)
            continue;
        unsigned int first = group->sprites.lNumSprites;
        group->sprites.lNumSprites += 4;
        float z = 0.0f;
        if (g_pSysInterface->FRand(REH2_SOURCE_FILE, 137) > 0.25)
            z = -0.25f;
        float x = g_pSysInterface->FRand(REH2_SOURCE_FILE, 138);
        group->start = g_pSysInterface->m_frameTime;
        for (unsigned int i = first; i < first + 4; ++i)
        {
            vcpy(group->particles[i].origin, offset);
            group->particles[i].age = 0;
            group->sprites.pSprites[i].fAngle = 0.0f;
            float size = g_pSysInterface->FRand(REH2_SOURCE_FILE, 144);
            size += 0.1f;
            group->sprites.pSprites[i].fScale = size;
            vset(group->sprites.pSprites[i].p, 0.0f, 0.0f, 0.0f);
            group->particles[i].lifetime = 63.0f;
            group->particles[i].growth = float(g_pSysInterface->FRand(REH2_SOURCE_FILE, 147) * 0.25) + 0.25;
            float* velocity = group->particles[i].velocity;
            vset(velocity,
                g_pSysInterface->FRand(REH2_SOURCE_FILE, 151) * 1.5 + x,
                (g_pSysInterface->FRand(REH2_SOURCE_FILE, 152) * 2.0 - 1.0) * 0.0625,
                (g_pSysInterface->FRand(REH2_SOURCE_FILE, 153) * 2.0 - 1.0) * 0.125 + z);
            vmmul(velocity, matrix);
            camera->GetRootVect(velocity);
            vcpy(group->particles[i].position, offset);
        }
    }

    if (!group->sprites.lNumSprites)
        RemoveParticles(index);
    float frontPosition[3], backPosition[3];
    float frontMat[9], backMat[9];
    vset(frontPosition, 0.0f, 0.0f, 10.0f);
    mreset(frontMat);
    vmmul(frontPosition, matrix);
    vadd(frontPosition, position);
    vcpy(frontMat, matrix);
    camera->GetRootMatPos(frontMat, frontPosition);
    vset(backPosition, 0.0f, 0.0f, -50.0f);
    mreset(backMat);
    vmmul(backPosition, matrix);
    vadd(backPosition, position);
    vcpy(backMat, matrix);
    camera->GetRootMatPos(backMat, backPosition);

    float elapsed = AsSeconds(m_time + g_pSysInterface->m_frameDelta * 30.0f);
    float acceleration = (elapsed + 1.0) * elapsed * 0.5;
    if (acceleration < 1.0)
        acceleration = elapsed;
    m_time = TIMETYPE::FromSeconds(elapsed - (int)elapsed);
    for (unsigned int i = 0; i < group->sprites.lNumSprites; ++i)
    {
        if (group->particles[i].age == 1)
        {
            float delta[3];
            vsub(delta, offset, group->particles[i].origin);
            vadd(group->particles[i].velocity, delta);
            vadd(group->particles[i].position, delta);
        }
        ++group->particles[i].age;
        if (group->particles[i].lifetime <= 0.0f)
        {
            RemoveParticle(group, i);
            --i;
            continue;
        }
        Particle* particle = &group->particles[i];
        unsigned int opacity = (int)particle->lifetime;
        group->sprites.pSprites[i].fScale += elapsed * particle->growth;
        group->sprites.pSprites[i].lColor = (opacity << 26) | 0xffffff;
        for (int j = 1; j <= (int)elapsed; ++j)
        {
            group->particles[i].position[0] += group->particles[i].velocity[0];
            group->particles[i].velocity[0] *= 0.85f;
            group->particles[i].position[2] += group->particles[i].velocity[2];
            group->particles[i].velocity[2] *= 0.85f;
        }
        group->particles[i].velocity[1] += acceleration * 0.0125;
        group->particles[i].position[1] += group->particles[i].velocity[1];
        if (group->particles[i].age > 2)
        {
            float delta[3];
            vsub(delta, backPosition, group->particles[i].position);
            float length = vlen(delta);
            if (length < 50.0f)
            {
                vscalar(delta, (51.0f - length) / 50.0f);
                vsub(group->particles[i].position, delta);
            }
            vsub(delta, frontPosition, group->particles[i].position);
            length = vlen(delta);
            if (length < 13.0f)
            {
                vscalar(delta, (13.1f - length) / 13.0f);
                vsub(group->particles[i].position, delta);
            }
        }
        vcpy(group->sprites.pSprites[i].p, group->particles[i].position);
        group->particles[i].lifetime -= elapsed;
    }
    float center[3], mat[9], pos[3];
    vset(center, 0.0f, 0.0f, 0.0f);
    mreset(mat);
    vset(pos, 0.0f, 0.0f, 0.0f);
    camera->GetLocalMatPos(mat, pos);
    render->DrawSpriteArray(m_primitive, mat, pos, center, 1.0e10f, &group->sprites);
}

void ZBreath::AddBreath(ZLNKOBJ* link)
{
    TIMETYPE now = g_pSysInterface->m_frameTime;
    Group* group;
    for (unsigned int i = 0; i < m_groupCount; ++i)
    {
        group = m_groups[i];
        if ((now - group->start).secs > 0x888)
            RemoveParticles(i);
    }
    m_pBaseGeom->SetOwnerDraw(true);
    if (FindParticles(link->m_pBaseGeom, 23) == -1)
    {
        if (m_groupCount == 8 || !link->AttachBaseGeomToBone(m_pBaseGeom, BoneId::HEAD, 0, 0))
            return;
        unsigned int index = m_groupCount++;
        group = m_groups[index];
        group->link = g_pSysInterface->m_engine->GeomPtrToRef(link);
        group->bone = 23;
        group->count = 0;
        group->start = g_pSysInterface->m_frameTime;
    }
    // A successful lookup retains the last group visited by the loop.
    // The Windows and PS2 paths both increment it without re-indexing.
    ++group->count;
}

__declspec(dllexport) ZGEOMCLASSINFO ZBloodSpray_ClassInfo("ZBloodSpray", sizeof(ZBloodSpray), "ZSTDOBJ", 0x2000ed, 0, 0,
    ZGEOMAllocator<ZBloodSpray>::AllocOne);

ZBloodSpray::ZBloodSpray(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZBoneParticle(info, name, base)
{
}

ZBloodSpray::~ZBloodSpray()
{
}

void ZBloodSpray::ClassInit()
{
    ZBaseGeom* base = m_pBaseGeom;
    SetSceneGeomRef("rBloodSpray", base);
    SetupGroups(m_order, m_storage, m_sprites, m_particles, 4, 12);
    m_time = TIMETYPE();
}

static inline float SprayVelocity(int line)
{
    float value = g_pSysInterface->FRand(REH2_SOURCE_FILE, line) * 2.0f;
    value -= 1.0f;
    value *= 2.0f;
    return value;
}

void ZBloodSpray::RenderParticleGroup(unsigned int index, ZBaseGeom*, ZRender* render, ZCAMERA* camera,
    const float* matrix, const float* position)
{
    if (!camera)
        return;
    float offset[3], transform[9];
    ParticleOrigin(camera, matrix, position, offset, transform);
    Group* group = m_groups[index];
    while (group->count)
    {
        --group->count;
        if (group->sprites.lNumSprites > 6)
            continue;
        if (vlen(m_ray[index].directions[group->count]) > 2.0f)
            ModuleDebugBreak();
        vscalar(m_ray[index].directions[group->count], 32.0f);
        unsigned int first = group->sprites.lNumSprites;
        group->last = TIMETYPE();
        group->sprites.lNumSprites += 6;
        group->start = g_pSysInterface->m_frameTime;
        for (unsigned int i = first; i < first + 6; ++i)
        {
            vcpy(group->particles[i].origin, offset);
            group->particles[i].age = 0;
            group->sprites.pSprites[i].fAngle = 0.0f;
            group->sprites.pSprites[i].fScale = g_pSysInterface->FRand(REH2_SOURCE_FILE, 319) * 4.0f + 12.0f;
            vset(group->sprites.pSprites[i].p, 0.0f, 0.0f, 0.0f);
            group->particles[i].lifetime = m_scale[index] * 15.0f;
            if (m_flag[index])
                group->particles[i].lifetime *= 0.5;
            if (group->particles[i].lifetime < 4.0f)
                group->particles[i].lifetime = 4.0f;
            group->particles[i].growth = g_pSysInterface->FRand(REH2_SOURCE_FILE, 324) * 0.5f + 3.0f;
            float duration = group->particles[i].growth;
            group->particles[i].growth = duration * m_scale[index];
            float* velocity = group->particles[i].velocity;
            vset(velocity, SprayVelocity(329), SprayVelocity(330), SprayVelocity(331));
            vadd(velocity, m_ray[index].directions[group->count]);
            if (i < first + 2)
            {
                velocity[0] *= -0.5f;
                velocity[1] *= -0.5f;
                velocity[2] *= -0.5f;
            }
            vcpy(group->particles[i].position, offset);
        }
    }

    if (!group->sprites.lNumSprites)
        return;
    float elapsed = AsSeconds(m_time + g_pSysInterface->m_frameDelta * 30.0f);
    m_time = TIMETYPE::FromSeconds(elapsed - (int)elapsed);
    for (unsigned int i = 0; i < group->sprites.lNumSprites; ++i)
    {
        if (group->particles[i].lifetime <= 0.0f)
        {
            RemoveParticle(group, i);
            --i;
            continue;
        }
        Particle* particle = &group->particles[i];
        int opacity = (int)particle->lifetime;
        group->sprites.pSprites[i].fScale += elapsed * particle->growth;
        group->sprites.pSprites[i].lColor = (opacity << 28) | 0xffffff;
        for (int j = 1; j <= (int)elapsed; ++j)
        {
            group->particles[i].position[0] += group->particles[i].velocity[0];
            group->particles[i].velocity[0] *= 0.85f;
            group->particles[i].position[1] += group->particles[i].velocity[1];
            group->particles[i].velocity[1] *= 0.85f;
            group->particles[i].position[2] += group->particles[i].velocity[2];
            group->particles[i].velocity[2] *= 0.85f;
        }
        vcpy(group->sprites.pSprites[i].p, group->particles[i].position);
        group->particles[i].lifetime -= elapsed;
    }
    float center[3], mat[9], pos[3];
    vset(center, 0.0f, 0.0f, 0.0f);
    mreset(mat);
    vset(pos, 0.0f, 0.0f, 0.0f);
    camera->GetLocalMatPos(mat, pos);
    render->DrawSpriteArray(m_primitive, mat, pos, center, 1.0e10f, &group->sprites);
}

inline void ZBloodSpray::RemoveOldSprays()
{
    TIMETYPE now = g_pSysInterface->m_frameTime;
    for (unsigned int i = 0; i < m_groupCount; ++i)
    {
        Group* group = m_groups[i];
        if ((now - group->start).secs > 0x222 || (group->last.secs && now.secs != group->last.secs))
        {
            float scale = m_scale[i];
            m_scale[i] = m_scale[m_groupCount - 1];
            m_scale[m_groupCount - 1] = scale;
            bool flag = m_flag[i];
            m_flag[i] = m_flag[m_groupCount - 1];
            m_flag[m_groupCount - 1] = flag;
            Ray ray = m_ray[i];
            m_ray[i] = m_ray[m_groupCount - 1];
            m_ray[m_groupCount - 1] = ray;
            RemoveParticles(i);
        }
    }
}

inline void ZBloodSpray::StartSprayGroup(Group* group, ZLNKOBJ* link, unsigned int bone)
{
    group->link = g_pSysInterface->m_engine->GeomPtrToRef(link);
    group->bone = bone;
    group->count = 0;
}

void ZBloodSpray::AddBloodSpray(ZLNKOBJ* link, const float* position, const float* direction, bool disabled)
{
    if (!g_pSysInterface->m_blood || disabled)
        return;

    RemoveOldSprays();
    Group* group;
    m_pBaseGeom->SetOwnerDraw(true);
    ZBaseGeom* base = link->m_pBaseGeom;
    unsigned int index = FindParticles(base, 1);
    if (index == -1)
    {
        if (m_groupCount == 4)
            return;
        ZBaseGeom* owner = m_pBaseGeom;
        if (!link->AttachBaseGeomToBone(owner, BoneId::GROUND, 0, 0))
            return;
        index = m_groupCount++;
        group = m_groups[index];
        StartSprayGroup(group, link, 1);
        group->start = g_pSysInterface->m_frameTime;
        group->last = g_pSysInterface->m_frameTime;
        m_flag[index] = false;
    }
    else
        group = m_groups[index];

    unsigned int start = group->sprites.lNumSprites;
    if (start > 6)
        return;
    group->last = TIMETYPE();
    group->sprites.lNumSprites += 6;
    group->start = g_pSysInterface->m_frameTime;
    float p[3];
    vcpy(p, position);
    p[1] -= 75.0f;
    {
        // Both targets calculate this temporary but use the unscaled direction below.
        float velocity[3];
        vscalar(velocity, direction, 32.0f);
    }
    for (unsigned int j = start; j < start + 6; ++j)
    {
        group->particles[j].age = 0;
        group->sprites.pSprites[j].fAngle = 0.0f;
        double scale = g_pSysInterface->FRand(REH2_SOURCE_FILE, 441) * 8.0;
        group->sprites.pSprites[j].fScale = scale + 8.0;
        vset(group->sprites.pSprites[j].p, 0, 0, 0);
        group->particles[j].lifetime = 15.0f;
        if (group->particles[j].lifetime < 4.0f)
            group->particles[j].lifetime = 4.0f;
        group->particles[j].growth = g_pSysInterface->FRand(REH2_SOURCE_FILE, 446) * 0.5 + 2.5;
        float* v = group->particles[j].velocity;
        vset(v,
            (g_pSysInterface->FRand(REH2_SOURCE_FILE, 451) * 2.0 - 1.0) * 2.0,
            (g_pSysInterface->FRand(REH2_SOURCE_FILE, 452) * 2.0 - 1.0) * 2.0,
            (g_pSysInterface->FRand(REH2_SOURCE_FILE, 453) * 2.0 - 1.0) * 2.0);
        vadd(v, direction);
        v[1] += 10.0f;
        p[1] += 5.0f;
        // The original repeats the position store through a fresh particle pointer.
        vcpy(group->particles[j].position, p);
        vcpy(group->particles[j].position, p);
    }
}

void ZBloodSpray::AddBloodSpray(ZLNKOBJ* link, unsigned int bone, float* direction, bool disabled)
{
    if (!g_pSysInterface->m_blood || disabled)
        return;

    RemoveOldSprays();
    Group* group;
    m_pBaseGeom->SetOwnerDraw(true);
    ZBaseGeom* base = link->m_pBaseGeom;
    unsigned int index = FindParticles(base, bone);
    if (index == -1)
    {
        if (m_groupCount == 4)
            return;
        ZBaseGeom* owner = m_pBaseGeom;
        if (!link->AttachBaseGeomToBone(owner, bone, 0, 0))
            return;
        index = m_groupCount++;
        group = m_groups[index];
        StartSprayGroup(group, link, bone);
        group->start = g_pSysInterface->m_frameTime;
        group->last = g_pSysInterface->m_frameTime;
        m_scale[index] = link->GetBoneVolume(link->GetBoneNrFromId(bone));
        if (bone == 23)
            m_scale[index] *= 10.0f;
        m_scale[index] *= 0.002f;
        if (m_scale[index] > 1.0f)
            m_scale[index] = 1.0f;
        m_flag[index] = false;
    }
    else
        group = m_groups[index];
    if (group->count == 2)
        return;
    vnorm(m_ray[index].directions[group->count], direction);
    if (vlen(m_ray[index].directions[group->count]) > 2.0f)
        ModuleDebugBreak();
    ++group->count;
}

__declspec(dllexport) ZGEOMCLASSINFO ZMotionBlur_ClassInfo("ZMotionBlur", sizeof(ZMotionBlur), "ZSTDOBJ", 0x2000f4, 0, 0,
    ZGEOMAllocator<ZMotionBlur>::AllocOne);

ZMotionBlur::ZMotionBlur(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_count = 0;
    for (unsigned int i = 0; i < Capacity; ++i)
        m_order[i] = &m_storage[i];
}

ZMotionBlur::~ZMotionBlur()
{
}

bool ZMotionBlur::Load(ZLoadGame* game)
{
    if (!ZSTDOBJ::Load(game))
        return false;
    ClassInit();
    return true;
}

void ZMotionBlur::ClassInit()
{
    m_pBaseGeom->SetOwnerDraw(true);
}

void ZMotionBlur::SaveCleanup(bool)
{
}

void ZMotionBlur::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    block->Get(m_prim, Capacity);
    block->NextBlock();
}

inline void ZMotionBlur::DrawObject(Object* object, ZRender* render, const float* matrix,
    const float* position, bool primitive)
{
    if (!object)
        return;
    if (!object->first)
    {
        unsigned int count = (int)(vdist(position, object->position) * 0.25f + 1.0f);
        float step = 1.0f / count;
        float factor = 1.0f;
        if (count > Capacity)
            count = Capacity;
        for (unsigned int i = 0; i < count; ++i)
        {
            float pos[3], mat[9];
            vpul(pos, object->position, position, factor);
            mpul(mat, object->matrix, matrix, factor);
            if (primitive)
            {
                float radius = m_pBaseGeom->GetRadius();
                render->DrawPrim(m_prim[i], mat, pos,
                    m_pBaseGeom->Cen(), radius);
            }
            else
                render->DrawBaseGeom(m_pBaseGeom, mat, pos);
            factor -= step;
        }
    }
    object->first = false;
    mcpy(object->matrix, matrix);
    vcpy(object->position, position);
}

void ZMotionBlur::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (!camera)
        return;
    ZBaseGeom* geometry = m_pBaseGeom;
    Object* object = GetObject(geometry, 0);
    DrawObject(object, render, matrix, position, false);
}

void ZMotionBlur::OwnerDraw(ZBaseGeom* owner, unsigned int id, ZRender* render, ZCAMERA* camera,
    const float* matrix, const float* position, const void*)
{
    if (!camera)
        return;
    Object* object = GetObject(owner, id);
    DrawObject(object, render, matrix, position, true);
}

ZMotionBlur::Object* ZMotionBlur::GetObject(ZBaseGeom* base, unsigned int id)
{
    TIMETYPE now = g_pSysInterface->m_preFrameTime;
    Object* object;
    unsigned int i = 0;
    while (i < m_count)
    {
        object = m_order[i];
        if (object->geometry == base && object->id == id)
            goto found;
        if ((now - object->time).secs > 0x100)
        {
            if (i != --m_count)
            {
                // Both targets swap the pointer-sized words with three XORs.
                unsigned int* order = reinterpret_cast<unsigned int*>(m_order);
                order[i] ^= order[m_count];
                order[m_count] ^= order[i];
                order[i] ^= order[m_count];
            }
        }
        else
            ++i;
    }
    if (m_count == Capacity)
        return 0;
    object = m_order[m_count++];
    object->geometry = base;
    object->id = id;
    object->first = true;
found:
    object->time = g_pSysInterface->m_frameTime;
    return object;
}

char* pBreathParameters =
    "@int PreCalcPrim;";

char* pBloodSprayParameters =
    "@int PreCalcPrim;";

char* pMotionBlurParameters =
    "@int PreCalcPrim[16];";
