#ifndef REH2_ZPRIMCONTROLWINTEL_H
#define REH2_ZPRIMCONTROLWINTEL_H

#include "engine/drawing/zprimcontrolbase.h"

// Both Windows backends use zprimcontrolwintel.cpp. The class spelling
// is inferred from this path and the corresponding ZPrimControlPS2.
#pragma pack(push, 1)
class ZPrimControlWintel : public ZPrimControlBase
{
public:
    ZPrimControlWintel(bool value);
    virtual ~ZPrimControlWintel();
    virtual void ReadMeshAttribute(unsigned int handle, unsigned int kind, void* output, unsigned int count);
    virtual void ProcessMesh(ZRenderD3DTriangleSink* sink, SPrimStrips* record);
    virtual void ProcessMeshes(ZRenderD3DTriangleSink* sink, unsigned int head, unsigned int flags);
    virtual bool HasKeys(unsigned int handle);
    virtual unsigned int GetPrimSize(const SPrims* prim) const;
    virtual unsigned int CopySinglePrim(unsigned int handle, unsigned int flags);
    virtual unsigned int GetNumEntries(unsigned int handle, unsigned int kind);
    virtual void SetPrimExtraData(unsigned int handle, unsigned int kind, const void* input, unsigned int count);
    virtual void SetSubPrimOnTop(unsigned int head, unsigned int target);
    virtual int GetNrBones(unsigned int handle);
    virtual const ZBone* GetLocalPrimBones(unsigned int handle);
    virtual const float* GetLocalPrimBonesQuats(unsigned int handle);
    virtual const ZBone* GetGlobalPrimBones(unsigned int handle);
    virtual const float* GetConvBones(unsigned int handle) const;
    virtual const SBoneDefinition* GetBoneDefinitions(unsigned int handle);
    virtual const unsigned char* GetBoneIdToIndexLookup(unsigned int handle);
    virtual unsigned int GetVerticesXYZ(unsigned int handle, float* output, unsigned int count);
    virtual void GetVerticesColor(unsigned int handle, unsigned int* output, unsigned int count) const;
    virtual bool GetPrimVertAnim(unsigned int handle, unsigned int* first, unsigned int* step, unsigned int* count);
    virtual bool GetPrimTextureAnimData(unsigned int handle, unsigned int* count) const;
    virtual void SetPrimTextureFrameNr(const ZBaseGeom* descriptor, float value);
    virtual void CopyPrimDrawMode(unsigned int destination, unsigned int source);
    virtual void SetActiveNrTriangles(unsigned int handle, unsigned int count);
    virtual unsigned int GetActiveNrTriangles(unsigned int handle);
    virtual float* GetPrimSplineVertices(unsigned int handle);
    virtual int* GetPrimSplineIndices(unsigned int handle);
};
#pragma pack(pop)

#endif
