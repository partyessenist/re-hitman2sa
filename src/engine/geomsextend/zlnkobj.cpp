#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\zlnkobj.cpp"

#include "zlnkobj.h"
#include "engine/geomsbase/eventtype.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/zbasegeom_prim.h"
#include "engine/geomsbase/zgroup_inline.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/timetype_math.inl"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/chunk.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/drawing/zbonemodifybase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/system/_wintel/sysinterfacewintel.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_x87.h"
#include "engine/geomsextend/zlnkobj_inline.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsextend/zbonemotion.h"
#include "engine/drawing/zbone_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/zstdlib/zstring.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/module_debug.h"
#include <stddef.h>
#include <string.h>
#include "engine/geomsextend/ziklnkobj.h"
#include "engine/geomsextend/zactor.h"

__declspec(dllexport) ZGEOMCLASSINFO ZLNKOBJ_ClassInfo("ZLNKOBJ", sizeof(ZLNKOBJ), "ZSTDOBJ", ZLNKOBJ::TypeID, 0, 0,
    ZGEOMAllocator<ZLNKOBJ>::AllocOne);

void ZBoneAnim::Create(ZLNKOBJ* owner, const char* name)
{
    m_control = 0;
    m_previousSampleFrame = 0.0f;
    m_playbackFrame = 0;
    m_sampleFrame = 0;
    m_endFrame = 0;
    m_frames = 0;
    m_inverseFrames = 0;
    m_startTime = TIMETYPE();
    m_animID = g_pSysInterface->m_engine->GetNextAnimId();
    m_owner = owner;
    m_lastCallbackFrame = -1.0f;
    m_callbacks = 0;
    m_activeBones = 0;
    m_header = 0;
    strcpy(m_name, name);
    vset(m_cycleDist, 0.0f, 0.0f, 0.0f);
}

bool ZBoneAnim::Save(ZSaveGame* game)
{
    game->Add(this, offsetof(ZBoneAnim, m_callbacks));
    game->AddSafePointer(m_header);
    game->AddSafePointer(m_deltas);
    if (m_callbacks)
    {
        *game << static_cast<unsigned int>(m_callbacks->Count());
        if (m_callbacks)
        {
            RefRun run;
            m_callbacks->RunInitNxtRef(&run);
            CallBack* item;
            while ((item = reinterpret_cast<CallBack*>(m_callbacks->RunNxtRefPtr(&run))) != 0)
            {
                float time = m_callbacks->GetSort(&item->data);
                *game << time;
                // Save writes the flag first. Both versions read the data word first in Load.
                *game << item->always;
                *game << item->data;
                unsigned int id = 0;
                if (item->function)
                    id = m_owner->BoneAnimCallBackToId(item->function);
                *game << id;
            }
        }
    }
    else
        *game << 0u;
    return true;
}

// AddSort returns the payload after the reference word. The callback
// uses that word for its unsigned argument.
inline ZBoneAnim::CallBack* ZBoneAnim::InsertCallBack(float time)
{
    REF* payload = m_callbacks->AddSort(0, time, 0);
    return reinterpret_cast<CallBack*>(payload - 1);
}

bool ZBoneAnim::Load(ZLoadGame* game)
{
    game->Get(this, offsetof(ZBoneAnim, m_callbacks));
    m_header = static_cast<AnimHeader*>(game->GetSafePointer());
    m_deltas = static_cast<ZDeltaBone*>(game->GetSafePointer());
    unsigned int count;
    *game >> count;
    if (count)
    {
        m_callbacks = new LINKSORTREFTAB(32, sizeof(CallBack) / sizeof(unsigned int));
        for (unsigned int i = 0; i != count; ++i)
        {
            float time;
            *game >> time;
            CallBack* item = InsertCallBack(time);
            *game >> item->data;
            *game >> item->always;
            unsigned int id;
            *game >> id;
            if (id)
                item->function = m_owner->BoneAnimIdToCallBack(id);
            else
                item->function = 0;
        }
    }
    else
        m_callbacks = 0;
    return true;
}

// The allocation has a VC6 exception cleanup in both earlier methods.
// VC6 keeps a separate call if this body is put in an inline helper.
#define DEFINE_BONE_CALLBACK(method, flag) \
void ZBoneAnim::method(float time, ZLNKOBJ::BoneAnimCallBack callback, unsigned int data) \
{ \
    if (!m_callbacks) \
        m_callbacks = new LINKSORTREFTAB(32, sizeof(CallBack) / sizeof(unsigned int)); \
    CallBack* item = InsertCallBack(time); \
    item->data = data; \
    item->always = flag; \
    item->function = callback; \
}

inline DEFINE_BONE_CALLBACK(AddCallBack, 0)
DEFINE_BONE_CALLBACK(AddCallBackAlways, 1)
#undef DEFINE_BONE_CALLBACK

void ZBoneAnim::Destroy(bool notify)
{
    if (m_callbacks)
    {
        if (notify)
        {
            RefRun run;
            m_callbacks->RunInitNxtRef(&run);
            CallBack* item;
            while ((item = reinterpret_cast<CallBack*>(m_callbacks->RunNxtRefPtr(&run))) != 0)
            {
                float time = m_callbacks->GetSort(&item->data);
                if (item->always)
                    (m_owner->*item->function)(this, time, -1.0f, 0);
            }
        }
        delete m_callbacks;
        m_callbacks = 0;
    }
}

void ZBoneAnim::UpdateCallBacks(float time)
{
    if (!m_callbacks || m_lastCallbackFrame == time)
        return;
    m_lastCallbackFrame = time;
    while (m_callbacks->Count())
    {
        if (m_callbacks)
        {
            RefRun run;
            m_callbacks->RunInitNxtRef(&run);
            CallBack* item;
            while ((item = reinterpret_cast<CallBack*>(m_callbacks->RunNxtRefPtr(&run))) != 0)
            {
                float start = m_callbacks->GetSort(&item->data);
                if (start > time)
                    return;
                m_callbacks->RunDelRef(&run);
                if (!(m_owner->*item->function)(this, start, time, item->data))
                {
                    ModuleDebugBreak();
                    m_callbacks->SetSortNr(reinterpret_cast<REF*>(item), time + m_frames);
                    break;
                }
                if (!m_callbacks)
                    return;
            }
        }
    }
    if (!m_callbacks->Count())
    {
        delete m_callbacks;
        m_callbacks = 0;
    }
}

ZLNKOBJ::ZLNKOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_savedAnimFile = 0;
    m_savedExAnimFile = 0;
    m_animFile = 0;
    m_exAnimFile = 0;
    m_deltas = 0;
    m_exDeltas = 0;
    m_anims = 0;
    m_cutSequence = false;
    m_boneCount = 0;
    m_meshName = 0;
    m_blood = 0;
    m_animSound = 0;
    m_animSoundAllLevels = 0;
    m_startSoundMessage = REH2_REGISTER_MESSAGE("MSG_ANIMSOUNDSTART", 180);
    m_animEndMessage = REH2_REGISTER_MESSAGE("LNKANIMEND", 181);
    m_nextSoundCycle = 1;
    memset(m_animSounds, 0, sizeof(m_animSounds));
    mreset(m_groundMatrix);
    vset(m_groundPosition, 0, 0, 0);
    mreset(m_animGroundMatrix);
    vset(m_animGroundPosition, 0, 0, 0);
}

ZLNKOBJ::~ZLNKOBJ()
{
    CloseObjMatBone();
    delete m_savedAnimFile;
    delete m_savedExAnimFile;
    if (m_animFile && m_savedAnimFile != m_animFile)
        delete m_animFile;
    if (m_exAnimFile && m_exAnimFile != m_savedExAnimFile)
        delete m_exAnimFile;
}

void ZLNKOBJ::CalcCenSize()
{
    ZSTDOBJ::CalcCenSize();
    float size[3];
    m_pBaseGeom->GetSize(size);
    UniformExtents(size, size);
    m_pBaseGeom->SetRadius(BoundsRadius(size));
    m_pBaseGeom->SetSize(size);
}

void ZLNKOBJ::CalcShadowProjectPlane(float* plane, const float*, const float*) const
{
    vset(plane, 1.0e38f, 1.0e38f, 1.0e38f);
    plane[3] = 1.0e38f;
}

void ZLNKOBJ::CalcTightCenSize(float* center, float* size) const
{
    vcpy(center, m_pBaseGeom->Cen());
    vcpy(size, m_pBaseGeom->Size());
}

unsigned int ZLNKOBJ::CheckLineCollision(float* fraction, const float* start, const float* direction) const
{
    float size[3] = {0, 0, 0};
    return CheckLineCollision(fraction, start, direction, size);
}

unsigned int ZLNKOBJ::CheckLineCollision(float* fraction, const float* start, const float* direction,
    float* size) const
{
    const ZBone* bones = GetBones();
    const SBoneDefinition* definitions = GetBoneDefinitions();
    unsigned int id = 0;
    for (int i = 1; i != m_boneCount; ++i)
    {
        float point[3], local[3], extent[3], t;
        vmmul(point, definitions[i].Center, bones[i].m_matrix);
        vadd(point, bones[i].m_position);
        vsub(point, start, point);
        const float* axis = bones[i].m_matrix + 6;
        if (!axis[0] && !axis[1] && !axis[2])
            continue;
        vmtmul(point, bones[i].m_matrix);
        vmtmul(local, direction, bones[i].m_matrix);
        vadd(extent, size, definitions[i].Size);
        if (LineVS_AABB(-extent[0], -extent[1], -extent[2], extent[0], extent[1], extent[2],
                        point[0], point[1], point[2], local[0], local[1], local[2], &t)
            && *fraction > t)
        {
            id = definitions[i].Id;
            *fraction = t;
        }
    }
    return id;
}

bool ZLNKOBJ::Save(ZSaveGame* game)
{
    if (!ZGEOM::Save(game))
        return false;
    game->Add(&m_cutSequence, sizeof(m_cutSequence));
    game->AddSafePointer(const_cast<char*>(m_meshName));
    m_boneModifier->Save(game);

    RefRun run;
    if (m_anims)
    {
        *game << static_cast<unsigned int>(m_anims->Count());
        if (m_anims)
        {
            m_anims->RunInitNxtRef(&run);
            ZBoneAnimEntry* entry;
            while ((entry = reinterpret_cast<ZBoneAnimEntry*>(m_anims->RunNxtRefPtr(&run))) != 0)
            {
                *game << static_cast<unsigned int>(entry->flags);
                entry->anim.Save(game);
            }
        }
    }
    else
        *game << 0u;

    // The stream includes delta in the raw prefix and again as a safe
    // pointer after the animation handle. Links use one-based list order.
    ZBoneMotionState* motion = m_motion;
    for (int i = 0; i != m_boneCount; ++motion, ++i)
    {
        game->Add(motion, offsetof(ZBoneMotionState, anim));
        game->AddSafePointer(reinterpret_cast<void*>(motion->anim));
        game->AddSafePointer(const_cast<ZDeltaBone*>(motion->delta));
        unsigned int index = 0;
        if (motion->link && m_anims)
        {
            m_anims->RunInitNxtRef(&run);
            ZBoneAnimEntry* entry;
            while ((entry = reinterpret_cast<ZBoneAnimEntry*>(m_anims->RunNxtRefPtr(&run))) != 0)
            {
                ++index;
                if (&entry->anim == motion->link)
                    break;
            }
        }
        *game << index;
    }

    *game << m_groundMatrix;
    *game << m_groundPosition;
    *game << m_animGroundMatrix;
    *game << m_animGroundPosition;
    if (m_blood)
        m_blood->Save(game);
    return true;
}

bool ZLNKOBJ::Load(ZLoadGame* game)
{
    if (!ZGEOM::Load(game))
        return false;
    InitObjMatBone();
    game->Get(&m_cutSequence, sizeof(m_cutSequence));
    m_meshName = static_cast<const char*>(game->GetSafePointer());
    m_boneModifier->Load(game);
    ZBoneMotionState* motion = m_motion;
    unsigned int count;
    *game >> count;
    if (count)
    {
        if (!m_anims)
            m_anims = new LINKREFTAB(8, sizeof(ZBoneAnim) / sizeof(unsigned int));
        for (unsigned int i = 0; i != count; ++i)
        {
            unsigned int flags;
            *game >> flags;
            ZBoneAnim* link = reinterpret_cast<ZBoneAnim*>(m_anims->Add(flags));
            link->m_owner = this;
            link->Load(game);
        }
    }
    for (int j = 0; j != m_boneCount; ++motion, ++j)
    {
        game->Get(motion, offsetof(ZBoneMotionState, anim));
        motion->anim = reinterpret_cast<BONEANIM>(game->GetSafePointer());
        motion->delta = static_cast<ZDeltaBone*>(game->GetSafePointer());
        unsigned int index;
        *game >> index;
        if (index)
            motion->link = &reinterpret_cast<ZBoneAnimEntry*>(m_anims->GetRefPtrNr(index - 1))->anim;
        else
            motion->link = 0;
    }
    *game >> m_groundMatrix;
    *game >> m_groundPosition;
    *game >> m_animGroundMatrix;
    *game >> m_animGroundPosition;
    if (m_blood)
        m_blood->Load(game);
    InitAnimSound();
    return true;
}

void ZLNKOBJ::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    char file[512], extra[512];
    block->Get(file);
    block->Get(extra);
    m_animFile = LoadAnimFile(file, &m_deltas);
    m_exAnimFile = LoadAnimFile(extra, &m_exDeltas);
    block->NextBlock();
}

void ZLNKOBJ::CopyData(const ZGEOM* source)
{
    ZGEOM::CopyData(source);
    if (source->IsDerivedFrom(ZLNKOBJ::TypeID))
        CopyAnimFilePointersFrom(static_cast<ZLNKOBJ*>(const_cast<ZGEOM*>(source)));
}

void ZLNKOBJ::CopyAnimFilePointersFrom(ZLNKOBJ* source)
{
    m_animFile = 0;
    m_exAnimFile = 0;
    if (source->m_animFile)
        m_animFile = LoadAnimFile(source->m_animFile->GetAnimFileName(), &m_deltas);
    if (source->m_exAnimFile)
        m_exAnimFile = LoadAnimFile(source->m_exAnimFile->GetAnimFileName(), &m_exDeltas);
}

void ZLNKOBJ::PushState()
{
    SetCutSequence(true);
    ResetAllAnimBones();
    m_savedAnimFile = m_animFile;
    m_savedExAnimFile = m_exAnimFile;
    m_savedDeltas = m_deltas;
    m_savedExDeltas = m_exDeltas;
    m_deltas = 0;
    m_exDeltas = 0;
}

void ZLNKOBJ::PopState()
{
    SetCutSequence(false);
    if (g_pSysInterface->m_currentRender)
        g_pSysInterface->m_currentRender->ResetFadeingLights(this);
    m_animFile = 0;
    m_exAnimFile = 0;
    ResetAllAnimBones();
    m_deltas = m_savedDeltas;
    m_exDeltas = m_savedExDeltas;
    m_animFile = m_savedAnimFile;
    m_exAnimFile = m_savedExAnimFile;
    m_savedAnimFile = 0;
    m_savedExAnimFile = 0;
}

ZBoneModifyBase* ZLNKOBJ::GetBoneModifier() const
{
    return m_boneModifier;
}

ZAnimFilePack* ZLNKOBJ::GetAnimFile()
{
    return m_animFile;
}

ZAnimFilePack* ZLNKOBJ::GetExAnimFile()
{
    return m_exAnimFile;
}

AnimHeader* ZLNKOBJ::GetAnim(const char* name) const
{
    if (!m_animFile)
        return 0;
    if (m_exAnimFile)
    {
        AnimHeader* anim = m_exAnimFile->GetAnim(name);
        if (anim)
            return anim;
    }
    return m_animFile->GetAnim(name);
}

void ZLNKOBJ::SetAnimFile(ZAnimFilePack* file, ZDeltaBone* deltas)
{
    m_deltas = deltas;
    m_animFile = file;
}

void ZLNKOBJ::SetExAnimFile(ZAnimFilePack* file, ZDeltaBone* deltas)
{
    m_exDeltas = deltas;
    m_exAnimFile = file;
}

ZAnimFilePack* ZLNKOBJ::LoadAnimFile(const char* name, ZDeltaBone** deltas)
{
    *deltas = 0;
    if (*name)
    {
        // The temporary MYSTR is destroyed before the packed file is checked.
        const char* filename = g_pSysInterface->ConvertFileName(name);
        ZAnimFilePack* file = 0;
        if (g_pSysInterface->m_engine->m_pPackedAnims)
        {
            file = new ZAnimFilePack;
            unsigned int prim = m_pBaseGeom->Prim();
            if (!file->Load(deltas, filename, prim,
                g_pSysInterface->m_engine->m_pPackedAnims))
            {
                delete file;
                file = 0;
            }
        }
        else
            Parent();
        return file;
    }
    return 0;
}

void ZLNKOBJ::ClassInit()
{
    if (m_classInfo->Type() != ZIKLNKOBJ::TypeID)
    {
        ZGEOM* parent = Parent();
        if (!(parent->m_pBaseGeom->Control() & BaseGeomControl::AutoRoomAssign))
        {
            parent = Parent();
            if (parent->m_pBaseGeom->Control() & BaseGeomControl::Dynamic)
            {
                ZGEOM* owner = Parent();
                owner->m_pBaseGeom->SetAutoRoomAssign(true);
            }
        }
    }

    g_pSysInterface->m_renderer->m_frame->GetPrimData(m_pBaseGeom->Prim());
    m_meshName = objectName(Parent());

    M33 matrix;
    V3 position;
    M33 parentMatrix;
    V3 parentPos;
    m_pBaseGeom->GetMatPos(matrix, position);
    ZGEOM* base = Parent();
    base->m_pBaseGeom->GetMatPos(parentMatrix, parentPos);
    vmmul(position, parentMatrix);
    mmmul(parentMatrix, matrix);
    vadd(parentPos, position);
    mreset(matrix);
    vset(position, 0.0f, 0.0f, 0.0f);
    SetMatPos(matrix, position);
    Parent()->SetMatPos(parentMatrix, parentPos);
    EnableClassCall(EventType::FrameUpdate, 0);
    InitObjMatBone();

    bool previous = g_pSysInterface->m_engine->GetEngineGeomControl()->m_moveQueueEnabled;
    g_pSysInterface->m_engine->GetEngineGeomControl()->m_moveQueueEnabled = true;
    ZGEOM* parent = Parent();
    g_pSysInterface->m_engine->GetEngineGeomControl()->GeomMoved(parent->m_pBaseGeom);
    g_pSysInterface->m_engine->GetEngineGeomControl()->m_moveQueueEnabled = previous;
    InitAnimSound();
}

// SLUS 0x2d2d60. Unlike the recount after a mesh change this
// diagnostic compares only positive counts and leaves them intact.
inline void ZLNKOBJ::LorteTest()
{
    if (!m_anims)
        return;

    RefRun run;
    m_anims->RunInitNxtRef(&run);
    ZBoneAnimEntry* entry;
    while ((entry = reinterpret_cast<ZBoneAnimEntry*>(m_anims->RunNxtRefPtr(&run))) != 0)
    {
        ZBoneAnim* link = &entry->anim;
        int count = 0;
        for (int i = 0; i != m_boneCount; ++i)
            if ((m_motion[i].flags & ZBoneMotionState::Playing) && m_motion[i].link == link)
                ++count;
        if (link->m_activeBones > 0 && count != link->m_activeBones)
            ModuleDebugBreak();
    }
}

bool ZLNKOBJ::ChangeMesh(const char* name, const char*)
{
    // The Windows build strips the suffix but never uses the resulting name.
    char mesh[1000];
    strcpy(mesh, name);
    char* suffix = strchr(mesh, '#');
    if (suffix)
        *suffix = 0;
    Parent();
    return false;
}

bool ZLNKOBJ::ChangeMesh(ZGROUP* group)
{
    if (group && (group->m_classInfo->Type() & GeomType::Group))
    {
        ZBaseGeom* ground = 0;
        for (ZBaseGeom* child = group->m_last; ForNotGroupsCheck(child); child = child->GetPrev())
        {
            if (child && !stricmp(child->Name(), "ground"))
            {
                ground = child;
                break;
            }
        }
        if (ground)
        {
            CopyGeometryFrom(ground->m_pExtraGeom);
            m_meshName = ground->Parent()->Name();
            m_pBaseGeom->CalcMaxMin();
        }
        return true;
    }
    Parent();
    return false;
}

void ZLNKOBJ::GetFocusMatPos(float* matrix, float* position)
{
    m_pBaseGeom->GetMatPos(matrix, position);
}

void ZLNKOBJ::GetRootFocusMatPos(float* matrix, float* position)
{
    GetFocusMatPos(matrix, position);
    GetRootMatPos(matrix, position);
}

void ZLNKOBJ::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (!m_pBaseGeom->Prim())
        return;
    render->DrawBaseGeomBones(m_pBaseGeom, matrix, position, m_boneModifier);
    if (!(m_motion->flags & ZBoneMotionState::Display))
        return;

    const ZBone* bones = GetBones();
    const SBoneDefinition* definitions = GetBoneDefinitions();
    float center[3], size[3], pos[3], mat[9];
    for (int i = 0; i != m_boneCount; ++i)
    {
        if (m_motion[i].flags & ZBoneMotionState::Display)
        {
            if (i)
            {
                vcpy(center, definitions[i].Center);
                vcpy(size, definitions[i].Size);
            }
            else
            {
                vset(center, 0, 0, 0);
                vset(size, 2, 2, 10);
            }
            mcpy(mat, bones->m_matrix);
            vmmul(pos, center, mat);
            vadd(pos, bones->m_position);
            GetRootMatPos(mat, pos);
            camera->GetLocalMatPos(mat, pos);
            render->DrawBoxPrim(mat, pos, size);
            render->DrawMatPrim(mat, pos, camera);
            // Both builds advance the pose cursor only for displayed entries.
            ++bones;
        }
    }
}

void ZLNKOBJ::PrintAllBoneNames() const
{
    // Only the virtual lookup survives on Windows.
    GetBoneDefinitions();
}

bool ZLNKOBJ::DisplayBone(unsigned int index, bool display)
{
    ZBoneMotionState* motion = &m_motion[index];
    unsigned int flags = motion->flags;
    bool previous = (static_cast<unsigned char>(flags) & ZBoneMotionState::Display) != 0;
    if (display != previous)
    {
        if (display)
        {
            m_motion[0].flags |= ZBoneMotionState::Display;
            motion->flags |= ZBoneMotionState::Display;
        }
        else
        {
            motion->flags = flags & ~ZBoneMotionState::Display;
            int i;
            for (i = 1; i != m_boneCount; ++i)
                if (m_motion[i].flags & ZBoneMotionState::Display)
                    break;
            if (i == m_boneCount)
                m_motion[0].flags &= ~ZBoneMotionState::Display;
        }
    }
    return previous;
}

// The Windows caller retains its frame and calls the optimized helpers separately.
#pragma optimize("", off)
int ZLNKOBJ::GetBoneFromPoint(const float* point) const
{
    const ZBone* bones = GetBones();
    const SBoneDefinition* definitions = GetBoneDefinitions();
    int nearest = 0;
    float minimum = 1.0e38f;
    for (int bone = 2; bone != m_boneCount; ++bone)
    {
        float center[3], radius[3], global[3], transformed[3];
        vcpy(center, definitions[bone].Center);
        vcpy(radius, definitions[bone].Size);
        vmmul(global, center, bones[bone].m_matrix);
        vadd(global, bones[bone].m_position);
        vsub(transformed, point, global);
        vmtmul(transformed, bones[bone].m_matrix);
        if (fast_fabs(transformed[0]) < radius[0] &&
            fast_fabs(transformed[1]) < radius[1] &&
            fast_fabs(transformed[2]) < radius[2])
        {
            minimum = 0.0f;
            nearest = bone;
        }
        float distance = vlen2(transformed);
        if (minimum >= distance)
        {
            minimum = distance;
            nearest = bone;
        }
    }
    return nearest;
}
#pragma optimize("", on)

// The per-primitive table translates a persistent ID to a local
// bone index. A missing bone has no motion to copy on mesh changes.
static inline const unsigned char* BoneIdLookup(unsigned int prim)
{
    return g_pSysInterface->m_renderer->m_frame->GetBoneIdToIndexLookup(prim);
}

enum { MissingBoneIndex = 0xff };

int ZLNKOBJ::GetBoneNrFromId(unsigned char id) const
{
    if (!id)
        return -1;
    unsigned int prim = m_pBaseGeom->Prim();
    const unsigned char* indices = BoneIdLookup(prim);
    unsigned char index = indices[id];
    return index == MissingBoneIndex ? -1 : index;
}

const char* ZLNKOBJ::GetBoneName(int index) const
{
    if (index < 0)
        return 0;
    return GetBoneDefinitions()[index].Name;
}

bool ZLNKOBJ::CheckBoneMotion(int index) const
{
    if (m_motion[index].InMotion())
        return true;
    return false;
}

unsigned int ZLNKOBJ::GetBoneControl(int index) const
{
    const ZBoneMotionState& state = m_motion[index];
    if (state.link && state.InMotion())
        return state.link->m_control;
    return 0;
}

bool ZLNKOBJ::CheckBoneMotion() const
{
    int count = m_boneCount;
    for (int i = 0; i != count; ++i)
        if (CheckBoneMotion(i))
            return true;
    return false;
}

void ZLNKOBJ::EndMatBoneMotion(int index, bool reset)
{
    ZBoneMotionState* bone = m_motion + index;
    if (!(bone->flags & ZBoneMotionState::Playing))
        return;
    ZBoneAnim* link = bone->link;
    int flags = link->m_control;
    bone->flags &= ~ZBoneMotionState::MotionMask;
    const SBoneDefinition* definitions = GetBoneDefinitions();
    if (definitions[index].BodyPart != BodyPart::Face && reset && !m_cutSequence)
    {
        int parent = index;
        do
        {
            parent = GetBoneDefinitions()[parent].lPrevBoneNr;
            if (parent < 0)
                break;
            ZBoneMotionState* other = m_motion + parent;
            ZBoneAnim* next = other->link;
            if ((other->flags & ZBoneMotionState::Playing) && next != link)
            {
                const char* name = GetBoneName(index);
                BONEANIM anim = m_animFile->GetBoneAnim(next->m_header, name);
                if (anim && StartMatBoneMotion(next->m_header, anim, index, next))
                    ++other->link->m_activeBones;
                break;
            }
        } while (true);
    }

    if (--link->m_activeBones == 0)
    {
        link->m_activeBones = ZBoneAnim::Finished;
        CCom com;
        com.SetVal("strAnimName", link->m_name);
        com.SetVal("lAnimID", static_cast<int>(link->m_animID));
        unsigned int control = m_pBaseGeom->Control();
        if (control & BaseGeomControl::EventsInitialized)
            SendCommand(this, m_animEndMessage, &com);
        AnimEnd(link->m_name, flags);

        bool started = false;
        if (m_anims)
        {
            RefRun run;
            m_anims->RunInitNxtRef(&run);
            ZBoneAnimEntry* entry;
            while ((entry = reinterpret_cast<ZBoneAnimEntry*>(m_anims->RunNxtRefPtr(&run))) != 0)
            {
                ZBoneAnim* anim = &entry->anim;
                if (!started && anim->m_activeBones == ZBoneAnim::Queued)
                {
                    anim->m_activeBones = 0;
                    started = true;
                    StartAnim(anim, entry->flags);
                }
            }
        }
    }
}

bool ZLNKOBJ::StartMatBoneMotion(AnimHeader* header, BONEANIM anim, int index, ZBoneAnim* link)
{
    GetBoneDefinitions();
    ZBoneMotionState* bone = m_motion + index;
    if (bone->InMotion() &&
        (link->m_control & ZBoneAnim::RespectPriority) &&
        (bone->link->m_control & ZBoneAnim::Priority))
        return false;

    EndMatBoneMotion(index, false);
    SetBoneDelta(bone->delta, link->m_deltas, index);
    bone->link = link;
    bone->anim = anim;
    bone->flags |= ZBoneMotionState::Playing;
    if (!index)
    {
        if (link->m_playbackFrame != 0.0f)
        {
            float rotation[4];
            m_animFile->GetFramePosQuat(anim, true, m_animGroundPosition,
                rotation, link->m_playbackFrame);
            quattomat(m_animGroundMatrix, rotation);
        }
        else
        {
            mreset(m_animGroundMatrix);
            vset(m_animGroundPosition, 0.0f, 0.0f, 0.0f);
        }
    }
    return true;
}

void ZLNKOBJ::SetGroundBone(const float* matrix)
{
    if (m_pBaseGeom->m_lDrawId)
    {
        ZBone* bones = const_cast<ZBone*>(GetBones());
        mcpy(bones->m_matrix, matrix);
        vset(bones->m_position, 0.0f, 0.0f, 0.0f);
    }
}

void ZLNKOBJ::GetGroundBone(float* matrix) const
{
    mcpy(matrix, GetBones()->m_matrix);
}

int ZLNKOBJ::SetForcedLODLevel(int level)
{
    return m_boneModifier->SetForcedLODLevel(level);
}

// The two sampling paths share the scratch matrices and points. Keep this
// step inside both the ordinary frame and the separate loop boundary helper.
__forceinline void ZLNKOBJ::BlendGroundDestination(float* matrix, float* position,
    float* previous, float* current, float* from, float* origin, float* point)
{
    unsigned int flags = m_motion->flags;
    if (flags & ZBoneMotionState::BlendDestination)
    {
        ZBoneAnim* link = m_motion->link;
        float start = (link->m_previousSampleFrame - m_destinationStart) /
            (m_destinationTime - m_destinationStart);
        if (start >= 1.0f)
            start = 1.0f;
        float end = (link->m_playbackFrame - m_destinationStart) /
            (m_destinationTime - m_destinationStart);
        if (end >= 1.0f)
        {
            end = 1.0f;
            m_motion->flags = flags & ~ZBoneMotionState::BlendDestination;
        }
        mreset(previous);
        vcpy(origin, m_destinationPosition);
        mcpy(current, m_destinationMatrix);
        vscalar(point, origin, start);
        mpul(from, previous, current, start);
        vscalar(origin, end);
        mpul(previous, previous, current, end);
        vsub(origin, point);
        vmtmul(origin, from);
        mmtmul(previous, from);
        vmmul(origin, matrix);
        vadd(position, origin);
        mmmul(matrix, previous);
    }
}

inline void ZLNKOBJ::ReadGroundBoneBlendFrame(float* matrix, float* position, float time)
{
    float previous[9];
    float current[9];
    float from[9];
    float origin[3];
    float point[3];
    m_motion->time = time;
    float rotation[4];
    m_animFile->GetFramePosQuat(m_motion->anim, false, point, rotation, time);

    mcpy(previous, m_animGroundMatrix);
    vcpy(origin, m_animGroundPosition);
    quattomat(m_animGroundMatrix, rotation);
    vcpy(m_animGroundPosition, point);
    vsub(point, origin);
    quattomat(current, rotation);
    mmtmul(current, previous);
    mattoquat(rotation, current);
    vmtmul(point, previous);
    vcpy(position, point);
    quattomat(matrix, rotation);

    BlendGroundDestination(matrix, position, previous, current, from, origin, point);
}

inline void ZLNKOBJ::ReadGroundBoneMotion(float previous, float time)
{
    ZBoneAnim* link = m_motion->link;
    float end = link->m_endFrame;
    float frames = static_cast<float>(link->m_frames);
    int cycle = BoneAnimCycle(link, time);
    int last = BoneAnimCycle(link, previous);
    float frame = time - cycle * frames;
    if (time < end && cycle == last)
        ReadGroundBoneBlendFrame(m_groundMatrix, m_groundPosition, frame);
    else if (time >= end)
    {
        if (end != frames)
            ReadGroundBoneBlendFrame(m_groundMatrix, m_groundPosition, FloatRemainder(end, frames));
        else
            ReadGroundBoneBlendFrame(m_groundMatrix, m_groundPosition, end);
        EndMatBoneMotion(0, true);
    }
    else
    {
        ReadGroundBoneBlendFrame(m_groundMatrix, m_groundPosition, frames);
        mreset(m_animGroundMatrix);
        vset(m_animGroundPosition, 0.0f, 0.0f, 0.0f);
        // Accumulate complete cycles before sampling the partial frame.
        if (++last < cycle)
        {
            float matrix[9], position[3];
            ReadGroundBoneBlendFrame(matrix, position, frames);
            for (; last < cycle; ++last)
            {
                vadd(m_groundPosition, position);
                mmmul(m_groundMatrix, matrix);
            }
        }
        ReadGroundBoneBlendFrame(m_groundMatrix, m_groundPosition, frame);
    }
}

// Return the fixed-point frame count. StartAnim assigns the result before
// converting it to float, which preserves the VC6 product and shift order.
static inline TIMETYPE BoneAnimTime(const ZBoneAnim* link)
{
    TIMETYPE rate = TIMETYPE::FromSeconds(link->m_speed * link->m_header->FPS);
    return MultiplyTime(rate, g_pSysInterface->m_frameTime - link->m_startTime);
}

bool ZLNKOBJ::UpdateAnimationsAndGroundLink()
{
    RefRun run;
    bool ended = false;
    if (m_anims)
    {
        m_anims->RunInitNxtRef(&run);
        ZBoneAnimEntry* entry;
        while ((entry = reinterpret_cast<ZBoneAnimEntry*>(m_anims->RunNxtRefPtr(&run))) != 0)
        {
            ZBoneAnim* link = &entry->anim;
            if (link->m_activeBones < 0)
            {
                if (link->m_activeBones == ZBoneAnim::Finished)
                {
                    link->Destroy(true);
                    m_anims->RunDelRef(&run);
                }
                continue;
            }
            link->m_previousSampleFrame = link->m_sampleFrame;
            TIMETYPE elapsed = BoneAnimTime(link);
            link->m_playbackFrame = elapsed.secs * (1.0f / REH2_TICKS_PER_SECOND);
            link->m_sampleFrame = link->m_playbackFrame;
            link->UpdateCallBacks(link->m_playbackFrame);
            if (link->m_playbackFrame >= link->m_endFrame)
                ended = true;
            if (link->m_frames &&
                static_cast<int>(link->m_playbackFrame) / link->m_frames == m_nextSoundCycle)
            {
                ++m_nextSoundCycle;
                StopAnimSound(link->m_name, link->m_header->Control);
                if (!ended)
                    StartAnimSound(link->m_name, link->m_header->Control);
            }
        }
    }
    UpdateAnimSound();
    if (ended)
    {
        ZBoneMotionState* motion = m_motion;
        for (int i = 0; i != m_boneCount; ++motion, ++i)
        {
            if (!motion->InMotion())
                continue;
            ZBoneAnim* link = motion->link;
            float end = link->m_endFrame;
            if (link->m_playbackFrame >= end)
            {
                float frames = static_cast<float>(link->m_frames);
                if (end != frames)
                    motion->time = FloatRemainder(end, frames);
                else
                    motion->time = end;
                EndMatBoneMotion(i, true);
            }
        }
    }
    ZBoneAnim* ground = m_motion->link;
    if (m_anims && ground && m_motion->InMotion() &&
        (ended || !(ground->m_control & ZBoneAnim::AllowFacing)))
    {
        ReadGroundBoneMotion(ground->m_previousSampleFrame, ground->m_sampleFrame);
        m_boneModifier->Update(this, m_groundMatrix, m_groundPosition);
        return true;
    }
    mreset(m_animGroundMatrix);
    vset(m_animGroundPosition, 0.0f, 0.0f, 0.0f);
    mreset(m_groundMatrix);
    vset(m_groundPosition, 0.0f, 0.0f, 0.0f);
    return m_boneModifier->Update(this, m_groundMatrix, m_groundPosition);
}

void ZLNKOBJ::SetBoneFrameBlend(AnimHeader* anim, float time, float blend, bool absolute, unsigned int flags)
{
    if (anim)
    {
        if (!absolute)
            time *= AnimFrameSpan(anim);
        m_boneModifier->AddFrame(GetAnimDeltaBones(anim), anim, time, blend, flags);
    }
}

void ZLNKOBJ::SetDualFrame(AnimHeader* first, float firstTime, AnimHeader* second, float secondTime,
    float secondBlend, float firstBlend)
{
    firstTime *= AnimFrameSpan(first);
    secondTime *= AnimFrameSpan(second);
    m_boneModifier->AddFrame(GetAnimDeltaBones(first), first, firstTime, firstBlend, BoneFrame::Dual);
    m_boneModifier->AddFrame(GetAnimDeltaBones(second), second, secondTime, secondBlend, 0);
}

void ZLNKOBJ::AnimEnd(const char*, int)
{
}

bool ZLNKOBJ::SetActiveAnimDestination(const float* matrix, const float* position, float time)
{
    if (!(m_motion->flags & ZBoneMotionState::Playing))
        return false;
    m_motion->flags |= ZBoneMotionState::BlendDestination;
    float p[3];
    float q[4];
    float m[9];
    m_animFile->GetFramePosQuat(m_motion->anim, false, p, q, time);
    quattomat(m, q);
    GetRootMatPos(m, p);
    vsub(m_destinationPosition, position, p);
    vmtmul(m_destinationPosition, m);
    mmtmul(m_destinationMatrix, matrix, m);
    m_destinationTime = time + m_destinationStart;
    m_destinationStart = m_motion->link->m_playbackFrame;
    return true;
}

float ZLNKOBJ::GetLastFrameMovedDistance(float* distance)
{
    vset(distance, 0.0f, 0.0f, 0.0f);
    return 0.0f;
}

bool ZLNKOBJ::AttachBaseGeomToBone(const ZBaseGeom* geometry, unsigned int id,
    const float* matrix, const float* position)
{
    return m_boneModifier->AttachBaseGeomToBone(geometry, id, matrix, position);
}

void ZLNKOBJ::DetachBaseGeomFromBone(const ZBaseGeom* geometry, unsigned int id)
{
    m_boneModifier->DetachBaseGeomFromBone(geometry, id);
}

unsigned int ZLNKOBJ::GetAttachedBaseGeomBoneId(const ZBaseGeom* geometry)
{
    return m_boneModifier->GetAttachedBaseGeomBoneId(geometry);
}

bool ZLNKOBJ::GetAttachedGeomMatPos(const ZBaseGeom* geometry, float* matrix, float* position) const
{
    return m_boneModifier->FindAttachedGeomMatPos(matrix, position, geometry, this);
}

void ZLNKOBJ::UpdateGeometry(bool)
{
}

void ZLNKOBJ::ResetInactiveBones()
{
    ZBoneMotionState* bone = m_motion;
    for (int i = 0; i != m_boneCount; ++bone, ++i)
        if (!bone->InMotion())
            bone->anim = 0;
}

void ZLNKOBJ::ResetAllAnimBones()
{
    int i;
    for (i = 0; i != m_boneCount; ++i)
        EndMatBoneMotion(i, false);
    ZBoneMotionState* bone = m_motion;
    for (i = 0; i != m_boneCount; ++bone, ++i)
    {
        bone->delta = 0;
        bone->anim = 0;
        bone->link = 0;
        bone->time = 0;
        bone->flags = 0;
    }
    m_boneModifier->ResetBlendBones(this);
}

void ZLNKOBJ::ExecuteCallBack(const char* name)
{
    ZBoneMotionState* motion = m_motion;
    for (int i = 0; i != m_boneCount; ++motion, ++i)
    {
        if (motion->flags & ZBoneMotionState::Playing)
        {
            ZBoneAnim* link = motion->link;
            if (link && !striwcmp(link->m_name, name))
                link->UpdateCallBacks(1.0e38f);
        }
    }
}

const SBoneDefinition* ZLNKOBJ::GetBoneDefinitions() const
{
    unsigned int prim = m_pBaseGeom->Prim();
    return g_pSysInterface->m_renderer->m_frame->GetBoneDefinitions(prim);
}

const ZBone* ZLNKOBJ::GetOrigLocalBones() const
{
    unsigned int prim = m_pBaseGeom->Prim();
    return g_pSysInterface->m_renderer->m_frame->GetLocalPrimBones(prim);
}

inline void ZLNKOBJ::AllocBoneMotions()
{
    m_motion = new ZBoneMotionState[m_boneCount];
    memset(m_motion, 0, m_boneCount * sizeof(ZBoneMotionState));
}

void ZLNKOBJ::InitObjMatBone()
{
    unsigned int prim = m_pBaseGeom->Prim();
    m_boneCount = g_pSysInterface->m_renderer->m_frame->GetNrBones(prim);
    m_boneModifier = g_pSysInterface->m_renderer->CreateBoneModifier(m_boneCount);
    AllocBoneMotions();
    const ZBone* bones = GetBones();
    SetDefaultBones(bones, GetBoneDefinitions());
}

void ZLNKOBJ::GetDefaultBones(ZBone* bones) const
{
    mreset(bones[0].m_matrix);
    vset(bones[0].m_position, 0.0f, 0.0f, 0.0f);
    int root = GetBoneNrFromId(BoneId::PELVIS);
    bones[root].m_position[0] = m_motion[0].pose[0] * 2.0f;
    bones[root].m_position[1] = m_motion[0].pose[1] * 2.0f;
    bones[root].m_position[2] = m_motion[0].pose[2] * 2.0f;

    const SBoneDefinition* definitions = GetBoneDefinitions();
    const ZBone* local = GetOrigLocalBones();
    const ZBoneMotionState* motion = m_motion;
    ZBone* current = bones;
    for (int i = 1; i != m_boneCount; ++i)
    {
        ++motion;
        ++current;
        ++definitions;
        ++local;
        Q4 rotation;
        motion->GetRotation(rotation);
        quattomat(current->m_matrix, rotation);
        const ZBone& parent = bones[definitions->lPrevBoneNr];
        mmmul(current->m_matrix, parent.m_matrix);
        if (i != 1)
        {
            vcpy(current->m_position, local->m_position);
            ApplyBoneParentPosition(current, &parent);
        }
    }
}

void ZLNKOBJ::SetDefaultBones(const ZBone* bones, const SBoneDefinition* definitions)
{
    ZBoneMotionState* motion = m_motion;
    const ZBone* current = bones;
    for (int i = 1; i != m_boneCount; ++i)
    {
        ++motion;
        ++current;
        ++definitions;
        const ZBone& parent = bones[definitions->lPrevBoneNr];
        M33 matrix;
        V3 position;
        Q4 rotation;
        CopyBoneTransform(matrix, position, current);
        RemoveBoneParent(matrix, position, parent);
        mattoquat(rotation, matrix);
        motion->SetRotation(rotation);
    }
    int root = GetBoneNrFromId(BoneId::PELVIS);
    m_motion[0].pose[0] = (signed char)(bones[root].m_position[0] * 0.5f);
    m_motion[0].pose[1] = (signed char)(bones[root].m_position[1] * 0.5f);
    m_motion[0].pose[2] = (signed char)(bones[root].m_position[2] * 0.5f);
}

void ZLNKOBJ::GetBoneMatPos(float* matrix, float* position, unsigned int id) const
{
    m_boneModifier->GetBoneMatPos(matrix, position, id, this);
}

void ZLNKOBJ::CloseObjMatBone()
{
    if (m_anims)
    {
        RefRun run;
        m_anims->RunInitNxtRef(&run);
        ZBoneAnimEntry* entry;
        while ((entry = reinterpret_cast<ZBoneAnimEntry*>(m_anims->RunNxtRefPtr(&run))) != 0)
            entry->anim.Destroy(false);
        delete m_anims;
        m_anims = 0;
    }
    if (m_motion)
        delete[] m_motion;
    if (m_boneModifier)
        delete m_boneModifier;
    m_motion = 0;
    m_boneModifier = 0;
}

void ZLNKOBJ::CopyGeometryFrom(ZGEOM* source)
{
    unsigned int oldPrim = m_pBaseGeom->Prim();
    const unsigned char* oldLookup = BoneIdLookup(oldPrim);
    ZBoneModifyBase* modifier = m_boneModifier;
    LINKREFTAB* anims = m_anims;
    ZBoneMotionState* oldMotion = m_motion;
    // Keep the live queue and modifier while replacing the motion array.
    m_motion = 0;
    m_anims = 0;
    m_boneModifier = 0;
    CloseObjMatBone();
    m_boneModifier = modifier;

    unsigned int prim = source->m_pBaseGeom->Prim();
    m_boneCount = g_pSysInterface->m_renderer->m_frame->GetNrBones(prim);
    AllocBoneMotions();
    const unsigned char* lookup = BoneIdLookup(prim);
    const SBoneDefinition* definitions = g_pSysInterface->m_renderer->m_frame->GetBoneDefinitions(prim);
    const ZBone* bones = g_pSysInterface->m_renderer->m_frame->GetGlobalPrimBones(prim);
    SetDefaultBones(bones, g_pSysInterface->m_renderer->m_frame->GetBoneDefinitions(prim));

    // The primitive can change bone order. Preserve motion by bone ID.
    for (int i = 0; i != m_boneCount; ++i)
    {
        unsigned char id = definitions[i].Id;
        unsigned char oldIndex = oldLookup[id];
        if (oldIndex != MissingBoneIndex)
            m_motion[lookup[id]] = oldMotion[oldIndex];
    }
    m_pBaseGeom->SetPrim(prim);
    m_boneModifier->PrimChanged(this);
    delete[] oldMotion;

    if (anims)
    {
        m_anims = anims;
        RefRun run;
        m_anims->RunInitNxtRef(&run);
        ZBoneAnimEntry* entry;
        while ((entry = reinterpret_cast<ZBoneAnimEntry*>(m_anims->RunNxtRefPtr(&run))) != 0)
        {
            ZBoneAnim* link = &entry->anim;
            if (link->m_activeBones < 0)
                continue;
            link->m_activeBones = 0;
            for (int j = 0; j != m_boneCount; ++j)
                if (m_motion[j].link == link && (m_motion[j].flags & ZBoneMotionState::Playing))
                    ++link->m_activeBones;
        }
    }
}

bool ZLNKOBJ::CheckActiveAnim(const char* name, int)
{
    if (m_motion[0].flags & ZBoneMotionState::Playing)
    {
        if (m_motion[0].link->m_name)
            return striwcmp(m_motion[0].link->m_name, name) ? false : true;
    }
    return false;
}

bool ZLNKOBJ::CheckActiveAnim(AnimHeader* anim, int flags)
{
    return CheckActiveAnim(anim->Name, flags);
}

void ZLNKOBJ::StopAllAnims()
{
    if (!m_anims)
        return;
    StopAllAnimsSound();
    for (int i = 0; i != m_boneCount; ++i)
    {
        if (m_motion[i].flags & ZBoneMotionState::Playing)
        {
            float start = m_motion[i].link->m_playbackFrame;
            m_motion[i].time = start;
            EndMatBoneMotion(i, false);
        }
    }
    if (m_anims)
    {
        RefRun run;
        m_anims->RunInitNxtRef(&run);
        ZBoneAnimEntry* entry;
        while ((entry = reinterpret_cast<ZBoneAnimEntry*>(m_anims->RunNxtRefPtr(&run))) != 0)
        {
            entry->anim.Destroy(true);
            m_anims->RunDelRef(&run);
        }
    }
}

ZDeltaBone* ZLNKOBJ::GetAnimDeltaBones(AnimHeader* anim)
{
    if (m_animFile->DoesAnimBelongTo(anim))
        return m_deltas;
    if (m_exAnimFile && m_exAnimFile->DoesAnimBelongTo(anim))
        return m_exDeltas;
    static_cast<char*>(CalcTotalName(true));
    return 0;
}

ZBoneAnim* ZLNKOBJ::ActivateAnimSegment(const char* name, int flags, float first, float last)
{
    AnimHeader* anim = GetAnim(name);
    if (!anim)
        static_cast<char*>(CalcTotalName(true));
    return ActivateAnimSegment(anim, flags, first, last, 1.0f);
}

ZBoneAnim* ZLNKOBJ::ActivateAnimSegment(AnimHeader* anim, int flags, float first, float last, float speed)
{
    if (!anim)
        return 0;
    if (!m_anims)
        m_anims = new LINKREFTAB(8, sizeof(ZBoneAnim) / sizeof(unsigned int));
    if (m_anims)
    {
        RefRun run;
        m_anims->RunInitNxtRef(&run);
        ZBoneAnimEntry* entry;
        while ((entry = reinterpret_cast<ZBoneAnimEntry*>(m_anims->RunNxtRefPtr(&run))) != 0)
        {
            ZBoneAnim* prior = &entry->anim;
            if (prior->m_activeBones == ZBoneAnim::Finished)
            {
                prior->Destroy(true);
                m_anims->RunDelRef(&run);
            }
        }
    }
    ZBoneAnim* link = reinterpret_cast<ZBoneAnim*>(m_anims->Add(flags));
    link->Create(this, anim->Name);
    link->m_header = anim;
    link->m_firstFrame = first + static_cast<ZSysInterfaceWin*>(g_pSysInterface)->m_counter;
    link->m_lastFrame = last;
    link->m_speed = speed;
    link->m_blendTime = 0.0f;
    link->m_deltas = GetAnimDeltaBones(anim);
    if (flags & ZBoneAnim::StartNow)
    {
        if (!StartAnim(link, flags))
        {
            m_anims->DelRefPtr(reinterpret_cast<REF*>(link) - 1);
            return 0;
        }
    }
    else
        link->m_activeBones = ZBoneAnim::Queued;
    AnimHeader* facial = m_animFile->GetFacialAnim(anim);
    if (facial)
        ActivateAnimSegment(facial, flags, first, last, 1.0f);
    return link;
}

ZBoneAnim* ZLNKOBJ::ActivateAnim(const char* name, int flags)
{
    AnimHeader* anim = GetAnim(name);
    if (!anim)
        static_cast<char*>(CalcTotalName(true));
    return ActivateAnim(anim, flags);
}

ZBoneAnim* ZLNKOBJ::ActivateAnim(AnimHeader* anim, int flags)
{
    return ActivateAnimSegment(anim, flags, 0.0f, -1.0f, 1.0f);
}

ZBoneAnim* ZLNKOBJ::ActivateAnimOnce(const char* name, int flags)
{
    if (!CheckActiveAnim(name, 0))
        return ActivateAnim(name, flags);
    return 0;
}

bool ZLNKOBJ::StartAnim(ZBoneAnim* link, int flags)
{
    AnimHeader* anim = link->m_header;
    m_nextSoundCycle = 1;
    StartAnimSound(anim->Name, anim->Control);
    float blend = 0.0f;
    if (!(flags & ZBoneAnim::SkipBlend) && (anim->Control & AnimHeader::Blend))
        blend = anim->GetBlendTime();
    if ((flags & ZBoneAnim::UseHeaderLoop) && (anim->Control & AnimHeader::Loop))
        flags |= ZBoneAnim::Loop;
    if (anim->Control & AnimHeader::SyncPhase)
        flags |= ZBoneAnim::SyncPhase;
    if (anim->Control & AnimHeader::AllowFacing)
        flags |= ZBoneAnim::AllowFacing;
    if (anim->Control & AnimHeader::UpperBody)
        flags |= ZBoneAnim::Priority;
    if (!link->m_blendTime)
        link->m_blendTime = blend;
    link->m_frames = AnimFrameSpan(anim);
    ZBoneAnim* active = m_motion[0].link;
    float phase = 0.0f;
    if (active && (active->m_control & ZBoneAnim::SyncPhase) &&
        (flags & ZBoneAnim::SyncPhase) && (m_motion[0].flags & ZBoneMotionState::Playing))
    {
        TIMETYPE time;
        time = BoneAnimTime(active);
        float frame = time.secs * (1.0f / REH2_TICKS_PER_SECOND);
        phase = BoneAnimPhase(active, frame);
    }
    int count = m_animFile->CountAnimBones(anim);
    link->m_inverseFrames = 1.0f / link->m_frames;
    if (phase)
        link->m_playbackFrame = phase * link->m_frames;
    else
        link->m_playbackFrame = link->m_firstFrame;
    link->m_sampleFrame = link->m_playbackFrame;
    link->m_startTime = g_pSysInterface->m_frameTime -
        TIMETYPE::FromSeconds(link->m_playbackFrame / (link->m_speed * anim->FPS));
    if (link->m_lastFrame != -1.0f)
        link->m_endFrame = link->m_lastFrame;
    else if (flags & ZBoneAnim::Loop)
        link->m_endFrame = 1.0e38f;
    else
        link->m_endFrame = static_cast<float>(link->m_frames);
    link->m_control = flags;
    vcpy(link->m_cycleDist, anim->CycleDist);
    for (int i = 0; i != count; ++i)
    {
        BONEANIM bone = m_animFile->GetBoneAnim(anim, i);
        unsigned char id = m_animFile->GetBoneId(bone);
        int index = GetBoneNrFromId(id);
        if (index != -1 && StartMatBoneMotion(anim, bone, index, link))
            ++link->m_activeBones;
    }
    return link->m_activeBones ? true : false;
}

void ZLNKOBJ::CopyPoseFrom(ZLNKOBJ*)
{
}

inline void ZLNKOBJ::GetGroundMatPos(float* matrix, float* position) const
{
    float offset[3];
    ZGEOM* parent = Parent();
    parent->m_pBaseGeom->GetMatPos(matrix, position);
    vmmul(offset, m_groundPosition, matrix);
    mmmul(matrix, m_groundMatrix);
    vadd(position, offset);
}

void ZLNKOBJ::ClassFrameUpdate()
{
    m_boneModifier->ResetFrames();
    if (UpdateAnimationsAndGroundLink())
    {
        float matrix[9], position[3];
        GetGroundMatPos(matrix, position);
        if (!IsDerivedFrom(ZActor::TypeID))
            Parent()->SetMatPos(matrix, position);
        else
        {
            Parent()->Parent()->GetRootMatPos(matrix, position);
            SetRootTM(matrix, position);
        }
    }
}

void ZLNKOBJ::SetRootTMParent(float* matrix, float* position)
{
    Parent()->SetRootTM(matrix, position);
}

void ZLNKOBJ::MoveToMatPos(float* matrix, float* position)
{
    SetRootTM(matrix, position);
}

void ZLNKOBJ::SetCutSequence(bool enable)
{
    m_cutSequence = enable;
    if (!enable)
    {
        unsigned short message = REH2_REGISTER_MESSAGE("MSG_LNKOBJOUTOFCUTSEQ", 1665);
        unsigned int camera = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "MainCamera");
        SendCommand(camera, message, reinterpret_cast<void*>(g_pSysInterface->m_engine->GeomPtrToRef(this)));
    }
}

bool ZLNKOBJ::GetCutSequence()
{
    return m_cutSequence;
}

bool ZLNKOBJ::EventCallBack(ZBoneAnim*, float, float, void* data)
{
    const char* name = static_cast<const char*>(static_cast<CHUNKFILE*>(data)->GetData('NAME'));
    unsigned short message = REH2_REGISTER_MESSAGE(name, 1680);
    // VC6 dispatches through the reference overload at +0x11c.
    SendCommand(static_cast<unsigned int>(message), 0, 0);
    return false;
}

float ZLNKOBJ::GetBoneVolume(int index)
{
    GetBones();
    const float* size = GetBoneDefinitions()[index].Size;
    return size[0] * size[1] * size[2];
}

// Provisional slot names. StartAnimSound and StopAnimSound give the
// facial flag precedence over the upper-body flag.
enum AnimSoundSlot
{
    FacialSound,
    UpperBodySound,
    DefaultSound
};

static inline bool DeleteAnimSound(REF ref)
{
    if (!ref)
        return false;
    ZGEOM* sound = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!sound)
        return false;
    delete sound;
    return true;
}

void ZLNKOBJ::InitAnimSound()
{
    unsigned int local = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "AnimSound");
    ZGEOM* sound = g_pSysInterface->m_engine->GeomRefToPtr(local);
    unsigned int global = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "AnimSoundAllLevels");
    ZGEOM* all = g_pSysInterface->m_engine->GeomRefToPtr(global);
    if (sound)
        m_animSound = static_cast<ZGROUP*>(sound);
    else
        m_animSound = static_cast<ZGROUP*>(g_pSysInterface->m_engine->m_pRoot->FindGeom("AnimSound", 0));
    if (all)
        m_animSoundAllLevels = static_cast<ZGROUP*>(all);
}

ZGEOM* ZLNKOBJ::GetAnimSoundGroup(const char* file, char* name, ZGROUP* group)
{
    // Both builds assume a directory separator and a four-character extension.
    char key[256];
    int i = strlen(file) + 1;
    do
        --i;
    while (file[i] != '\\');
    strcpy(key, file + i + 1);
    key[strlen(key) - strlen(".anm")] = 0;
    strcat(key, "_");
    strcat(key, name);
    return group ? group->FindGeom(key, 0) : 0;
}

void ZLNKOBJ::StartAnimSound(char* name, int flags)
{
    if (!(flags & AnimHeader::Sound))
        return;
    StopAnimSound(name, flags);
    const char* file = "";
    const char* extra = "";
    if (m_animFile)
        file = m_animFile->GetAnimFileName();
    if (m_exAnimFile)
        extra = m_exAnimFile->GetAnimFileName();

    ZGEOM* sound = 0;
    if (m_animSound && *extra)
        sound = GetAnimSoundGroup(extra, name, m_animSound);
    if (!sound && m_animSound && *file)
        sound = GetAnimSoundGroup(file, name, m_animSound);
    if (!sound && m_animSoundAllLevels && *extra)
        sound = GetAnimSoundGroup(extra, name, m_animSoundAllLevels);
    if (!sound && m_animSoundAllLevels && *file)
        sound = GetAnimSoundGroup(file, name, m_animSoundAllLevels);
    if (!sound)
        return;

    sound = sound->DuplicateInit(static_cast<ZGROUP*>(sound->Parent()), 0, 0, 0, 0, 0, true);
    if (!sound)
        return;
    ZROOM* room = m_pBaseGeom->GetOwnerRoom();
    if (!room)
        return;
    room->AttachGeom(sound, false, true);
    sound->MakeActive();
    sound->SendCommand(sound, m_startSoundMessage,
        reinterpret_cast<void*>(g_pSysInterface->m_engine->GeomPtrToRef(this)));
    if (flags & AnimHeader::Facial)
        m_animSounds[FacialSound] = g_pSysInterface->m_engine->GeomPtrToRef(sound);
    else if (flags & AnimHeader::UpperBody)
        m_animSounds[UpperBodySound] = g_pSysInterface->m_engine->GeomPtrToRef(sound);
    else
        m_animSounds[DefaultSound] = g_pSysInterface->m_engine->GeomPtrToRef(sound);
}

inline void ZLNKOBJ::UpdateAnimSoundRef(REF ref)
{
    if (ref)
    {
        ZGEOM* sound = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        float matrix[9], position[3];
        GetGroundMatPos(matrix, position);
        sound->SetRootTM(matrix, position);
    }
}

void ZLNKOBJ::UpdateAnimSound()
{
    UpdateAnimSoundRef(m_animSounds[FacialSound]);
    UpdateAnimSoundRef(m_animSounds[UpperBodySound]);
    UpdateAnimSoundRef(m_animSounds[DefaultSound]);
}

void ZLNKOBJ::StopAnimSound(char*, int flags)
{
    if (!m_animSounds[FacialSound] && !m_animSounds[UpperBodySound] && !m_animSounds[DefaultSound])
        return;
    if (flags & AnimHeader::Facial)
    {
        if (DeleteAnimSound(m_animSounds[FacialSound]))
            m_animSounds[FacialSound] = 0;
    }
    else if (flags & AnimHeader::UpperBody)
    {
        if (DeleteAnimSound(m_animSounds[UpperBodySound]))
            m_animSounds[UpperBodySound] = 0;
    }
    else
    {
        if (DeleteAnimSound(m_animSounds[DefaultSound]))
            m_animSounds[DefaultSound] = 0;
    }
}

void ZLNKOBJ::StopAllAnimsSound()
{
    if (DeleteAnimSound(m_animSounds[FacialSound]))
        m_animSounds[FacialSound] = 0;
    if (DeleteAnimSound(m_animSounds[UpperBodySound]))
        m_animSounds[UpperBodySound] = 0;
    if (DeleteAnimSound(m_animSounds[DefaultSound]))
        m_animSounds[DefaultSound] = 0;
}
