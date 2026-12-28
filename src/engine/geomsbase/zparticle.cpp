#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsbase\\zparticle.cpp"

#include "engine/classinfo.h"
#include "engine/geomsbase/zparticle_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/_wintel/sysinterfacewintel.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/system/sysfile.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/zstdlib/zstring.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/packedcolor.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/timetype_math.inl"
#include <math.h>
#include "engine/zstdlib/paramparticle_inline.h"
#include <stdio.h>
#include <string.h>
#include "engine/geomsbase/baseevent.h"

static const char* pszParticleTemplateParameters =
    "float fGravity[3]={0,-982,0};"
    "float fFriction=0.5f;"
    "float fMaxAge=1.0f;"
    "float fAgeVariation=0.0f;"
    "float fScale=100.0f;"
    "float fScaleGrow=1.0f;"
    "float fAngleSpeed=0.0f;"
    "float fAngleFactor=1.0f;"
    "FILE  fileEffect;"
    "ZGEOMREF rNextTemplate;"
    "char* szNextTemplateName;"
    "int32 MaxParticles=200;"
    "float fChanceTransfer=1.0f;"
    "float fColorKeys[32]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,"
                        "0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};"
    "@int ParticleInstances;";

__declspec(dllexport) ZGEOMCLASSINFO ZParticleTemplate_ClassInfo("ZParticleTemplate", sizeof(ZParticleTemplate),
    "ZSTDOBJ", ZParticleTemplate::TypeID, 0, 0, ZGEOMAllocator<ZParticleTemplate>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO ZParticleController_ClassInfo("ZParticleController", sizeof(ZParticleController),
    "ZSTDOBJ", ZParticleController::TypeID, 0, 0, ZGEOMAllocator<ZParticleController>::AllocOne);

ZParticleTemplate::ZParticleTemplate(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_colorTable = 0;
    m_colorFile = 0;
    m_maxParticles = 0;
    m_index = 0;
    m_templateName = 0;
    GetTemplateList()->Add(g_pSysInterface->m_engine->GeomPtrToRef(this));
}

ZParticleTemplate::~ZParticleTemplate()
{
    if (m_colorTable)
        delete[] m_colorTable;
    if (m_colorFile)
        delete[] m_colorFile;
    if (m_templateName)
        delete[] m_templateName;

    REF ref = ReadSceneCom("ParticleTemplates");
    if (ref)
    {
        delete static_cast<REFTAB*>(ResolveReference(ref));
        g_pSysInterface->m_engine->GetSceneCom()->SetVal("ParticleTemplates", 0u, CCOM_TYPE_GEOMREF);
    }
}

REFTAB* ZParticleTemplate::GetTemplateList()
{
    REF ref = ReadSceneCom("ParticleTemplates");
    REFTAB* list = static_cast<REFTAB*>(ResolveReference(ref));
    if (!list)
    {
        list = new REFTAB(16, 0);
        g_pSysInterface->m_engine->GetSceneCom()->SetVal("ParticleTemplates", ConvPtr(list), CCOM_TYPE_GEOMREF);
    }
    return list;
}

REF __fastcall ZParticleTemplate::FindTemplate(const MYSTR& name)
{
    REFTAB* list = GetTemplateList();
    if (list)
    {
        RefRun run;
        REH2_FOR_EACH_REF(list, run, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (geom && !strcmp(name, objectName(geom)))
                return ref;
        }
    }
    // The failed lookup still converts the string on both platforms.
    static_cast<char*>(name);
    return 0;
}

void ZParticleTemplate::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    block->Get(m_gravity, 3);
    block->Get(&m_drag, 1);
    block->Get(&m_lifetime, 1);
    block->Get(&m_variation, 1);
    block->Get(&m_scale, 1);
    block->Get(&m_growth, 1);
    if (block->GetType() != DataTag::File && block->GetType() != DataTag::String)
    {
        block->Get(&m_angle, 1);
        block->Get(&m_spinBase, 1);
        m_angle *= (3.14159265f / 180.0f);
        if (m_spinBase <= 0.0f)
        {
            static_cast<char*>(CalcTotalName(true));
            m_spinBase = 0.001f;
        }
    }
    else
    {
        m_angle = 0.0f;
        m_spinBase = 1.0f;
    }

    char name[512];
    block->Get(name);
    block->Get(&m_template, 1);
    if (block->GetType() == DataTag::String)
    {
        char* value;
        block->Get(&value);
        if (value && *value)
        {
            m_templateName = new char[strlen(value) + 1];
            strcpy(m_templateName, value);
        }
    }
    block->Get(&m_maxParticles, 1);
    if (block->GetType() == DataTag::Float)
        block->Get(&m_spawnChance, 1);
    else
        m_spawnChance = 1.0f;
    if (block->GetType() == DataTag::Float)
        block->Get(m_colors, 4 * ColorKeys);
    else
        memset(m_colors, 0, sizeof(m_colors));
    block->Get(&m_spriteHandle, 1);
    block->NextBlock();

    m_colorFile = new char[strlen(name) + 1];
    strcpy(m_colorFile, name);
    CreateColorTable();
    if (m_drag < 0.0f)
        m_drag = 0.0f;
    if (m_drag >= REH2_PARTICLE_DRAG_THRESHOLD)
        vscalar(m_scaledGravity, m_gravity, 1.0f / m_drag);
    else
        vscalar(m_scaledGravity, m_gravity, 0.5f);
}

void ZParticleTemplate::CopyData(const ZGEOM* source)
{
    ZSTDOBJ::CopyData(source);
    if (source->IsDerivedFrom(ZParticleTemplate::TypeID))
    {
        const ZParticleTemplate* particle = static_cast<const ZParticleTemplate*>(source);
        vcpy(m_gravity, particle->m_gravity);
        m_drag = particle->m_drag;
        m_lifetime = particle->m_lifetime;
        m_scale = particle->m_scale;
        m_growth = particle->m_growth;
        m_angle = particle->m_angle;
        m_spinBase = particle->m_spinBase;
        if (particle->m_colorFile)
        {
            m_colorFile = new char[strlen(particle->m_colorFile) + 1];
            strcpy(m_colorFile, particle->m_colorFile);
        }
        else
            m_colorFile = 0;
        m_template = particle->m_template;
        if (particle->m_templateName)
        {
            m_templateName = new char[strlen(particle->m_templateName) + 1];
            strcpy(m_templateName, particle->m_templateName);
        }
        else
            m_templateName = 0;
        m_maxParticles = particle->m_maxParticles;
        m_spriteHandle = particle->m_spriteHandle;
        m_spawnChance = particle->m_spawnChance;
        memcpy(m_colors, particle->m_colors, sizeof(m_colors));
    }
}

bool ZParticleTemplate::Save(ZSaveGame* game)
{
    ZSTDOBJ::Save(game);
    *game << m_index;
    return true;
}

bool ZParticleTemplate::Load(ZLoadGame* game)
{
    ZSTDOBJ::Load(game);
    *game >> m_index;
    CreateColorTable();
    return true;
}

void ZParticleTemplate::CreateColorTable()
{
    if (*m_colorFile)
    {
        MYSTR path = g_pSysInterface->ProjectPath();
        path += m_colorFile;
        int size = g_pSysFile->GetSize(path, false);
        if (size != -1)
        {
            char* data = new char[size + 1];
            if (size == g_pSysFile->Load(path, data, size, 0, false))
            {
                data[size] = 0;
                int line = 0;
                int offset = 0;
                while (offset < size)
                {
                    float* color = &m_colors[line * 4];
                    sscanf(data + offset, "%f,%f,%f,%f", color, color + 1, color + 2, color + 3);
                    while (offset < size && data[offset] != '\n')
                        ++offset;
                    ++offset;
                    if (++line == ColorKeys)
                        break;
                }
            }
            delete[] data;
        }
        else if (!*m_colorFile)
            static_cast<char*>(CalcTotalName(true));
    }

    m_colorTable = new unsigned int[ColorSamples];
    float* colors = m_colors;
    for (int i = 0; i < ColorSamples; ++i)
    {
        float t = (i / static_cast<float>(ColorSamples - 1)) * (ColorKeys - 1);
        int first = static_cast<int>(t);
        int second = first < ColorKeys - 1 ? first + 1 : first;
        t -= first;
        float rgba[4];
        float* a = colors + 4 * first;
        float* b = colors + 4 * second;
        rgba[0] = (a[0] + (b[0] - a[0]) * t) / 255.0f;
        rgba[1] = (a[1] + (b[1] - a[1]) * t) / 255.0f;
        rgba[2] = (a[2] + (b[2] - a[2]) * t) / 255.0f;
        rgba[3] = (a[3] + (b[3] - a[3]) * t) / 255.0f;
        g_pSysInterface->m_renderer->m_frame->ColorFVTOIU(&m_colorTable[i], rgba);
    }
}

void ZParticleTemplate::ClassInit()
{
    ZSTDOBJ::ClassInit();
    if (!m_template && m_templateName && *m_templateName)
    {
        MYSTR name(m_templateName);
        m_template = FindTemplate(name);
    }
}

void ZParticleTemplate::ClassInit2()
{
    ZSTDOBJ::ClassInit2();
    REF controller;
    GetController(&controller, &m_index);
}

void ZParticleTemplate::GetController(REF* controller, unsigned int* index)
{
    if (!m_index)
    {
        ZParticleController* particles = ParticleController(g_pSysInterface->m_engine->m_rParticleControllerGeom);
        if (particles)
            m_index = particles->AddParticleTemplate(
                g_pSysInterface->m_engine->GeomPtrToRef(this), m_maxParticles);
    }
    *index = m_index;
    *controller = g_pSysInterface->m_engine->m_rParticleControllerGeom;
}

ZParticleController::ZParticleController(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_activate = REH2_REGISTER_MESSAGE("Activate", 340);
    memset(m_templates, 0, sizeof(m_templates));
    m_unknown_28422 = 0;
    m_next = 0;
    m_blocks = new BlockPool;
}

ZParticleController::~ZParticleController()
{
    delete m_blocks;
}

void ZParticleController::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    block->NextBlock();
}

void ZParticleController::CopyData(const ZGEOM* source)
{
    ZSTDOBJ::CopyData(source);
    // Both builds discard this virtual query result.
    source->IsDerivedFrom(ZParticleController::TypeID);
}

void ZParticleController::ClassInit()
{
    ZSTDOBJ::ClassInit();
    float size[3];
    ZGEOM* parent = Parent();
    parent->m_pBaseGeom->GetSize(size);
    m_pBaseGeom->SetRadius(BoundsRadius(size));
    m_pBaseGeom->MakeDynamic(true);
    g_pSysInterface->m_engine->m_rParticleControllerGeom = g_pSysInterface->m_engine->GeomPtrToRef(this);
}

bool ZParticleController::Save(ZSaveGame* game)
{
    ZSTDOBJ::Save(game);
    game->Add(m_particles, sizeof(m_particles));
    *game << m_next;
    unsigned int count = 0;
    for (unsigned int i = 0; i < TemplateCount; ++i)
    {
        if (!m_templates[i].ref)
            break;
        ++count;
    }
    *game << count;
    for (unsigned int j = 0; j < count; ++j)
    {
        *game << m_templates[j].ref;
        *game << m_templates[j].block;
    }
    game->Add(m_blocks, sizeof(*m_blocks));
    return true;
}

bool ZParticleController::Load(ZLoadGame* game)
{
    ZSTDOBJ::Load(game);
    game->Get(m_particles, sizeof(m_particles));
    *game >> m_next;
    unsigned int count;
    *game >> count;
    for (unsigned int i = 0; i < count; ++i)
    {
        *game >> m_templates[i].ref;
        *game >> m_templates[i].block;
    }
    game->Get(m_blocks, sizeof(*m_blocks));
    g_pSysInterface->m_engine->m_rParticleControllerGeom = g_pSysInterface->m_engine->GeomPtrToRef(this);
    return true;
}

int ZParticleController::ClassCommand(unsigned short command, void* data)
{
    struct Activation
    {
        unsigned int marker;
        unsigned int index;
        float position[3];
    };
    float velocity[3] = { 0, 0, 0 };
    if (command == m_activate)
    {
        Activation* activation = static_cast<Activation*>(data);
        if (activation->marker != 0x12345678)
            ModuleDebugBreak();
        CreateParticle(activation->index, activation->position, velocity,
            g_pSysInterface->m_frameTime, g_pSysInterface->m_frameTime);
    }
    return 0;
}

unsigned int ZParticleController::AddParticleTemplate(REF ref, unsigned int)
{
    for (unsigned int i = 0; i < TemplateCount; ++i)
    {
        if (!m_templates[i].ref)
            m_templates[i].ref = ref;
        if (m_templates[i].ref == ref)
            return i;
    }
    // Neither target defines a return value after the full-table break (VC6 C4715).
    ModuleDebugBreak();
}

void ZParticleController::CreateParticle(unsigned int index, const float* position, const float* velocity,
    TIMETYPE start, TIMETYPE current)
{
    SParticleBlock* block = m_blocks->Block(m_templates[index].block);
    if (!block || block->count == SParticleBlock::ParticlesPerBlock)
    {
        if (!m_blocks->Available())
            return;
        block = m_blocks->Alloc();
        block->count = 0;
        block->previous = m_templates[index].block;
        m_templates[index].block = m_blocks->Index(block);
    }
    block->particles[block->count++] = m_next;
    SParticle* p = &m_particles[m_next++];
    if (m_next == ParticleCount)
        m_next = 0;

    ZParticleTemplate* particle = static_cast<ZParticleTemplate*>(
        g_pSysInterface->m_engine->GeomRefToPtr(m_templates[index].ref));
    p->ref = m_templates[index].ref;
    const float* gravity = particle->m_scaledGravity;
    float drag = particle->m_drag;
    float lifetime = particle->m_lifetime;
    float variation = particle->m_variation;
    TIMETYPE end = start + lifetime *
        (1.0f - g_pSysInterface->FRand(REH2_SOURCE_FILE, 491) * variation);

    // The ring stores the same motion coefficients as ZParamParticle::Init.
    if (drag >= REH2_PARTICLE_DRAG_THRESHOLD)
    {
        REH2_PARTICLE_COEFFICIENTS(p->c1, p->c2, position, velocity, gravity, 1.0f / drag);
    }
    else
    {
        vcpy(p->c2, velocity);
        vcpy(p->c1, position);
    }
    p->current = current;
    p->start = start;
    p->end = end;
}

void ZParticleController::Draw(ZRender* render, ZCAMERA*, const float* matrix, const float* position)
{
    float center[3] = {0, 0, 0};
    TIMETYPE now = g_pSysInterface->m_frameTime;
    for (unsigned int i = 0; i < TemplateCount; ++i)
    {
        TemplateEntry& entry = m_templates[i];
        if (!entry.ref)
            break;
        ZParticleTemplate* particle = static_cast<ZParticleTemplate*>(
            g_pSysInterface->m_engine->GeomRefToPtr(entry.ref));
        unsigned int handle = particle->m_spriteHandle;
        if (!handle)
            continue;
        SParticleBlock* block = m_blocks->Block(entry.block);
        if (!block)
            continue;
        SParticleBlock* previous = 0;
        unsigned int* colors = particle->m_colorTable;
        float scale = particle->m_scale;
        float growth = particle->m_growth;
        float angle = particle->m_angle;
        float spin = particle->m_spinBase;
        float chance = particle->m_spawnChance;
        const float* gravity = particle->m_scaledGravity;
        float drag = particle->m_drag;
        float factor;
        if (spin != 1.0f)
            factor = 1.0 / log(spin);

        REF ref = particle->m_template;
        ZParticleTemplate* next = static_cast<ZParticleTemplate*>(
            g_pSysInterface->m_engine->GeomRefToPtr(ref));
        if (next && !next->GetIndex())
        {
            REF controller;
            unsigned int index;
            next->GetController(&controller, &index);
        }

        while (block)
        {
            unsigned int count = 0;
            for (unsigned int j = 0; j < block->count; ++j)
            {
                SParticle* p = &m_particles[block->particles[j]];
                if (p->ref != entry.ref || !p->end.secs)
                    continue;
                float age = FrameDifference(now, p->current);
                if (age < 0.0f)
                    continue;
                // Color uses elapsed time from this start. Scale and angle retain the original age.
                float elapsed = FrameDifference(now, p->start);
                if (now.secs > p->end.secs)
                {
                    p->end = TIMETYPE();
                    if (next && g_pSysInterface->FRand(REH2_SOURCE_FILE, 578) < chance)
                    {
                        TIMETYPE current = p->current;
                        float pos[3], vel[3];
                        float time = FrameDifference(now, p->start);
                        if (drag >= REH2_PARTICLE_DRAG_THRESHOLD)
                        {
                            float decay = (float)exp(-drag * time);
                            REH2_PARTICLE_POS(pos, p->c1, p->c2, gravity, decay, time);
                            vaddscalar(vel, gravity, p->c2, -drag * decay);
                        }
                        else
                        {
                            REH2_PARTICLE_POS(pos, p->c1, p->c2, gravity, time, time * time);
                            vaddscalar(vel, p->c2, gravity, 2.0f * time);
                        }
                        CreateParticle(next->GetIndex(), pos, vel, now, current);
                    }
                    continue;
                }

                SSpriteArrayElement* sprite = &block->sprites[count];
                float time = FrameDifference(now, p->start);
                if (drag >= REH2_PARTICLE_DRAG_THRESHOLD)
                {
                    float decay = (float)exp(-drag * time);
                    REH2_PARTICLE_POS(sprite->p, p->c1, p->c2, gravity, decay, time);
                }
                else
                {
                    REH2_PARTICLE_POS(sprite->p, p->c1, p->c2, gravity, time, time * time);
                }
                float lifetime = FrameDifference(p->end, p->start);
                sprite->lColor = colors[static_cast<int>(elapsed / lifetime * (ZParticleTemplate::ColorSamples - 1))];
                sprite->fScale = scale + fast_sqr(age) * growth;
                float sign = (j & 1) ? -1.0f : 1.0f;
                if (spin != 1.0f)
                    sprite->fAngle = sign * SignedPower(spin, age) * factor * angle;
                else
                    sprite->fAngle = sign * age * angle;
                ++count;
            }
            if (count)
            {
                block->array.lNumSprites = count;
                block->active = count;
                block->array.pSprites = block->sprites;
                render->DrawSpriteArray(handle, matrix, position,
                    center, 1.0e10f, &block->array);
                previous = block;
                block = m_blocks->Block(block->previous);
            }
            else
            {
                SParticleBlock* empty = block;
                block = m_blocks->Block(block->previous);
                if (previous)
                    previous->previous = empty->previous;
                else
                    entry.block = empty->previous;
                m_blocks->Free(empty);
            }
        }
    }
}

#include "engine/zstdlib/zmath_power.inl"

class ZParticleTemplateColorScale : public CBaseEvent<ZParticleTemplate>
{
public:
    ZParticleTemplateColorScale();
    virtual void Init(ZParticleTemplate*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZParticleTemplate_ParticleTemplateColorScale_ClassInfo(
    "ZParticleTemplate_ParticleTemplateColorScale", sizeof(ZParticleTemplateColorScale), 0,
    "ParticleTemplateColorScale", "ZParticleTemplate",
    0, EventType::Init,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZParticleTemplateColorScale>::AllocOne);

ZParticleTemplateColorScale::ZParticleTemplateColorScale()
{
}

// Provisional name. Preserve the upper byte and cap only RGB.
static inline unsigned int ScaleParticleColor(int color, float scale)
{
    unsigned int a = (color >> 24) & 255;
    int r, g, b;
    LightRGB(r, g, b, color, scale);
    if (r > 255)
        r = 255;
    if (g > 255)
        g = 255;
    if (b > 255)
        b = 255;
    return (a << 24) | (static_cast<unsigned int>(r) << 16)
         | (static_cast<unsigned int>(g) << 8) | b;
}

void ZParticleTemplateColorScale::Init(ZParticleTemplate*, DBREAD&)
{
    float scale = ReadSceneCom("fParticleTemplateColorScale");
    if (scale != 0.0f)
    {
        unsigned int* table = m_geom->m_colorTable;
        for (int i = 0; i < ZParticleTemplate::ColorSamples; ++i)
            table[i] = ScaleParticleColor(table[i], scale);
    }
}
