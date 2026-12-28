#ifdef REH2_RENDER_D3D
#include "engine/system/module_delete.h"
#else
#include "engine/system/sysmemnew.h"
#endif
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/prims.h"
#include "engine/drawing/spritearray.h"
#include "engine/zstdlib/offsetalloc.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/drawing/packedcolor.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/zstdlib/zstring.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/system/sysinterface.h"
#include "engine/texbase.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/drawing/renderbase.h"
#include "engine/system/module_debug.h"
#include "engine/system/uprintf.h"
#include "prims_inline.h"
#include <malloc.h>
#include <stdio.h>
#include <string.h>

// Provisional interface for the fallback selected without a primitive buffer.
// Both targets read it at +4 and dispatch StoreRecord / ResolveRecord.
// SLUS has two destructor slots, so +0x44 and +0x8c become +0x40 and +0x88.
class ZPrimControlBase::RecordStore
{
public:
    virtual ~RecordStore();
    virtual void Reserved004();
    virtual void Reserved008();
    virtual void Reserved00C();
    virtual void Reserved010();
    virtual void Reserved014();
    virtual void Reserved018();
    virtual void Reserved01C();
    virtual void Reserved020();
    virtual void Reserved024();
    virtual void Reserved028();
    virtual void Reserved02C();
    virtual void Reserved030();
    virtual void Reserved034();
    virtual void Reserved038();
    virtual void Reserved03C();
    virtual unsigned int StoreRecord(const void* record, unsigned int size);
    virtual void Reserved044();
    virtual void Reserved048();
    virtual void Reserved04C();
    virtual void Reserved050();
    virtual void Reserved054();
    virtual void Reserved058();
    virtual void Reserved05C();
    virtual void Reserved060();
    virtual void Reserved064();
    virtual void Reserved068();
    virtual void Reserved06C();
    virtual void Reserved070();
    virtual void Reserved074();
    virtual void Reserved078();
    virtual void Reserved07C();
    virtual void Reserved080();
    virtual void Reserved084();
    virtual void* ResolveRecord(unsigned int handle);
};

ZPrimControlBase::ZPrimControlBase(bool)
{
    m_recordStore = 0;
    m_data = new ZOffsetAlloc(0, 0x4b000, 0x400);
}

ZPrimControlBase::~ZPrimControlBase()
{
    if (m_recordStore != 0)
    {
        delete m_recordStore;
    }
    if (m_data != 0)
    {
        delete m_data;
    }
}

void* ZPrimControlBase::AllocSprites(unsigned int size)
{
    int offset = m_data->Alloc(size, true);
    if (offset == -1)
        return 0;
    return m_sprites + offset;
}

void ZPrimControlBase::FreeSprites(void* data, unsigned int size)
{
    m_data->Free(static_cast<unsigned char*>(data) - m_sprites, size);
}

void ZPrimControlBase::CleanSpriteBuffer()
{
    m_data->Reset(0, 0x4b000);
}

// The plain and raw pairs have no known Windows callers. SLUS retains all six.
inline SSpriteArrayElement* ZPrimControlBase::AllocSpriteArray(unsigned int count)
{
    return static_cast<SSpriteArrayElement*>(AllocSprites(count * sizeof(SSpriteArrayElement)));
}

SSpriteArrayElementUV* ZPrimControlBase::AllocSpriteArrayUV(unsigned int count)
{
    return static_cast<SSpriteArrayElementUV*>(AllocSprites(count * sizeof(SSpriteArrayElementUV)));
}

inline SSpriteArrayElementRaw* ZPrimControlBase::AllocSpriteArrayRaw(unsigned int count)
{
    return static_cast<SSpriteArrayElementRaw*>(AllocSprites(count * sizeof(SSpriteArrayElementRaw)));
}

unsigned int* ZPrimControlBase::AllocPrimList(unsigned int count)
{
    return static_cast<unsigned int*>(AllocSprites(count * sizeof(unsigned int)));
}

SSpriteArray* ZPrimControlBase::AllocSpriteArrays(unsigned int count)
{
    return static_cast<SSpriteArray*>(AllocSprites(count * sizeof(SSpriteArray)));
}

inline void ZPrimControlBase::FreeSpriteArray(SSpriteArrayElement* data, unsigned int count)
{
    FreeSprites(data, count * sizeof(SSpriteArrayElement));
}

void ZPrimControlBase::FreeSpriteArrayUV(SSpriteArrayElementUV* data, unsigned int count)
{
    FreeSprites(data, count * sizeof(SSpriteArrayElementUV));
}

inline void ZPrimControlBase::FreeSpriteArrayRaw(SSpriteArrayElementRaw* data, unsigned int count)
{
    FreeSprites(data, count * sizeof(SSpriteArrayElementRaw));
}

void ZPrimControlBase::FreePrimList(unsigned int* data, unsigned int count)
{
    FreeSprites(data, count * sizeof(unsigned int));
}

void ZPrimControlBase::FreeSpriteArrays(SSpriteArray* data, unsigned int count)
{
    FreeSprites(data, count * sizeof(SSpriteArray));
}

// Serialized plane lists may start two bytes past a word boundary.
#pragma pack(push, 1)
struct PrimPlane
{
    V3 normal;
    float distance;

    float SignedDistance(const float* position) const
    {
        return vdot(normal, position) + distance;
    }

    float ProjectedExtent(const float* axes, const float* extent) const
    {
        // Use the three axis triples in reverse order for extents x, y, z.
        V3 projection;
        vset(projection,
            axes[7] * normal[1] + axes[6] * normal[0] + axes[8] * normal[2],
            axes[4] * normal[1] + axes[3] * normal[0] + axes[5] * normal[2],
            axes[1] * normal[1] + axes[2] * normal[2] + axes[0] * normal[0]);
        float x = fast_fabs(projection[0] * extent[0]);
        float y = fast_fabs(projection[1] * extent[1]);
        float z = fast_fabs(projection[2] * extent[2]);
        return z + y + x;
    }
};

struct PrimPlaneList
{
    unsigned int count;

    const PrimPlane* Planes() const
    {
        return reinterpret_cast<const PrimPlane*>(this + 1);
    }

    static const PrimPlaneList* FromPrim(const ZPrimControlBase* control, const SPrimStrips* record)
    {
        return static_cast<const PrimPlaneList*>(control->GetPrimData(record->lInsideCheckData));
    }
};
#pragma pack(pop)

static inline void SetRange(SPrimLightOmni* output, const SPrimLightOmni* input)
{
    output->CopyColor(input);
    if (input->fFarRange - 1.0f < input->fNearRange)
        output->fNearRange = input->fFarRange - 1.0f;
    else
        output->fNearRange = input->fNearRange;
    output->fFarRange = input->fFarRange;
    output->fInverseFarMinusNear = output->InverseRange();
}

static inline void SetCone(SPrimLightSpot* output, const SPrimLightSpot* input)
{
    SetRange(output, input);
    output->fHotSpot = input->fHotSpot;
    output->fFallOff = input->fFallOff;
    output->fCosHotSpot = fast_cos(input->fHotSpot);
    output->fCosFallOff = fast_cos(input->fFallOff);
    if (input->fFallOff - input->fHotSpot != 0.0f)
        output->fLConst1 = output->InverseCosRange();
    else
        output->fLConst1 = 1.0f;
}

static inline void CopyPackedColorValue(unsigned int* output, const unsigned int* input)
{
    *output = *input;
}

static inline void UnpackLightColorValue(float* rgba, const unsigned int* input)
{
    LightRGB(rgba, *input, 1.0f / 255.0f);
    rgba[3] = int(*input >> 24) * (1.0f / 255.0f);
}

static inline float Limit(float value, float maximum)
{
    if (value < 0.0f)
        return 0.0f;
    if (value > maximum)
        return maximum;
    return value;
}

static inline float AttenuatedIntensity(const SPrimLightOmni* light, float distance)
{
    return Limit(light->Attenuation(distance), 1.0f) * light->fMultiplier;
}

unsigned int ZPrimControlBase::AddPrimDataUnique(const void* record, unsigned int size)
{
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    if (!base)
    {
        if (!m_recordStore)
        {
            REH2_UPRINTF("WARNING: Tried write buffer data but packbuffer and pack is zero");
            return 0;
        }
        return m_recordStore->StoreRecord(record, size);
    }
    unsigned char* begin = g_pSysInterface->m_renderer->m_primDataEnd;
    g_pSysInterface->m_renderer->m_primDataEnd += size;
    if (g_pSysInterface->m_renderer->m_primDataEnd > g_pSysInterface->m_renderer->m_primEnd)
    {
        printf("ERROR: Dynamic prim buffer too small!\n");
        ModuleDebugBreak();
    }
    memcpy(begin, record, size);
    return begin - base;
}

void* ZPrimControlBase::GetPrimData(unsigned int handle) const
{
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    if (!base)
    {
        if (!m_recordStore)
        {
            REH2_UPRINTF("WARNING: Tried to get buffer data pointer from offset %d but packbuffer and pack is zero",
                handle);
            return 0;
        }
        return m_recordStore->ResolveRecord(handle);
    }
    return base + handle;
}

unsigned int ZPrimControlBase::GetPrimOffset(const void* record) const
{
    const unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    if (!base)
    {
        REH2_UPRINTF("WARNING: Tried to get prim buffer offset when primbuffer is not installed");
        return 0;
    }
    return static_cast<const unsigned char*>(record) - base;
}

bool ZPrimControlBase::CheckInPrimBuffer(const void* record) const
{
    const unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    if (record >= base && base && record < base + ZSysMem::AllocSize(base))
        return true;
    return false;
}

bool ZPrimControlBase::IsPrimUnique(unsigned int handle) const
{
    const SPrimPackPrefix* base = reinterpret_cast<const SPrimPackPrefix*>(
        g_pSysInterface->m_renderer->m_primBuffer);
    return base->dataEndOffset < handle;
}

unsigned int ZPrimControlBase::GetPrimType(unsigned int handle)
{
    return static_cast<const SPrims*>(GetPrimData(handle))->lType;
}

unsigned int ZPrimControlBase::GetPrimColiBits(unsigned int handle)
{
    const SPrimStrips* prim = static_cast<const SPrimStrips*>(GetPrimData(handle));
    if (prim->lType != SPrimHeader::Strip)
        return 0;
    return prim->lColiBits;
}

bool ZPrimControlBase::CheckPointInsidePrim(unsigned int head, const float* point, float tolerance)
{
    const float* position = point;
    REH2_FOR_EACH_PRIM(this, const SPrimStrips, record, head)
    {
        if (record->lInsideCheckData)
        {
            const PrimPlaneList* list = PrimPlaneList::FromPrim(this, record);
            const PrimPlane* plane = list->Planes();
            unsigned int count = list->count;
            for (unsigned int i = 0; i != count; ++plane, ++i)
            {
                if (plane->SignedDistance(position) > -tolerance)
                    return false;
            }
        }
    }
    return true;
}

bool ZPrimControlBase::CheckBoxInsidePrim(unsigned int head, const float* axes,
    const float* center, const float* extent)
{
    const float* position = center;
    float maximum;
    REH2_LARGEST_EXTENT(maximum, extent);
    REH2_FOR_EACH_PRIM(this, const SPrimStrips, record, head)
    {
        if (record->lInsideCheckData)
        {
            const PrimPlaneList* list = PrimPlaneList::FromPrim(this, record);
            const PrimPlane* plane = list->Planes();
            unsigned int count = list->count;
            for (unsigned int i = 0; i != count; ++plane, ++i)
            {
                float distance = plane->SignedDistance(position);
                if (distance > maximum)
                    return false;
                if (distance > plane->ProjectedExtent(axes, extent))
                    return false;
            }
        }
    }
    return true;
}

static inline unsigned int BasePrimAt(const ZPrimControlBase* control,
    const SPrimPackPrefix* root, unsigned int index)
{
    const unsigned int* heads = static_cast<const unsigned int*>(control->GetPrimData(root->basePrimTableOffset));
    return heads[index];
}

unsigned int ZPrimControlBase::GetBasePrim(unsigned int index)
{
    const SPrimPackPrefix* root = static_cast<const SPrimPackPrefix*>(GetPrimData(0));
    return BasePrimAt(this, root, index);
}

unsigned int ZPrimControlBase::CopyBasePrim(unsigned int index)
{
    const SPrimPackPrefix* root = reinterpret_cast<const SPrimPackPrefix*>(
        g_pSysInterface->m_renderer->m_primBuffer);
    return CopyPrim(BasePrimAt(this, root, index), 0);
}

unsigned int ZPrimControlBase::CopyPrim(unsigned int head, unsigned int flags)
{
    unsigned int first = 0;
    unsigned int previous = 0;
    REH2_FOR_EACH_PRIM(this, const SPrims, source, head)
    {
        unsigned int copy = CopySinglePrim(head, flags);
        if (!first)
            first = copy;
        if (previous)
            static_cast<SPrims*>(GetPrimData(previous))->lNextPrim = copy;
        previous = copy;
    }
    return first;
}

bool ZPrimControlBase::CalcLightCenSize(const SPrims* prim, float* center, float* extent) const
{
    const SPrimLight* light = static_cast<const SPrimLight*>(prim);
    vset(center, 0.0f, 0.0f, 0.0f);
    float radius = 0.0f;
    if (light->lLightType <= SPrimLight::SpotSquare)
        radius = static_cast<const SPrimLightOmni*>(light)->fFarRange;
    vset(extent, radius, radius, radius);
    return true;
}

bool ZPrimControlBase::CalcPrimCenSize(unsigned int handle,
    float* center, float* extent)
{
    if (!handle)
        return false;
    SPrims* prim = static_cast<SPrims*>(GetPrimData(handle));
    if (prim->lType == SPrimHeader::Light)
        return CalcLightCenSize(prim, center, extent);
    SPrimStrips* record = static_cast<SPrimStrips*>(prim);
    record->CheckBoundsHeader();
    SPrimHeaderStrip* bounds = record->Bounds(this);
    V3 high;
    vcpy(high, bounds->vMax);
    V3 low;
    vcpy(low, bounds->vMin);
    BoundsFromMaximum(center, extent, high, low);
    return true;
}

void ZPrimControlBase::SetNrActiveSprites(unsigned int handle, unsigned int value)
{
    SPrimSpritesArray* record = static_cast<SPrimSpritesArray*>(GetPrimData(handle));
    record->lNrActiveSprites = value;
}

unsigned int ZPrimControlBase::CreateSpriteArray(unsigned int texture, unsigned int mode, SPRITETYPE kind)
{
    SPrimSpritesArray sprite;
    InitSpriteArray(sprite, texture, mode, kind);
    return AddPrimDataUnique(&sprite, sizeof(sprite));
}

unsigned int ZPrimControlBase::GetSubPrim(unsigned int head, unsigned int index)
{
    REH2_FOR_EACH_PRIM(this, const SPrims, record, head)
    {
        if (!index--)
            return head;
    }
    return 0;
}

unsigned int ZPrimControlBase::GetSubPrimUsingTexture(unsigned int head, const char* name)
{
    REH2_FOR_EACH_PRIM(this, const SPrims, record, head)
    {
        if (record->lTextureId & TextureId::Mask)
        {
            if (!name || !stricmp(name, "*"))
                return head;
            ZTextureBase* texture = g_pSysInterface->m_renderer->GetTexture(record->lTextureId);
            if (texture && !striwcmp(texture->GetName(), name))
                return head;
        }
    }
    return 0;
}

unsigned int ZPrimControlBase::GetPrimTextureId(unsigned int head, const char* name)
{
    unsigned int handle = GetSubPrimUsingTexture(head, name);
    if (!handle)
        return handle;
    return static_cast<const SPrims*>(GetPrimData(handle))->lTextureId;
}

ZTextureBase* ZPrimControlBase::GetTextureFromPrim(unsigned int handle)
{
    const SPrims* record = static_cast<const SPrims*>(GetPrimData(handle));
    return g_pSysInterface->m_renderer->GetTexture(record->lTextureId);
}

bool ZPrimControlBase::GetOmniLightData(unsigned int handle, SPrimLightOmni* output) const
{
    SPrimLightOmni* record = static_cast<SPrimLightOmni*>(GetPrimData(handle));
    GetLightOmniData(output, record);
    return true;
}

bool ZPrimControlBase::GetSpotLightData(unsigned int handle, SPrimLightSpot* output) const
{
    SPrimLightSpot* record = static_cast<SPrimLightSpot*>(GetPrimData(handle));
    GetLightSpotData(output, record);
    return true;
}

bool ZPrimControlBase::GetSpotLightSquareData(unsigned int handle, SPrimLightSpotSquare* output) const
{
    SPrimLightSpotSquare* record = static_cast<SPrimLightSpotSquare*>(GetPrimData(handle));
    GetLightSpotSquareData(output, record);
    return true;
}

bool ZPrimControlBase::GetDirectionalLightData(unsigned int handle, SPrimLightDirectional* output) const
{
    SPrimLightDirectional* record = static_cast<SPrimLightDirectional*>(GetPrimData(handle));
    GetLightDirectionalData(output, record);
    return true;
}

void ZPrimControlBase::GetLightData(SPrimLight* output, const SPrimLight* record) const
{
    output->CopyColor(record);
    output->lLightType = record->lLightType;
}

void ZPrimControlBase::GetLightOmniData(SPrimLightOmni* output, const SPrimLightOmni* record) const
{
    GetLightData(output, record);
    output->fNearRange = record->fNearRange;
    output->fFarRange = record->fFarRange;
    output->fInverseFarMinusNear = record->fInverseFarMinusNear;
}

void ZPrimControlBase::GetLightSpotData(SPrimLightSpot* output, const SPrimLightSpot* record) const
{
    GetLightOmniData(output, record);
    output->fFallOff = record->fFallOff;
    output->fHotSpot = record->fHotSpot;
    output->fCosFallOff = record->fCosFallOff;
    output->fCosHotSpot = record->fCosHotSpot;
    output->fLConst1 = record->fLConst1;
}

void ZPrimControlBase::GetLightSpotSquareData(SPrimLightSpotSquare* output, const SPrimLightSpotSquare* record) const
{
    GetLightSpotData(output, record);
    output->fAspect = record->fAspect;
}

void ZPrimControlBase::GetLightDirectionalData(SPrimLightDirectional* output, const SPrimLightDirectional* record) const
{
    GetLightData(output, record);
    output->lDiffuseColorBack = record->lDiffuseColorBack;
}

unsigned int ZPrimControlBase::CreateUserLight(unsigned int kind)
{
    unsigned int size = 0;
    switch (kind)
    {
    case SPrimLight::Omni: size = GetSizeOfLightOmni(); break;
    case SPrimLight::Spot: size = GetSizeOfLightSpot(); break;
    case SPrimLight::SpotSquare: size = GetSizeOfLightSpotSquare(); break;
    case SPrimLight::Directional:
        ModuleDebugBreak();
        break;
    }
    void* bytes = _alloca(size);
    memset(bytes, 0, size);
    unsigned int handle = AddPrimDataUnique(bytes, size);
    SPrimLight* record = static_cast<SPrimLight*>(GetPrimData(handle));
    record->lType = SPrimHeader::Light;
    record->lLightType = static_cast<unsigned char>(kind);
    return handle;
}

void ZPrimControlBase::ModifyOmniLight(unsigned int handle, const SPrimLightOmni* input)
{
    SPrimLightOmni* record = static_cast<SPrimLightOmni*>(GetPrimData(handle));
    ModifyOmniLight(record, input);
}

void ZPrimControlBase::ModifySpotLight(unsigned int handle, const SPrimLightSpot* input)
{
    SPrimLightSpot* record = static_cast<SPrimLightSpot*>(GetPrimData(handle));
    ModifySpotLight(record, input);
}

void ZPrimControlBase::ModifySpotLightSquare(unsigned int handle, const SPrimLightSpotSquare* input)
{
    SPrimLightSpotSquare* record = static_cast<SPrimLightSpotSquare*>(GetPrimData(handle));
    ModifySpotLightSquare(record, input);
}

void ZPrimControlBase::ModifyDirectional(unsigned int handle, const SPrimLightDirectional* input)
{
    SPrimLightDirectional* record = static_cast<SPrimLightDirectional*>(GetPrimData(handle));
    ModifyDirectionalLight(record, input);
}

void ZPrimControlBase::ModifyLight(SPrimLight* output, const SPrimLight* record)
{
    output->CopyColor(record);
}

void ZPrimControlBase::ModifyLightColor(unsigned int handle, float scale)
{
    SPrimLight* record = static_cast<SPrimLight*>(GetPrimData(handle));
    if (record->lControl & 1)
        return;
    record->lControl |= 1;
    PackedChannels color;
    color.rgb[0] = int(record->lDiffuseColor >> 16) & 255;
    color.rgb[1] = int(record->lDiffuseColor >> 8) & 255;
    color.rgb[2] = record->lDiffuseColor & 255;
    color.alpha = int(record->lDiffuseColor >> 24);
    vscalar(color.rgb, scale);
    color.alpha *= scale;
    record->lDiffuseColor = PackColor(color);
}

void ZPrimControlBase::ModifyOmniLight(SPrimLightOmni* output, const SPrimLightOmni* input)
{
    SetRange(output, input);
}

void ZPrimControlBase::ModifySpotLight(SPrimLightSpot* output, const SPrimLightSpot* input)
{
    SetCone(output, input);
}

void ZPrimControlBase::ModifySpotLightSquare(SPrimLightSpotSquare* output, const SPrimLightSpotSquare* input)
{
    SetCone(output, input);
    output->fAspect = input->fAspect;
}

void ZPrimControlBase::ModifyDirectionalLight(SPrimLightDirectional* output, const SPrimLightDirectional* input)
{
    output->CopyColor(input);
    output->lDiffuseColorBack = input->lDiffuseColorBack;
}

void ZPrimControlBase::ColorUTOIU(unsigned int* output, const unsigned int* input) const
{
    CopyPackedColorValue(output, input);
}

void ZPrimControlBase::ColorIUTOU(unsigned int* output, const unsigned int* input) const
{
    CopyPackedColorValue(output, input);
}

void ZPrimControlBase::ColorFVTOIU(unsigned int* output, const float* rgba) const
{
    unsigned int packed = static_cast<int>(rgba[3] * -255.0f);
    packed = (packed << 8) + static_cast<int>(rgba[0] * -255.0f);
    packed = (packed << 8) + static_cast<int>(rgba[1] * -255.0f);
    *output = static_cast<int>(rgba[2] * 255.0f) - (packed << 8);
}

void ZPrimControlBase::ColorIUTOFV(float* rgba, const unsigned int* input) const
{
    UnpackLightColorValue(rgba, input);
}

void ZPrimControlBase::ColorUTOFV(float* rgba, const unsigned int* input) const
{
    UnpackLightColorValue(rgba, input);
}

float ZPrimControlBase::GetLightIntensity(unsigned int handle, float distance) const
{
    const SPrimLight* light = static_cast<const SPrimLight*>(GetPrimData(handle));
    float factor;
    switch (light->lLightType)
    {
    case SPrimLight::Directional: factor = light->fMultiplier; break;
    case SPrimLight::Spot: factor = AttenuatedIntensity(static_cast<const SPrimLightOmni*>(light), distance); break;
    case SPrimLight::Omni: factor = AttenuatedIntensity(static_cast<const SPrimLightOmni*>(light), distance); break;
    case SPrimLight::SpotSquare: factor = AttenuatedIntensity(static_cast<const SPrimLightOmni*>(light), distance); break;
    default: factor = distance; break;
    }
    unsigned int total = (int(light->lDiffuseColor >> 16) & 255)
                       + (int(light->lDiffuseColor >> 8) & 255) + (light->lDiffuseColor & 255);
    return factor * static_cast<double>(total);
}

void ZPrimControlBase::SetPrimFrameNr(const ZBaseGeom* descriptor, float value)
{
    if (descriptor->DrawId())
        g_pSysInterface->m_currentRender->m_cache->GetDrawEntry(descriptor)->m_fFrameNr = value;
}

bool ZPrimControlBase::GetPrimTextureAnimData(unsigned int handle, unsigned int* count) const
{
    return false;
}
