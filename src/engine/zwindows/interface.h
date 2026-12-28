#ifndef REH2_ZWINDOWS_INTERFACE_H
#define REH2_ZWINDOWS_INTERFACE_H

#include "engine/ref.h"
#include "engine/drawing/spritearray.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/zstdlib/zstring.h"

class ZWINDOWS;
struct ZWMEVENT;

// Layout from the SetMousePos stack record. The helper boundaries are inferred.
struct SMouseColi
{
    explicit SMouseColi(ZCAMERA* view)
    {
        ref = 0;
        position[2] = 1e38f;
        camera = view;
    }

    bool CloserHit(const float* low, const float* high, float depth) const;
    void SetTarget(ZGEOM* target);

    REF ref;
    float position[3];
    ZCAMERA* camera;
};

// Partial Windows interface. GetSystem is the first slot following ZGROUP.
class ZWINGROUP : public ZGROUP
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x10002e };

    ZWINGROUP(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void ClassInit();
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void SetPos(const float* position);
    virtual void PrintStatus(int indent, int flags) const;

    virtual ZWINDOWS* GetSystem();
    virtual bool WndMessage(ZWMEVENT*);
    virtual void GetMouseColi(SMouseColi*, float*, float*);
    virtual void RecalcMaxMin();
    virtual void CalcRealCenSize(float*, float*) const;

    ZWINDOWS* m_system;
};

// Partial window object. Cached transform and ownership names are inferred.
class ZWINOBJ : public ZSTDOBJ
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x20002c };

    ZWINOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZWINOBJ();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void Hide(bool hide);
    virtual void SetMat(const float* matrix);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void ClassInit();
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void PrintStatus(int, int) const;
    virtual void CalcCenSize();
    void LoadInit();
    void DrawSpriteArrays(ZRender*, const float* axes, const float* position, const float* center, float radius);
    void CalcPosScale(ZCAMERA* camera, const float* matrix, const float* position,
        float (&pos)[3], float (&scale)[3], float (&axes)[9]);
    unsigned int GetTexture(unsigned int index);
    void UpdateSpriteColors();

    virtual unsigned int CreateSpriteArray(unsigned int texture, unsigned int mode, SPRITETYPE type);
    virtual void FreeSpriteArray(unsigned int);
    virtual void DrawRaw(ZRender*, const float*, const float*, const float*, float);
    virtual void RecalcMaxMin();
    virtual void GetMouseColi(SMouseColi*, float*, float*);

    virtual void RemoveGeometry();
    virtual void SaveGeometry(ZSaveGame*);
    virtual void LoadGeometry(ZLoadGame*);
    virtual void SetDrawMode(unsigned int mode, int);
    virtual unsigned int CalcDrawMode(int mode, int alpha) const;
    virtual void SetDrawing();
    virtual void SetColor(const float*);
    virtual void SetColor(unsigned int);
    virtual void SetAlpha(unsigned int);
    virtual void SetScale(float*, bool);
    virtual void SetAlignment(unsigned int);
    virtual unsigned int GetAlignment() const { return m_alignment; }
    virtual void SetPos(const float* position);
    virtual void SetPos(float x, float y, float z)
    {
        float position[3] = { x, y, z };
        SetPos(position);
    }
    virtual void SetType(unsigned int type) { m_type = type; }
    virtual unsigned int GetDrawMode() const;

    unsigned int m_color;
    unsigned int m_drawMode;
    unsigned int m_alignment;
    unsigned int m_type;
    float m_scale[2];
    SSpriteArrayElementUV* m_sprites;
    unsigned int m_spriteCount;
    unsigned int m_arrayCount;
    unsigned int* m_handles;
    SSpriteArray* m_arrays;
    float m_offset[2];
    float m_lastPosition[3];
    float m_matrix[9];
    float m_drawPosition[3];
    float m_drawScale[3];
    unsigned char m_alpha;
    bool m_positionChanged;
    bool m_shared;
    unsigned char m_unknown_0097;
};

// Provisional field names. Signs follow the Windows loads in CreateGeometry.
// The earlier Windows font uses 48-byte records with float metrics
// and the texture at +0x2c. Retail packs those metrics into bytes.
struct SCharInfo
{
    unsigned int code, texture;
    signed char u0, v0, u1, v1;
    unsigned char width, height;
    signed char x, y, advance, lineHeight;
};

// Slot names follow ZTTFONT. Return types remain provisional.
class ZFONT : public ZWINOBJ
{
public:
    ZFONT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void CopyDataBlock(DBLK*);
    virtual unsigned int GetNumTextures() = 0;
    virtual const SCharInfo* GetCharInfo(unsigned int) const = 0;
    virtual int GetMaxHeight() = 0;
    virtual bool ContainsChar(unsigned int) const = 0;
    virtual int GetKerning(unsigned int, unsigned int) = 0;
};

class ZCHAROBJ : public ZWINOBJ
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x20002d };

    ZCHAROBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZCHAROBJ();
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void CopyDataBlock(DBLK*);
    virtual void SetFont(ZFONT*);
    virtual bool SetText(const char* text);
    virtual bool SetTextId(const char* group, const char* id);
    virtual void Clear();
    virtual int GetCharPosition(int index);

    bool IsTexturedChar(int c) const;
    void AlignFaces(int width, int count, SSpriteArrayElementUV* end);
    void MakeFace(int*& indices, float*& vertices, int& first, float x0, float x1, float y0, float y1);
    bool CreateGeometry();

    int m_lineSpacing;
    char* m_text;
    MYSTR m_textId;
    ZFONT* m_font;
    int m_tabWidth;
};

#endif
