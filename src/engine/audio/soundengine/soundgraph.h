#ifndef REH2_SOUND_GRAPH_H
#define REH2_SOUND_GRAPH_H

#include "engine/zstdlib/reftab.h"

class ZGATE;
class ZROOM;

#pragma pack(push, 1)
struct SExit
{
    REF gate;
    REF other;
    float adjustment;
    unsigned char unknown_000c[8];
    float vertices[2][4][3];
    float center[2][3];
    float normal[2][3];
};

struct SExitPair
{
    unsigned int first;
    unsigned int second;
    float distance;
};

// Windows uses 5 for environment morphing and 7 for the gate angle.
// SLUS emits 5 for the angle instead.
struct SoundFilter
{
    enum
    {
        Exit = 1,
        Reverb = 2,
        DefaultReverb = 3,
        MorphReverb = 5,
        GateAngle = 7
    };
};

struct SPath
{
    struct Node
    {
        unsigned int index;
        int type;
        float cosine;
    };

    unsigned char newChain;
    unsigned int previousChain;
    unsigned int chainKeys[8];
    int count;
    Node nodes[8];
};

class ZSoundGraph
{
public:
    ZSoundGraph();
    virtual ~ZSoundGraph();
    virtual void Initialize();
    virtual void CleanUp();
    virtual void GetAudiable(ZROOM*, REFTAB32&, REFTAB32&);
    virtual bool TestRooms(unsigned int, unsigned int, bool);
    virtual bool TestRooms(float*, float*, unsigned int, unsigned int, unsigned int, float&);
    void InstallLoadedGraph(char*, int);
    void GetGateVertices(SExit*, unsigned int, float*, float*, float*, float*, float*, float*, bool);
    ZGATE* GetRoomGate(SExitPair*, unsigned int);
    SExit* GetRoomExit(SExitPair*, unsigned int);
    unsigned int* GetConnection(unsigned int index);
    int FindChain(SPath*, int, SPath*);
    void CopyChain(SPath*, SPath*);
    bool GetGateEnvironment(ZROOM*, float*, unsigned int&, float&);
    bool TestGraph(unsigned int, unsigned int, unsigned int&, SPath*, float&, float*);

    struct Room
    {
        unsigned int count;
        unsigned int offset;
    };

    char* m_data;
    int m_size;
    float m_blend;
    unsigned int m_room;
    unsigned int m_environment;
    bool m_morphEnvironment;
    REFTAB32 m_removedChains;
    int m_pathCount;
    SPath m_paths[32];
    unsigned int m_exitCount;
    unsigned int m_roomCount;
    unsigned int m_pairCount;
    unsigned int m_connectionCount;
    SExit* m_exits;
    SExitPair* m_pairs;
    Room* m_rooms;
    unsigned int* m_connections;
    bool m_soundInRoot;
};

struct SExitEdit
{
    SExit exit;
    unsigned int index;
};

struct SExitPairEdit
{
    SExitEdit* first;
    SExitEdit* second;
    float distance;
    unsigned int index;

    bool Matches(SExitEdit* a, SExitEdit* b) const
    {
        return (first == a && second == b) || (first == b && second == a);
    }
};

struct SGRoomEdit
{

    unsigned int unknown_0000;
    ZROOM* room;
    REFTAB32 pairs;
    REFTAB32 exits;
    LINKSORTREFTAB* connections;
};

class ZSoundGraphEdit : public ZSoundGraph
{
public:
    ZSoundGraphEdit();
    virtual ~ZSoundGraphEdit();
    virtual void CleanUp();
    virtual bool CalculateGraph();
    virtual void GetExitPairs(SGRoomEdit*);
    virtual void GetConnections();
    virtual void GetExits(SGRoomEdit*);
    virtual void GetRooms();
    virtual void AddExitPairs(SGRoomEdit*, SExitEdit*);
    virtual bool ExitPairExists(SGRoomEdit*, SExitEdit*, SExitEdit*);
    virtual void GetConnectingRooms(SGRoomEdit*, unsigned int, SGRoomEdit*, void*);
    virtual void SortConnections();
    virtual SGRoomEdit* GetEditRoom(ZROOM*);
    virtual void BuildGraphTables();
    virtual SExitPairEdit* FindExitPair(SGRoomEdit*, SExitEdit*, SExitEdit*);
    virtual void BuildRemapTable();
    SExitEdit* AddExit(unsigned int);

    SGRoomEdit* m_startRoom;
    unsigned int m_unknown_120e;
    REFTAB32 m_editRooms;
    REFTAB32 m_editExits;
    unsigned int m_remapSize;
    char* m_remap;
};
#pragma pack(pop)

#endif
