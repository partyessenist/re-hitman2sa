#ifndef REH2_ZPFOCTREEPACKED_H
#define REH2_ZPFOCTREEPACKED_H

#include <stddef.h>
#include "timeslicing.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

class CChkPntLst;
class CHelpers;
class CFindPath3Context_packed;
class CFindPathTwoContext_packed;
class ZPFOctree_packed;
class ZPFOctreeIterator_packed;
enum PFDirection
{
    PF_POSITIVE_Y = 0,
    PF_NEGATIVE_Y = 1,
    PF_POSITIVE_X = 2,
    PF_NEGATIVE_X = 3,
    PF_POSITIVE_Z = 4,
    PF_NEGATIVE_Z = 5,
    PF_SPECIAL = 10,
    PF_CURRENT = 11
};

extern short svDirs[8][3];

class ZPFOctreeNodeCheck_packed
{
public:
    virtual bool isOK(ZPFOctree_packed*, unsigned short, int*, int*) = 0;
};

class ZPFOctreeNodeCheckBox_packed : public ZPFOctreeNodeCheck_packed
{
public:
    ZPFOctreeNodeCheckBox_packed(int* lower, int* upper);
    virtual bool isOK(ZPFOctree_packed*, unsigned short, int* lower, int* upper);

private:
    int m_lower[3];
    int m_upper[3];
};

class ZPFOctreeElementFunc_packed
{
public:
    virtual int Apply(ZPFOctree_packed*, int&, int, int*, int*, int, unsigned short) = 0;
};

class ZPFOctreeElementFuncGetNearest_packed : public ZPFOctreeElementFunc_packed
{
public:
    ZPFOctreeElementFuncGetNearest_packed(int* origin, float weight);
    virtual int Apply(ZPFOctree_packed*, int& element, int, int* point, int*, int, unsigned short);
    bool GetStatus();
    void GetNearestPos(int* result);

private:
    int m_origin[3];
    int m_nearest[3];
    float m_distance;
    float m_weight;
};

#pragma pack(push, 1)
struct SPFAreaInfo_packed
{
    enum { Node = 1, Leaf = 2, Element = 3 };

    unsigned short index;
    unsigned short origin[3];
    unsigned char unknown_0008;
    unsigned char level;
    unsigned char kind;
};
#pragma pack(pop)

class ZPFOctreeNodeFunc_packed
{
public:
    virtual int Apply(ZPFOctree_packed*, unsigned short&, int*, int*, int) = 0;
};

class ZPFOctreeNodeFuncGetAreaInfo_packed : public ZPFOctreeNodeFunc_packed
{
public:
    ZPFOctreeNodeFuncGetAreaInfo_packed(SPFAreaInfo_packed* info, int level);
    virtual int Apply(ZPFOctree_packed* tree, unsigned short& index, int* origin, int*, int depth);

private:
    SPFAreaInfo_packed* m_info;
    int m_level;
};

class ZPFOctreeLeafFunc_packed
{
public:
    virtual int Apply(ZPFOctree_packed*, unsigned short&, int*, int*, int) = 0;
};

class ZPFOctreeLeafFuncShowExtraEdges_packed : public ZPFOctreeLeafFunc_packed
{
public:
    virtual int Apply(ZPFOctree_packed* tree, unsigned short& index, int* lower, int* upper, int depth);
};

class ZPFOctreeLeafFuncGetAreaInfo_packed : public ZPFOctreeLeafFunc_packed
{
public:
    ZPFOctreeLeafFuncGetAreaInfo_packed(SPFAreaInfo_packed* info, int level);
    virtual int Apply(ZPFOctree_packed* tree, unsigned short& index, int* origin, int*, int depth);

private:
    SPFAreaInfo_packed* m_info;
    int m_level;
};

class ZPFOctreeElementFuncGetAreaInfo_packed : public ZPFOctreeElementFunc_packed
{
public:
    ZPFOctreeElementFuncGetAreaInfo_packed(SPFAreaInfo_packed* info, int level);
    virtual int Apply(ZPFOctree_packed* tree, int& element, int, int* origin, int*, int depth, unsigned short index);

private:
    SPFAreaInfo_packed* m_info;
    int m_level;
};

#pragma pack(push, 1)
struct SPFAStarData_packed
{
    // A special link stores a PackedParent slot in place of a direct index.
    enum { IndirectParent = 1 };

    unsigned short index;
    unsigned char unknown_0002;
    unsigned char component;
    unsigned short pos[3];
    float distance;
    unsigned short parent;
    unsigned short next;
    unsigned short previous;
    unsigned char flags;
};

struct PackedLeaf
{
    enum { Width = 8, Cells = Width * Width };
    static int CellIndex(const unsigned short* pos)
    {
        return (pos[0] & (Width - 1)) + (pos[1] & (Width - 1)) * Width;
    }

    unsigned short component;
    unsigned short componentBase;
    unsigned short parent;
    unsigned short block;
    unsigned short bitOffset;
    unsigned short cellBase;
};

struct PackedNode
{
    unsigned short component;
    unsigned short componentBase;
    unsigned short parent;
    unsigned short children[8];
};

struct SPFComponentData_packed
{
    unsigned char count;
    // Inferred counts in the three positive-axis neighbors.
    unsigned char xCount;
    unsigned char yCount;
    unsigned char zCount;
    unsigned short parentOffset;
    unsigned short bitOffset;
    unsigned short firstConnection;
    int YBitOffset() const { return xCount * count; }
    int ZBitOffset() const { return (xCount + yCount) * count; }
};

struct PackedSearchData
{
    unsigned short count;
    SPFAStarData_packed* entries;
};

struct PackedParent
{
    unsigned short index;
    unsigned short extra;
};

struct PackedConnection
{
    unsigned char fromComponent;
    unsigned char component;
    short delta[3];
    short link;
};

struct PackedLink
{
    unsigned short endpoint[2][3];
};

class ZPFOctree_packed
{
public:
    // Distinct uses of the same sentinel in search results and componentBase.
    enum { SearchFull = 0xffff, CoarsePath = 0xffff };
    ZPFOctree_packed();
    virtual ~ZPFOctree_packed();
    void Init0(bool hasExtra);
    void Init(int capacity, int wordsPerBlock);
    void Init(int capacity);
    int SerializeData(char* buffer, int mode);
    int ApplyFuncRecur(ZPFOctreeNodeCheck_packed*, ZPFOctreeNodeFunc_packed*,
                       ZPFOctreeLeafFunc_packed*, ZPFOctreeElementFunc_packed*, bool);
    int ApplyFuncRecur(ZPFOctreeNodeCheck_packed*, ZPFOctreeNodeFunc_packed*,
                       ZPFOctreeLeafFunc_packed*, ZPFOctreeElementFunc_packed*, bool,
                       unsigned short&, int, int, int, int, int, int, int);
    int ApplyFuncOnLeaf(ZPFOctreeNodeCheck_packed*, ZPFOctreeNodeFunc_packed*,
                        ZPFOctreeLeafFunc_packed*, ZPFOctreeElementFunc_packed*, bool,
                        unsigned short&, int, int, int, int, int, int, int);

    // Each bit plane covers one 8 by 8 leaf in two consecutive words.
    void GetBitArrayData(int& value, const int* words, int pos)
    {
        value = 0;
        pos += (m_bitCount - 1) * PackedLeaf::Cells;
        words += pos >> 5;
        pos &= 31;
        for (int bit = m_bitCount - 1; bit >= 0; --bit)
        {
            value = (value << 1) | ((*words >> pos) & 1);
            words -= 2;
        }
    }

    int GetAreaInfo(SPFAreaInfo_packed*, const unsigned short*, int);
    unsigned short ConvParent(unsigned short index, unsigned char flags);
    void AddPoint(CChkPntLst* list, int& count, float& length, float* previous, float* point,
                  int, CHelpers*, unsigned short index);
    // Traversal depth zero selects leaves, depth -1 their cells.
    int LevelAtDepth(int depth) const { return m_levels - depth - 1; }
    int LeafLevel() const { return LevelAtDepth(0); }
    int FirstSearchLevel() const { return m_levels - m_coarseLevels; }
    void Quantify(unsigned short* pos, int level);
    bool isInCoarserPath(unsigned short* pos, unsigned short index, int level);
    int GetBitArrayData2(int* words, int pos, int count);
    void GetLevelBlockSize(int* size, int level);
    void ResetExtraDataQuick();
    void ResetAStarData(bool all, bool reset);
    unsigned short FindPath(unsigned short* start, unsigned short* end, int mode,
                            CFindPathTwoContext_packed* context, CHelpers* helpers);
    unsigned short FindPathCoarse(unsigned short* start, unsigned short* end,
                                  int level, int mode, CHelpers* helpers);
    CChkPntLst* FindPath3(float* from, float* to, CFindPath3Context_packed* context, CHelpers* helpers);
    CChkPntLst* TryLine(float* start, float* end, CHelpers* helpers);
    void AddToPrioQueue(unsigned short head, unsigned short index);
    unsigned short VisitNeighborFloodFillCoarse(unsigned short parent, int level, ZPFOctreeIterator_packed* it,
                                                PFDirection direction, const unsigned short* goal);
    unsigned short VisitNeighborSpecialFloodFillCoarse(unsigned short parent, int level,
                                                       ZPFOctreeIterator_packed* it, const unsigned short* goal);
    unsigned short VisitNeighborFloodFillCoarseSplit(const SPFAreaInfo_packed*, unsigned short,
        const unsigned short*, PFDirection, float, const unsigned short*, unsigned short,
        const SPFComponentData_packed*, const SPFComponentData_packed*, const SPFAStarData_packed*,
        int, int, bool, int);
    unsigned short VisitNeighbor(unsigned short parent, ZPFOctreeIterator_packed* it,
                                 PFDirection direction, float, const unsigned short* goal);
    unsigned short VisitNeighborSpecialThin(unsigned short parent, const unsigned short* goal);
    void StraightenPath(unsigned short index);
    int GetComponent(unsigned short* pos, int level);
    bool CheckPosition(float* point);
    bool CheckLine(float* start, float* end, bool adjustHeight);
    int CheckLine(SPFAStarData_packed* start, SPFAStarData_packed* end, CHelpers* helpers);
    bool CheckLine(unsigned short* start, unsigned short* end);
    void GetLocalCoords(float* local, float* global);
    void GetLocalCoords(unsigned short* local, float* global);
    void GetGlobalCoords(float* global, float* local);
    void GetGlobalCoords(float* global, unsigned short* local);
    int GetNearestElementInBox(unsigned short* result, unsigned short* origin,
                               short depth, short radius, float weight);

    bool m_hasExtra;
    float m_min[3];
    float m_max[3];
    // Inferred from the serialized grid dimensions and world bounds.
    float m_cellSize[3];
    unsigned short m_wordsPerBlock;
    int m_leafDimensions[3];
    int m_levels;
    int m_dimensions[3];
    int m_bitCount;
    int m_coarseLevels;
    unsigned short m_capacity;
    unsigned short m_nodeCount;
    PackedNode* m_nodes;
    unsigned short m_leafCount;
    PackedLeaf* m_leaves;
    unsigned short m_connectionWordCount;
    int* m_connectionWords;
    unsigned short m_connectionCount;
    PackedConnection* m_connections;
    unsigned short m_cellComponentWordCount;
    int* m_cellComponentBits;
    unsigned short m_blockCount;
    int* m_leafBits;
    unsigned short m_componentCount;
    SPFComponentData_packed* m_components;
    unsigned char* m_connectionCounts;
    unsigned short m_parentComponentCount;
    unsigned char* m_parentComponents;
    unsigned short m_linkCount;
    PackedLink* m_links;
    unsigned short* m_extra;
    unsigned short m_unknown_008f;
    PackedSearchData m_data;
    unsigned short m_parentCount;
    PackedParent m_parents[100];
};
#pragma pack(pop)

inline void __fastcall SetIntPosition(int* pos, int x, int y, int z)
{
    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
}

// VC6 emits the integer setter for both sizes in the element lookup,
// only for unit size in the leaf lookup and for neither in a direct SetPos.
#pragma inline_depth(6)
inline void UnitBlockSize(int* size)
{
    SetIntPosition(size, 1, 1, 1);
}

#pragma inline_depth(7)
inline void ScaledBlockSize(int* size, int shift)
{
    SetIntPosition(size, 8 << shift, 8 << shift, 1 << shift);
}

__forceinline void PackedBlockSize(int* size, int depth)
{
    if (depth)
    {
        --depth;
        ScaledBlockSize(size, depth);
    }
    else
    {
        UnitBlockSize(size);
    }
}

#pragma inline_depth()

#pragma pack(push, 1)
class ZPFOctreeIterator_packed
{
public:
    explicit ZPFOctreeIterator_packed(ZPFOctree_packed* tree);
    void Init(ZPFOctree_packed* tree);
    unsigned short SetPosGetElementSuperComponent(unsigned short* pos);
    __forceinline unsigned short SetPos(const unsigned short* pos, int level)
    {
        vcpy(m_pos, pos);
        if (m_level != level)
        {
            m_level = level;
            UpdateSize();
        }
        SPFAreaInfo_packed area;
        if (!m_tree->GetAreaInfo(&area, pos, m_level))
            return 0;
        m_area = area;
        return m_area.index;
    }
    unsigned short SetPosQuick(const unsigned short* pos, unsigned short index, int level);
    const unsigned short* GetPos() const { return m_pos; }
    // Reset the cached position and index without changing level or kind.
    void RestorePosition(const unsigned short* pos, unsigned short index);
    unsigned short GetIndex() const { return m_area.index; }

    // Lookups use the cached index independently of SetPos success.
    unsigned short GetIndexAt(const unsigned short* pos, int level)
    {
        SetPos(pos, level);
        return m_area.index;
    }
    unsigned short ElementMove(const short* delta);
    unsigned short NodeMove(const short* delta);
    unsigned short Move(const short* delta)
    {
        if (m_area.kind == SPFAreaInfo_packed::Element)
            return ElementMove(delta);
        return NodeMove(delta);
    }

    unsigned short Move(PFDirection direction)
    {
        if (direction == PF_CURRENT)
            return m_area.index;
        if (m_area.kind == SPFAreaInfo_packed::Element)
            return ElementMove(svDirs[direction]);
        return NodeMove(svDirs[direction]);
    }
    const SPFAreaInfo_packed* GetArea() const { return &m_area; }
    const unsigned short* GetOrigin() const { return m_area.origin; }

    __forceinline unsigned short GetExtraDataCreate()
    {
        switch (m_area.kind)
        {
        case SPFAreaInfo_packed::Element:
        {
            PackedLeaf* leaf = &m_tree->m_leaves[m_area.index];
            if (!leaf->cellBase)
            {
                if (m_data->count + m_cellsPerLeaf > m_tree->m_capacity)
                    return 0;
                leaf->cellBase = m_data->count;
                m_data->count += m_cellsPerLeaf;
            }
            return leaf->cellBase + PackedLeaf::CellIndex(m_area.origin);
        }
        // The two records share their first two fields. Keeping the failure
        // return in this function matters when VC6 inlines it in the thin visitor.
#define RETURN_COMPONENT_BASE(record) \
    if (!record->componentBase) \
    { \
        SPFComponentData_packed* data = &m_tree->m_components[record->component]; \
        if (m_data->count + data->count > m_tree->m_capacity) \
            return 0; \
        record->componentBase = m_data->count; \
        m_data->count += data->count; \
    } \
    return record->componentBase
        case SPFAreaInfo_packed::Node:
        {
            PackedNode* record = &m_tree->m_nodes[m_area.index];
            RETURN_COMPONENT_BASE(record);
        }
        case SPFAreaInfo_packed::Leaf:
        {
            PackedLeaf* record = &m_tree->m_leaves[m_area.index];
            RETURN_COMPONENT_BASE(record);
        }
#undef RETURN_COMPONENT_BASE
        }
        return 0;
    }

    // Local convenience wrapper. Only the no-argument getter is named on PS2.
    inline bool TryReserveComponents(unsigned short& first)
    {
        unsigned short index = GetExtraDataCreate();
        if (!index)
            return false;
        first = index;
        return true;
    }

    void CalcMissingInfo();
    void GetLevelBlockSize(int* size)
    {
        PackedBlockSize(size, m_tree->m_levels - m_level);
    }
    int GetLocalProjPos(unsigned short* local, float* point, bool& flag);
    int GetLocalProjPos2(unsigned short* local, float* point, bool& flag);

private:
    void UpdateSize();

    ZPFOctree_packed* m_tree;
    PackedSearchData* m_data;
    int m_cellsPerLeaf;
    unsigned short m_pos[3];
    int m_level;
    SPFAreaInfo_packed m_area;
    int m_blockSize[3];
};
#pragma pack(pop)

// The fine search restores the cached cell via its context. At that
// depth VC6 calls the ushort vcpy for m_pos, also used by the coarse
// search but expanded there.
#pragma inline_depth(2)
inline void ZPFOctreeIterator_packed::RestorePosition(const unsigned short* pos, unsigned short index)
{
    m_area.origin[0] = pos[0];
    m_area.origin[1] = pos[1];
    m_area.origin[2] = pos[2];
    vcpy(m_pos, pos);
    m_area.index = index;
}

// The initial fine search emits GetLevelBlockSize as a separate call.
// Shallower SetPos uses still expand the size calculation.
#pragma inline_depth(5)
inline void ZPFOctreeIterator_packed::UpdateSize()
{
    GetLevelBlockSize(m_blockSize);
}
#pragma inline_depth()

#pragma pack(push, 1)
class CFindPathTwoContext_packed : public CContext
{
public:
    explicit CFindPathTwoContext_packed(STimeSliceControl* control);

    // Local wrappers model the different inline depths in FindPath.
    static inline unsigned short FinestIndexAt(
        ZPFOctreeIterator_packed& it, const unsigned short* pos, ZPFOctree_packed* tree)
    {
        int level = tree->m_levels;
        return it.GetIndexAt(pos, level);
    }

    void SeekStart(ZPFOctree_packed* tree)
    {
        FinestIndexAt(m_iterator, m_start, tree);
    }

    void Restore(ZPFOctreeIterator_packed& it)
    {
        it.RestorePosition(m_entry->pos, m_entry->index);
    }

    void Abort() { End(); }
    bool Yield() { return EndTimeSlice(); }

    unsigned short m_index;
    unsigned short m_maxIndex;
    SPFAStarData_packed* m_entry;
    unsigned short m_start[3];
    unsigned short m_end[3];
    ZPFOctreeIterator_packed m_iterator;
};

class CFindPath3Context_packed : public CContext
{
public:
    explicit CFindPath3Context_packed(STimeSliceControl* control);

    // The setup steps use the out-of-line timer check.
    bool Yield() { return EndTimeSlice(); }
    void Abort() { End(); }

    CFindPathTwoContext_packed m_two;
    float m_start[3];
    float m_end[3];
    unsigned short m_startPos[3];
    unsigned short m_endPos[3];
    bool m_startInside;
    bool m_endInside;
    unsigned short m_index;
};
#pragma pack(pop)

#endif
