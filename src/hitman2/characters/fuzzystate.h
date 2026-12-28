#ifndef REH2_FUZZYSTATE_H
#define REH2_FUZZYSTATE_H

class ZHITMAN2;
class ZLoadGame;
class ZSaveGame;
class CConsoleCommandVar;
class CConsoleCommandBool;

// The state channel names and grouping are provisional.
#pragma pack(push, 1)
class FuzzyState
{
public:
    FuzzyState();
    ~FuzzyState();
    void Update(ZHITMAN2* player);
    void AdjustTrespassLevel(float level, float limit, float rate);
    bool Save(ZSaveGame* game);
    bool Load(ZLoadGame* game);

    enum { Walking, Running, Sneaking, Trespassing, ChangingClothes, DraggingBody };
    float values[6];
    float unknown_0018;
    float pickingLock;
    float trespassLevel;
    float trespassLimit;
    float trespassRate;
    float level;
    float extra;
    CConsoleCommandVar* plotCommand;
    float plot;
    CConsoleCommandBool* graphCommand;
    bool graph;
};
#pragma pack(pop)

#endif
