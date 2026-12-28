#ifndef REH2_ZCONDITIONLIST_H
#define REH2_ZCONDITIONLIST_H

#include "engine/geomsbase/zlist.h"
#include "engine/timetype.h"
#include "engine/SDL_Shared/dynamicarray.h"

class SerialInfo_t;
class ZPathfinder3;
struct SConditionElementBase;

#pragma pack(push, 1)
// Partial Windows layout. The class registration requests 0x66 bytes.
class ZConditionList : public ZLIST
{
public:
    ZConditionList(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZConditionList();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void ClassFrameUpdate();
    virtual void CopyDataBlock(DBLK*);

    struct SCornerWeights
    {
        enum { CornerCount = 12 };
        struct CornerWeight
        {
            CornerWeight() : reference(0), weight(0.0f) {}
            REF reference;
            float weight;
            TIMETYPE available;
            unsigned int serialSize();
            void toSerial(SerialInfo_t& serial);
            void fromSerial(SerialInfo_t& serial);
        };

        CornerWeight corners[CornerCount];
        REF reference;
        float score;
        unsigned int getBestCorner(float*, float*, float*, int, float, float);
        void fromSerial(SerialInfo_t& serial);
        unsigned int serialSize();
        void toSerial(SerialInfo_t& serial);
    };
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void DisplayDebug();
    virtual void PreCalcCornerWeights();
    virtual void UpdateDebugShowIdx();
    virtual void DebugShowPreCalcWeights();
    virtual void CalcQualityForCurrent();
    virtual int FindClosestIdx(float*);
    virtual float CalcCornerWeight(ZBaseGeom*, float*, float*, float);
    virtual int FindTreeSize();
    virtual int CalcBestMove(int*, unsigned int, unsigned int);
    virtual int* ListCalcBestMove(unsigned int, unsigned int);
    virtual void EnableCornerScan(bool);
    virtual unsigned int GetSeqLocation(unsigned int);
    virtual unsigned int GetSeqLocationRev(unsigned int);
    virtual unsigned int GetRndLocation(unsigned int);
    virtual int* GetMaxDistLocation(unsigned int, bool);
    virtual unsigned int GetTrailOnLocation(unsigned int);
    virtual void FreeSafePoint(unsigned int);
    virtual void BlockSafePoint(int, unsigned int);
    virtual unsigned int GetNamedLocation(const char*);
    virtual unsigned int GetBestNamedLocation(const char*);
    virtual unsigned int GetNearestAttackCorner(unsigned int, unsigned int);
    virtual unsigned int GetAttackCorner(unsigned int, unsigned int, float*);
    virtual void Initialize();
    virtual void AddPossible(REFTAB*, unsigned int, const float*);
    virtual void SelectInit();
    virtual bool SelectCompare(const float*, ZGEOM*, ZGEOM*, SConditionElementBase*, ZGEOM*, SConditionElementBase*);
    virtual void SelectEnd(int*, unsigned int, ZGEOM*, REFTAB*, const float*, ZGEOM*, SConditionElementBase*);
    virtual float CalcAttackQuality(unsigned int, const float*, ZGEOM*, SConditionElementBase*);
    virtual float CalcDistanceQuality(float, float, float, float);
    virtual float CalcCrossHitmanQuality(const float*, ZGEOM*);
    unsigned int GetBestSafePoint(unsigned int, unsigned int);
    unsigned int GetBestHelpPoint(unsigned int, unsigned int);
    void OccupySafePoint(int, unsigned int);
    bool IsSafePointOccupied(int);
    unsigned int GetBestSafePointV2(unsigned int, unsigned int);
    unsigned int GetBestHelpPointV2(unsigned int, unsigned int);
    void toDisk(SerialInfo_t& serial);
    void fromDisk(SerialInfo_t& serial);

private:
    // Inferred mode and phase names. The mode comes from the data
    // block and is independent of EnableCornerScan.
    enum { UseCornerWeights = 1 };
    enum { RecalcIdle, RecalcBegin, RecalcRunning };
    unsigned int m_cornerWeightMode;
    DynamicStack_t<SCornerWeights*>* m_initial;
    DynamicStack_t<SCornerWeights*>* m_weights;
    int m_cornerIndex;
    int m_recalcPhase;
    int m_autoStep;
    bool m_followTarget;
    bool m_cornerScan;
    TIMETYPE m_lastSearch;
    int m_cachedIndex;
    ZPathfinder3* m_pathFinder;
    float m_position[3];
    int m_unknown_0052;
    // The type and field names are provisional. The two selectors sort
    // pointers to 16-byte entries by the first float.
    friend int __cdecl CompareSafePoints(const void*, const void*);
    struct SafePoint
    {
        float score;
        TIMETYPE occupied;
        REF reference;
        REF owner;
    };
    unsigned int SequenceAfter(unsigned int previous, bool reverse);
    unsigned int ReservePointAt(int index, unsigned int owner);
    unsigned int ReserveBestPoint(unsigned int owner);
    int m_pointCount;
    SafePoint* m_points;
    SafePoint** m_ranked;
    int m_unknown_0062;
};

#pragma pack(pop)

#endif
