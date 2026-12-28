#ifndef REH2_ZPRIMCONTROLBASE_H
#define REH2_ZPRIMCONTROLBASE_H

#include "engine/drawing/prims.h"
#include "engine/timetype.h"
#include "engine/zstdlib/boneanim.h"

#pragma pack(push, 1)
struct ZBone
{
    M33 m_matrix;
    V3 m_position;
};
#pragma pack(pop)

// Local transforms share the 48-byte stride and position offset of ZBone.
// The root holds a matrix. Other bones use the first four floats.
struct ZBoneQuat
{
    union
    {
        M33 m_matrix;
        Q4 m_rotation;
    };
    V3 m_position;
};

struct ZBlendBone
{
    Q4 m_rotation;
    V3 m_position;
    BONEANIM m_anim;
    TIMETYPE m_blendStart;
};

// PS2 STABS in zanimfile.cpp and zbasegeom.cpp. The Windows callers use
// a 48-byte stride and access Center, lPrevBoneNr, Size and Name.
struct SBoneDefinition
{
    V3 Center;
    unsigned int lPrevBoneNr;
    V3 Size;
    char Name[18];
    unsigned char Id;
    unsigned char BodyPart;
};

#pragma pack(push, 1)

class ZRenderD3DTriangleSink;
class ZOffsetAlloc;
class ZBaseGeom;
class ZTextureBase;

// The three initial virtuals are Windows-specific. VC6 puts the pointer
// overloads of Modify*Light immediately before their handle overloads.
class ZPrimControlBase
{
public:
    // Provisional names. GetNumEntries and SetPrimExtraData take a
    // single kind. CopySinglePrim tests a mask of the vertex attributes.
    enum
    {
        PositionData = 1, ColorData = 2, NormalData = 4, UVData = 8, IndexData = 16,
        VertexData = PositionData | ColorData | NormalData | UVData
    };

    ZPrimControlBase(bool value);
    unsigned int GetPrimColiBits(unsigned int handle);
    void* AllocSprites(unsigned int size);
    void FreeSprites(void* data, unsigned int size);
    SSpriteArrayElement* AllocSpriteArray(unsigned int count);
    SSpriteArrayElementUV* AllocSpriteArrayUV(unsigned int count);
    SSpriteArrayElementRaw* AllocSpriteArrayRaw(unsigned int count);
    unsigned int* AllocPrimList(unsigned int count);
    SSpriteArray* AllocSpriteArrays(unsigned int count);
    void FreeSpriteArray(SSpriteArrayElement*, unsigned int count);
    void FreeSpriteArrayUV(SSpriteArrayElementUV*, unsigned int count);
    void FreeSpriteArrayRaw(SSpriteArrayElementRaw*, unsigned int count);
    void FreePrimList(unsigned int*, unsigned int count);
    void FreeSpriteArrays(SSpriteArray*, unsigned int count);
    virtual void ReadMeshAttribute(unsigned int, unsigned int, void*, unsigned int);
    virtual void ProcessMesh(ZRenderD3DTriangleSink* sink, SPrimStrips* record) = 0;
    virtual void ProcessMeshes(ZRenderD3DTriangleSink* sink, unsigned int head, unsigned int flags) = 0;
    virtual void* GetPrimData(unsigned int handle) const;
    virtual unsigned int GetPrimOffset(const void* record) const;
    virtual bool CheckInPrimBuffer(const void* record) const;
    virtual bool IsPrimUnique(unsigned int handle) const;
    virtual bool CheckPointInsidePrim(unsigned int head, const float* point, float tolerance);
    virtual bool CheckBoxInsidePrim(unsigned int head, const float* axes, const float* center, const float* extent);
    virtual void CleanSpriteBuffer();
    virtual unsigned int AddPrimDataUnique(const void* record, unsigned int size);
    virtual unsigned int GetPrimType(unsigned int handle);
    virtual bool HasKeys(unsigned int handle) = 0;
    virtual unsigned int GetPrimSize(const SPrims*) const { return 0; }
    virtual unsigned int GetSubPrim(unsigned int head, unsigned int index);
    virtual unsigned int CopySinglePrim(unsigned int handle, unsigned int flags) = 0;
    virtual unsigned int GetNumEntries(unsigned int handle, unsigned int kind) = 0;
    virtual unsigned int CopyPrim(unsigned int head, unsigned int flags);
    virtual void SetPrimExtraData(unsigned int, unsigned int, const void*, unsigned int);
    virtual void SetSubPrimOnTop(unsigned int head, unsigned int target) = 0;
    virtual bool ExtraDataSupport() { return true; }
    virtual unsigned int CreateUserLight(unsigned int kind);
    virtual bool GetOmniLightData(unsigned int handle, SPrimLightOmni* output) const;
    virtual bool GetSpotLightData(unsigned int handle, SPrimLightSpot* output) const;
    virtual bool GetSpotLightSquareData(unsigned int handle, SPrimLightSpotSquare* output) const;
    virtual bool GetDirectionalLightData(unsigned int handle, SPrimLightDirectional* output) const;
    virtual void ModifyLightColor(unsigned int handle, float scale);
    virtual void ModifyOmniLight(unsigned int handle, const SPrimLightOmni* input);
    virtual void ModifySpotLight(unsigned int handle, const SPrimLightSpot* input);
    virtual void ModifySpotLightSquare(unsigned int handle, const SPrimLightSpotSquare* input);
    virtual void ModifyDirectional(unsigned int handle, const SPrimLightDirectional* input);
    virtual int GetNrBones(unsigned int handle) = 0;
    virtual const ZBone* GetLocalPrimBones(unsigned int handle) = 0;
    // The primitive stores four quaternion and three position components per bone.
    virtual const float* GetLocalPrimBonesQuats(unsigned int handle) = 0;
    virtual const ZBone* GetGlobalPrimBones(unsigned int handle) = 0;
    virtual const float* GetConvBones(unsigned int handle) const = 0;
    virtual const SBoneDefinition* GetBoneDefinitions(unsigned int handle) = 0;
    virtual const unsigned char* GetBoneIdToIndexLookup(unsigned int handle) = 0;
    virtual unsigned int GetVerticesXYZ(unsigned int handle, float* output, unsigned int count) = 0;
    virtual void GetVerticesColor(unsigned int handle, unsigned int* output, unsigned int count) const = 0;
    virtual bool GetPrimVertAnim(unsigned int handle, unsigned int* first, unsigned int* step, unsigned int* count) = 0;
    virtual void SetPrimFrameNr(const ZBaseGeom* descriptor, float value);
    virtual bool GetPrimTextureAnimData(unsigned int handle, unsigned int* count) const;
    virtual void SetPrimTextureFrameNr(const ZBaseGeom*, float);
    virtual unsigned int GetPrimTextureId(unsigned int head, const char* name);
    virtual unsigned int GetSubPrimUsingTexture(unsigned int head, const char* name);
    virtual void CopyPrimDrawMode(unsigned int, unsigned int) {}
    virtual void SetActiveNrTriangles(unsigned int, unsigned int) {}
    virtual unsigned int GetActiveNrTriangles(unsigned int) { return 0; }
    virtual ZTextureBase* GetTextureFromPrim(unsigned int handle);
    virtual float* GetPrimSplineVertices(unsigned int handle) = 0;
    virtual int* GetPrimSplineIndices(unsigned int handle) = 0;
    virtual void SetNrActiveSprites(unsigned int handle, unsigned int value);
    virtual unsigned int CreateSpriteArray(unsigned int texture, unsigned int mode, SPRITETYPE kind);
    virtual unsigned int CopyBasePrim(unsigned int index);
    virtual unsigned int GetBasePrim(unsigned int index);
    virtual bool CalcPrimCenSize(unsigned int handle, float* center, float* extent);
    virtual unsigned int GetSizeOfLightOmni() const { return sizeof(SPrimLightOmni); }
    virtual unsigned int GetSizeOfLightSpot() const { return sizeof(SPrimLightSpot); }
    virtual unsigned int GetSizeOfLightSpotSquare() const { return sizeof(SPrimLightSpotSquare); }
    virtual unsigned int GetSizeOfLightDirectional() { return sizeof(SPrimLightDirectional); }
    virtual void ColorIUTOU(unsigned int* output, const unsigned int* input) const;
    virtual void ColorUTOIU(unsigned int* output, const unsigned int* input) const;
    virtual void ColorFVTOIU(unsigned int* output, const float* rgba) const;
    virtual void ColorIUTOFV(float* rgba, const unsigned int* input) const;
    virtual void ColorUTOFV(float* rgba, const unsigned int* input) const;
    virtual float GetLightIntensity(unsigned int handle, float distance) const;
    virtual void ModifyLight(SPrimLight* output, const SPrimLight* record);
    virtual void ModifyOmniLight(SPrimLightOmni* output, const SPrimLightOmni* input);
    virtual void ModifySpotLight(SPrimLightSpot* output, const SPrimLightSpot* input);
    virtual void ModifySpotLightSquare(SPrimLightSpotSquare* output, const SPrimLightSpotSquare* input);
    virtual void ModifyDirectionalLight(SPrimLightDirectional* output, const SPrimLightDirectional* input);
    virtual void GetLightData(SPrimLight* output, const SPrimLight* record) const;
    virtual void GetLightOmniData(SPrimLightOmni* output, const SPrimLightOmni* record) const;
    virtual void GetLightSpotData(SPrimLightSpot* output, const SPrimLightSpot* record) const;
    virtual void GetLightSpotSquareData(SPrimLightSpotSquare* output, const SPrimLightSpotSquare* record) const;
    virtual void GetLightDirectionalData(SPrimLightDirectional* output, const SPrimLightDirectional* record) const;
    virtual bool CalcLightCenSize(const SPrims* prim, float* center, float* extent) const;
    virtual ~ZPrimControlBase();

private:
    class RecordStore;
    RecordStore* m_recordStore;
    ZOffsetAlloc* m_data;
    unsigned char m_sprites[0x4b000];
};
#pragma pack(pop)

inline void ZPrimControlBase::ReadMeshAttribute(unsigned int, unsigned int, void*, unsigned int) {}
inline void ZPrimControlBase::SetPrimExtraData(unsigned int, unsigned int, const void*, unsigned int) {}
inline void ZPrimControlBase::SetPrimTextureFrameNr(const ZBaseGeom*, float) {}

#endif
