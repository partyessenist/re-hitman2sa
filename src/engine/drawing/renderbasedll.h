#ifndef REH2_RENDERBASEDLL_H
#define REH2_RENDERBASEDLL_H

#include "engine/zstdlib/dllbase.h"
#include "engine/zstdlib/reftab.h"

// SLUS types 1211 and 1212 in FDR 1752. Windows retains the empty
// two-argument base slot. The callback calling convention is provisional.
enum GLOBALMESSAGE { NONE, INSERTDISC, READRETRY, READERROR, WAITSTABLE };
typedef GLOBALMESSAGE (__cdecl *GLOBALMESSAGECALLBACK)(void*);

class ZCollisionBase;
class ZRender;
class ZTextureManagerWintel;
class ZPrimControlBase;
class ZBitmap;
class ZRagdollContainer;
class ZBoneModifyBase;
class ZSaveGame;
class ZLoadGame;
class ZTextureBase;

#pragma pack(push, 1)
class ZRenderBaseDll : public ZDllBase
{
    friend class ZRender;
    friend class ZCollisionBase;
    friend class ZCollisionWintel;
    friend class ZDrawBaseGeoms;
    friend class ZDrawBaseGeomsD3D;
    friend class ZRenderD3DWindowState;
    friend class ZRenderD3DResourceParent;
    friend class ZRenderD3DResource;
    friend class ZRenderD3DTextureManager;
    friend class ZPrimControlBase;
public:
    ZRenderBaseDll();
    virtual ~ZRenderBaseDll();
    virtual bool CleanupBeforeCloseDown();
    virtual void Init();
    virtual void End() {}
    virtual void PushScene(const char* scene);
    virtual void PopScene();
    virtual bool Save(ZSaveGame* serializer);
    virtual bool Load(ZLoadGame* serializer);
    virtual void Load2(ZLoadGame* serializer);
    virtual void ParseOptions();
    virtual int PackPrimBuffer(unsigned int* result, char*, unsigned int)
    {
        *result = 0;
        return 0;
    }
    virtual void RestorePrimBuffer(char*) {}
    // SLUS SetupWindow returns its ZRenderDraw. Direct3D returns null.
    virtual ZRender* SetupWindow(void*) { return 0; }
    virtual void SetActiveAxis(unsigned int index);
    virtual void Cleanup();
    virtual void InitCollision() = 0;
    virtual void InitPrimPack();
    virtual void InstallPrimBuffer(void* data, unsigned int size);
    virtual void SetGlobalMessage(GLOBALMESSAGECALLBACK, void*) {}
    virtual void InitTexturePack();
    virtual void InstallTextureBuffer(void* data, unsigned int size);
    virtual void SetPopSceneFade(float value, unsigned int color);
    virtual ZTextureBase* GetTexture(unsigned int texture);
    virtual unsigned int ReserveTexture(unsigned int, unsigned int) { return 0; }
    virtual void UpdateTexture(unsigned int, const ZBitmap*) {}
    virtual ZBoneModifyBase* CreateBoneModifier(unsigned int boneCount);
    virtual void InitBoneModifier();
    virtual ZRagdollContainer* GetRagdollContainer();
    virtual void CalcRoutsTable() {}
    virtual void SetTextureLevel(int level);
    virtual void* GetTextureData(unsigned int offset);
    ZTextureManagerWintel* GetTextureManager() const { return m_textureManager; }

protected:
    friend class ZRenderD3DWindowState;
    unsigned int m_activeAxis;
    int m_unknown_0010;
    ZTextureManagerWintel* m_textureManager;

public:
    // Shared renderer services. Their original access level is unknown.
    ZPrimControlBase* m_frame;
    ZCollisionBase* m_collision;

protected:
    // Byte offsets on both targets. Field names and byte signedness are provisional.
    unsigned char* m_primBuffer;
    unsigned char* m_primEnd;
    unsigned char* m_primDataEnd;
    unsigned char* m_textureBuffer;
    unsigned char* m_textureEnd;
    unsigned char* m_textureDataEnd;
    ZRagdollContainer* m_ragdollContainer;
    int m_textureLevel;
    LINKREFTAB m_levels;
    class TextureStore;
    TextureStore* m_textureStore;
    unsigned char m_stereoView;
    unsigned char m_disableDXT;
    unsigned char m_disablePal;
    unsigned char m_disableWBuffer;
    unsigned char m_disableMultitexture;
    unsigned char m_flag;
    unsigned char m_trilinearFiltering;
    unsigned char m_disableHardwareTnL;
    unsigned char m_disableEMBM;
    unsigned char m_tripleBuffering;
    unsigned char m_debugVideo;
    unsigned char m_disableNVExt;
    unsigned char m_disableVSync;
    unsigned char m_disablePolyLimit;
    bool m_showFrameRate;
    unsigned char m_hitman2;
    unsigned int m_color;
    unsigned int m_transitionColor;
    float m_transitionValue;
    bool m_transitionActive;
    unsigned int m_multisample;
    unsigned int m_refreshRate;
    unsigned int m_anisotropic;
    float m_gammaValue;
    unsigned char m_unknown_0099[0x10];
};
#pragma pack(pop)

#endif
