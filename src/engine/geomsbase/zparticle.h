#ifndef REH2_ZPARTICLE_H
#define REH2_ZPARTICLE_H

#include "engine/geomsbase/zstdobj.h"
#include "engine/timetype.h"
#include "engine/drawing/spritearray.h"

// Field names are provisional. Both PS2 constructors call the ZSTDOBJ base.
#pragma pack(push, 1)
class ZParticleTemplate : public ZSTDOBJ
{
public:
    enum { TypeID = 0x2000e5 };

    ZParticleTemplate(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZParticleTemplate();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);

    static REFTAB* GetTemplateList();
    static REF __fastcall FindTemplate(const MYSTR& name);
    void CreateColorTable();
    // The Windows getter name is provisional. The PS2 caller reads the field inline.
    unsigned int GetIndex() const { return m_index; }
    void GetController(REF* controller, unsigned int* index);

private:
    friend class ZParticleController;
    friend class ZParticleTemplateColorScale;

    enum { ColorKeys = 8, ColorSamples = 128 };

    V3 m_gravity;
    float m_drag;
    float m_lifetime;
    float m_variation;
    float m_scale;
    float m_growth;
    float m_angle;
    float m_spinBase;
    REF m_template;
    unsigned int m_maxParticles;
    char* m_templateName;
    unsigned int m_spriteHandle;
    char* m_colorFile;
    float m_spawnChance;
    float m_colors[4 * ColorKeys];
    unsigned int* m_colorTable;
    V3 m_scaledGravity;
    unsigned int m_index;
};
#pragma pack(pop)

template <class T, unsigned int Capacity>
class ZTFixedAlloc
{
public:
    ZTFixedAlloc()
    {
        for (unsigned int i = 0; i < Capacity; ++i)
            m_free[i] = &m_blocks[i] - m_blocks;
        m_count = Capacity;
    }

    T* Block(unsigned int index)
    {
        if (!index)
            return 0;
        return &m_blocks[index - 1];
    }

    void Free(T* block) { m_free[m_count++] = block - m_blocks; }

    unsigned int Available() const { return m_count; }

    T* Alloc()
    {
        return &m_blocks[m_free[--m_count]];
    }

    unsigned int Index(T* block)
    {
        return block + 1 - m_blocks;
    }

private:
    T m_blocks[Capacity];
    unsigned int m_free[Capacity];
    unsigned int m_count;
};

#pragma pack(push, 1)
class ZParticleController : public ZSTDOBJ
{
public:
    enum { TypeID = 0x2000e4 };

    ZParticleController(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZParticleController();
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void ClassInit();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position);
    virtual unsigned int AddParticleTemplate(REF ref, unsigned int maxParticles);
    virtual void CreateParticle(unsigned int index, const float* position, const float* velocity,
        TIMETYPE start, TIMETYPE current);

private:
    struct SParticle
    {
        REF ref;
        TIMETYPE current;
        TIMETYPE start;
        TIMETYPE end;
        V3 c1;
        V3 c2;
    };
    struct SParticleBlock
    {
        enum { ParticlesPerBlock = 64 };
        unsigned int previous;
        unsigned int count;
        unsigned int active;
        unsigned int particles[ParticlesPerBlock];
        SSpriteArrayElement sprites[ParticlesPerBlock];
        SSpriteArray array;
    };
    struct TemplateEntry
    {
        REF ref;
        unsigned int block;
    };

    enum { TemplateCount = 128, BlockCount = 64,
           ParticleCount = BlockCount * SParticleBlock::ParticlesPerBlock };
    SParticle m_particles[ParticleCount];
    unsigned int m_next;
    TemplateEntry m_templates[TemplateCount];
    typedef ZTFixedAlloc<SParticleBlock, BlockCount> BlockPool;
    BlockPool* m_blocks;
    unsigned short m_activate;
    unsigned int m_unknown_28422;
};
#pragma pack(pop)

#endif
