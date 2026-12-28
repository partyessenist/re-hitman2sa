#ifndef REH2_SHADOWLIST_H
#define REH2_SHADOWLIST_H

class ZBaseGeom;
class CListUser;
class ZDrawBaseGeoms;

// Provisional record names. Both platforms use a leading set count,
// followed by set headers, caster headers and receiver pointer runs.
struct ShadowSetHeader
{
    ZBaseGeom* light;
    ShadowSetHeader* next;
    int casterCount;
};

struct ShadowCasterHeader
{
    ZBaseGeom* caster;
    int receiverCount;
};

class ZShadowListBuild
{
public:
    void Init(void* buffer, int byteSize);
    void SetDrawBaseGeoms(ZDrawBaseGeoms* draw) { m_draw = draw; }
    void InitForNewLight();
    bool CheckShadow(ZBaseGeom* light, float* lightCenter, ZBaseGeom* caster,
        float* casterCenter, ZBaseGeom* receiver);
    // Earlier Windows versions use this three-geometry test. The name
    // follows the related five-argument SLUS routine.
    bool CheckShadow(ZBaseGeom* light, ZBaseGeom* caster, ZBaseGeom* receiver);
    void AddReceiver(ZBaseGeom* receiver);
    void AddCaster(ZBaseGeom* caster);
    bool NewSetBegin(ZBaseGeom* light);
    void NewSetEnd();
    bool NewCasterBegin(ZBaseGeom* caster);
    void NewCasterEnd();
    void RegisterReceiver(ZBaseGeom* receiver);
    void Compile();
    void ProcessLight(CListUser* lists, ZBaseGeom* light);
    void ProcessEnvironment();

private:
    // SLUS keeps these arrays at buffer+0x1000 and +0x1200.
    // Windows allocates them inside the builder.
    enum { CandidateCapacity = 128 };
    ZBaseGeom* m_receivers[CandidateCapacity];
    ZBaseGeom* m_casters[CandidateCapacity];
    int* m_begin;
    ZBaseGeom** m_receiverBase;
    ShadowSetHeader* m_set;
    ShadowCasterHeader* m_caster;
    int m_setCount;
    int m_casterCount;
    int m_receiverCount;
    unsigned char* m_current;
    unsigned char* m_end;
    ZDrawBaseGeoms* m_draw;
};

class ZShadowListUser
{
public:
    void Init(void* buffer);
    int GetNumSets();
    ShadowSetHeader* GetSetHeader();
    ShadowCasterHeader* GetCasterHeader();
    ZBaseGeom* GetReceiver();
    ZBaseGeom** GetReceiverBase(int count);

private:
    int* m_begin;
    unsigned char* m_current;
};

#endif
