#include <string.h>
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "zpfoctreepacked.h"
#include "engine/zstdlib/cchkpntlst.h"
#include "engine/zstdlib/trigonometry.h"
#include <stdlib.h>
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/module_debug.h"

extern void (__fastcall* g_pInt3Handler)();
// SLUS gives svDirs 48 bytes. The two inferred zero rows are unused by known callers.
short svDirs[8][3] =
{
    {0, 1, 0}, {0, -1, 0}, {1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}
};

bool g_bEnableRealAStar_packed = true;
// SLUS order suggests these two otherwise unused initializers.
bool g_bCopy = true;
bool g_bPack = true;

ZPFOctree_packed::ZPFOctree_packed()
{
    m_nodeCount = 1;
    m_nodes = 0;
    m_leafCount = 1;
    m_leaves = 0;
    m_connectionWordCount = 1;
    m_connectionWords = 0;
    m_connectionCount = 1;
    m_connections = 0;
    m_cellComponentWordCount = 1;
    m_cellComponentBits = 0;
    m_blockCount = 1;
    m_leafBits = 0;
    m_componentCount = 1;
    m_components = 0;
    m_parentComponentCount = 1;
    m_parentComponents = 0;
    m_linkCount = 1;
    m_links = 0;
    m_extra = 0;
    m_connectionCounts = 0;
    m_data.count = 0;
    m_data.entries = 0;
    m_capacity = 20000;
    m_hasExtra = false;
}

void ZPFOctree_packed::Init0(bool hasExtra)
{
    m_hasExtra = hasExtra;
}

static inline unsigned short PackedCapacity(int capacity)
{
    if (capacity > 65535)
        capacity = 65535;
    return (unsigned short)capacity;
}

// The two-argument initializer at SLUS 0x3FF7B0 reserves the entire
// 16-bit index space, independently of the A* search limit. It does
// not reset the search data. The entry stride is 24 on EE, 21 on PC.
inline void ZPFOctree_packed::Init(int capacity, int wordsPerBlock)
{
    const unsigned int slots = 1u << 16;
    m_wordsPerBlock = (unsigned short)wordsPerBlock;
    m_capacity = PackedCapacity(capacity);
    m_nodes = new PackedNode[slots];
    m_leaves = new PackedLeaf[slots];
    m_connectionWords = new int[slots];
    m_connections = new PackedConnection[slots];
    m_cellComponentBits = new int[slots];
    m_leafBits = new int[slots * m_wordsPerBlock];
    m_components = new SPFComponentData_packed[slots];
    m_connectionCounts = new unsigned char[slots];
    m_parentComponents = new unsigned char[slots];
    m_links = new PackedLink[slots];
    m_extra = new unsigned short[2 * slots];
    m_data.entries = new SPFAStarData_packed[slots];
}

void ZPFOctree_packed::Init(int capacity)
{
    m_capacity = PackedCapacity(capacity);
    m_data.entries = new SPFAStarData_packed[m_capacity];
    ResetAStarData(true, true);
}

ZPFOctree_packed::~ZPFOctree_packed()
{
    if (m_nodes)
        delete[] m_nodes;
    if (m_leaves)
        delete[] m_leaves;
    if (m_connectionWords)
        delete[] m_connectionWords;
    if (m_connections)
        delete[] m_connections;
    if (m_cellComponentBits)
        delete[] m_cellComponentBits;
    if (m_leafBits)
        delete[] m_leafBits;
    if (m_components)
        delete[] m_components;
    if (m_parentComponents)
        delete[] m_parentComponents;
    if (m_data.entries)
        delete[] m_data.entries;
    if (m_links)
        delete[] m_links;
    if (m_extra)
        delete[] m_extra;
    if (m_connectionCounts)
        delete[] m_connectionCounts;
}

int ZPFOctree_packed::ApplyFuncOnLeaf(ZPFOctreeNodeCheck_packed* check, ZPFOctreeNodeFunc_packed* node,
                                      ZPFOctreeLeafFunc_packed* leaf, ZPFOctreeElementFunc_packed* element,
                                      bool stop, unsigned short& index, int depth,
                                      int x, int y, int z, int x2, int y2, int z2)
{
    int lower[3], upper[3];
    lower[0] = x;
    lower[1] = y;
    lower[2] = z;
    upper[0] = x2;
    upper[1] = y2;
    upper[2] = z2;
    PackedLeaf* data = &m_leaves[index];
    int count = 0;
    int* words = m_leafBits + m_wordsPerBlock * data->block;
    for (int j = 0; j < PackedLeaf::Width; ++j)
    {
        for (int i = 0; i < PackedLeaf::Width; ++i)
        {
            lower[0] = x + i;
            lower[1] = y + j;
            lower[2] = z;
            upper[0] = x + i + 1;
            upper[1] = y + j + 1;
            upper[2] = z + 1;
            if (check && !check->isOK(this, index, lower, upper))
                continue;

            int pos = j * PackedLeaf::Width + i;
            int value;
            if (data->block)
                GetBitArrayData(value, words, pos);
            else
                value = 0;
            int id = data->cellBase + pos;
            if (element)
                count += element->Apply(this, value, id, lower, upper, depth - 1, index);
            if (stop)
                return count;
        }
    }
    return count;
}

static inline void SplitBounds(unsigned short* mid, int x, int y, int z, int x2, int y2, int z2)
{
    mid[0] = (x + x2) / 2;
    mid[1] = (y + y2) / 2;
    mid[2] = (z + z2) / 2;
}

int ZPFOctree_packed::ApplyFuncRecur(ZPFOctreeNodeCheck_packed* check, ZPFOctreeNodeFunc_packed* node,
                                     ZPFOctreeLeafFunc_packed* leaf, ZPFOctreeElementFunc_packed* element,
                                     bool stop, unsigned short& index, int depth,
                                     int x, int y, int z, int x2, int y2, int z2)
{
    int lower[3], upper[3];
    lower[0] = x;
    lower[1] = y;
    lower[2] = z;
    upper[0] = x2;
    upper[1] = y2;
    upper[2] = z2;
    if (check && !check->isOK(this, index, lower, upper))
        return 0;
    int count = 0;
    unsigned short child;
    if (depth)
    {
        if (node)
            count = node->Apply(this, index, lower, upper, depth);
        if (!index || (stop && count))
            return count;
        --depth;
        unsigned short mid[3];
        SplitBounds(mid, x, y, z, x2, y2, z2);

        PackedNode* current = &m_nodes[index];
        // Both targets clear the temporary once before the first child load.
        child = 0;

        // The recursive call can update both the child and the node array.
#define VISIT_CHILD(N, X0, Y0, Z0, X1, Y1, Z1) \
        { \
            child = current->children[N]; \
            count += ApplyFuncRecur(check, node, leaf, element, stop, child, depth, X0, Y0, Z0, X1, Y1, Z1); \
            current = &m_nodes[index]; \
            current->children[N] = child; \
            if (stop && count) \
                return count; \
        }

        VISIT_CHILD(0, x, y, z, mid[0], mid[1], mid[2]);
        VISIT_CHILD(1, mid[0], y, z, x2, mid[1], mid[2]);
        VISIT_CHILD(2, x, mid[1], z, mid[0], y2, mid[2]);
        VISIT_CHILD(3, mid[0], mid[1], z, x2, y2, mid[2]);
        VISIT_CHILD(4, x, y, mid[2], mid[0], mid[1], z2);
        VISIT_CHILD(5, mid[0], y, mid[2], x2, mid[1], z2);
        VISIT_CHILD(6, x, mid[1], mid[2], mid[0], y2, z2);
        VISIT_CHILD(7, mid[0], mid[1], mid[2], x2, y2, z2);
#undef VISIT_CHILD
    }
    else
    {
        if (leaf)
            count = leaf->Apply(this, index, lower, upper, depth);
        if (!index || (stop && count))
            return count;
        return ApplyFuncOnLeaf(check, node, leaf, element, stop, index, depth, x, y, z, x2, y2, z2);
    }
    return count;
}

int ZPFOctree_packed::ApplyFuncRecur(ZPFOctreeNodeCheck_packed* check, ZPFOctreeNodeFunc_packed* node,
                                    ZPFOctreeLeafFunc_packed* leaf, ZPFOctreeElementFunc_packed* element,
                                    bool stop)
{
    static unsigned short iRoot = 1;
    return ApplyFuncRecur(check, node, leaf, element, stop, iRoot, LeafLevel(),
                          0, 0, 0, m_dimensions[0], m_dimensions[1], m_dimensions[2]);
}

static inline void PositionDelta(short* out, const unsigned short* a, const unsigned short* b)
{
    out[0] = a[0] - b[0];
    out[1] = a[1] - b[1];
    out[2] = a[2] - b[2];
}

static inline void AddStep(unsigned short* pos, const short* delta)
{
    pos[0] += delta[0];
    pos[1] += delta[1];
    pos[2] += delta[2];
}

int ZPFOctree_packed::CheckLine(SPFAStarData_packed* start, SPFAStarData_packed* end, CHelpers*)
{
    unsigned short pos[3];
    short dir[3], step[3];
    PositionDelta(dir, end->pos, start->pos);
    float scale = 1.0f / (dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    step[0] = dir[0] > 0 ? 1 : -1;
    step[1] = dir[1] > 0 ? 1 : -1;
    step[2] = dir[2] > 0 ? 1 : -1;
    vcpy(pos, start->pos);
    ZPFOctreeIterator_packed it(this), next(this);
    if (!it.SetPosQuick(pos, start->index, m_levels))
        return 0;
    it.CalcMissingInfo();

    for (int i = 0; i < 1000; ++i)
    {
        unsigned short x[3], y[3];
        short a[3], b[3], delta[3];
        vcpy(x, pos);
        vcpy(y, pos);
        x[0] += step[0];
        y[1] += step[1];
        PositionDelta(a, x, start->pos);
        PositionDelta(b, y, end->pos);
        if (abs(a[0] * dir[1] - a[1] * dir[0]) < abs(b[0] * dir[1] - b[1] * dir[0]))
            PositionDelta(delta, x, pos);
        else
            PositionDelta(delta, y, pos);

        // Retry each height from the original iterator.
        delta[2] = 0;
        next = it;
        if (!next.Move(delta))
        {
            ++delta[2];
            next = it;
            if (!next.Move(delta))
            {
                delta[2] -= 2;
                next = it;
                if (!next.Move(delta))
                    return 0;
            }
        }
        it = next;
        AddStep(pos, delta);

        // Both choices use the X candidate for the height projection.
        float t = (a[0] * dir[0] + a[1] * dir[1]) * scale;
        int height = (int)(start->pos[2] + t * dir[2]);
        if (height - pos[2] > 5 || height - pos[2] < -2)
            return 0;
        if (pos[0] == end->pos[0] && pos[1] == end->pos[1])
        {
            int dz = pos[2] - end->pos[2];
            if (dz <= 5 && dz >= -2)
                return 1;
        }
    }
    return 0;
}

bool ZPFOctree_packed::CheckLine(float* start, float* end, bool adjustHeight)
{
    ZPFOctreeIterator_packed it(this);
    unsigned short a[3], b[3];
    bool flagA, flagB;
    if (!it.GetLocalProjPos2(a, start, flagA))
        return false;
    if (!it.GetLocalProjPos2(b, end, flagB))
        return false;

    if (adjustHeight)
    {
        unsigned short upperA[3], upperB[3];
        upperA[0] = a[0];
        upperA[1] = a[1];
        upperB[0] = b[0];
        upperB[1] = b[1];
        upperA[2] = a[2] + 1;
        upperB[2] = b[2] + 1;
        float first[3], last[3];
        GetGlobalCoords(first, upperA);
        GetGlobalCoords(last, upperB);
        start[1] = first[1];
        end[1] = last[1];
    }
    return CheckLine(a, b);
}

static inline unsigned short GetElementIndex(ZPFOctree_packed* tree, unsigned short* pos)
{
    ZPFOctreeIterator_packed it(tree);
    return it.GetIndexAt(pos, tree->m_levels);
}

bool ZPFOctree_packed::CheckLine(unsigned short* start, unsigned short* end)
{
    if (start[0] == end[0] && start[1] == end[1] && start[2] == end[2])
        return true;

    unsigned short index = GetElementIndex(this, start);
    SPFAStarData_packed a, b;
    vcpy(a.pos, start);
    a.index = index;
    vcpy(b.pos, end);
    b.index = index;
    if (!CheckLine(&a, &b, 0))
        return false;
    return true;
}

CChkPntLst* ZPFOctree_packed::TryLine(float* start, float* end, CHelpers* helpers)
{
    CChkPntLst* list = 0;
    if (CheckLine(start, end, true))
    {
        int count = 0;
        list = new CChkPntLst(2);
        float length = 0.0f;
        AddPoint(list, count, length, start, start, 2, helpers, 0);
        AddPoint(list, count, length, start, end, 2, helpers, 0);
        list->m_length = length;
    }
    return list;
}

ZPFOctreeNodeCheckBox_packed::ZPFOctreeNodeCheckBox_packed(int* lower, int* upper)
{
    vcpy(m_lower, lower);
    vcpy(m_upper, upper);
}

bool ZPFOctreeNodeCheckBox_packed::isOK(ZPFOctree_packed*, unsigned short, int* lower, int* upper)
{
    return lower[0] < m_upper[0] && lower[1] < m_upper[1] && lower[2] < m_upper[2]
        && upper[0] > m_lower[0] && upper[1] > m_lower[1] && upper[2] > m_lower[2];
}

// Count shifts to zero for a nonnegative input.
int __fastcall NumActiveBits_packed(int value)
{
    int count = 0;
    while (value)
    {
        value >>= 1;
        ++count;
    }
    return count;
}

int ZPFOctree_packed::GetAreaInfo(SPFAreaInfo_packed* info, const unsigned short* pos, int level)
{
    int lower[3], upper[3];
    lower[0] = pos[0];
    lower[1] = pos[1];
    lower[2] = pos[2];
    upper[0] = lower[0] + 1;
    upper[1] = lower[1] + 1;
    upper[2] = lower[2] + 1;

    ZPFOctreeNodeCheckBox_packed box(lower, upper);
    ZPFOctreeNodeFuncGetAreaInfo_packed node(info, level);
    ZPFOctreeLeafFuncGetAreaInfo_packed leaf(info, level);
    ZPFOctreeElementFuncGetAreaInfo_packed element(info, level);
    return ApplyFuncRecur(&box, &node, &leaf, &element, true);
}

// Packed coordinates put the vertical axis last.
void ZPFOctree_packed::GetGlobalCoords(float* global, float* local)
{
    float size[3];
    vsub(size, m_max, m_min);
    const double width = m_dimensions[0];
    global[0] = size[0] * local[0] / width + m_min[0];
    const double length = m_dimensions[1];
    global[2] = size[2] * local[1] / length + m_min[2];
    const double height = m_dimensions[2];
    global[1] = size[1] * local[2] / height + m_min[1];
}

ZPFOctreeIterator_packed::ZPFOctreeIterator_packed(ZPFOctree_packed* tree)
{
    Init(tree);
}

void ZPFOctreeIterator_packed::Init(ZPFOctree_packed* tree)
{
    if (tree)
    {
        m_tree = tree;
        m_data = &tree->m_data;
        m_cellsPerLeaf = PackedLeaf::Cells;
    }
}

int ZPFOctree_packed::GetBitArrayData2(int* words, int pos, int count)
{
    int result = 0;
    for (int i = count - 1; i >= 0; --i)
    {
        int bit = pos + i * PackedLeaf::Cells;
        result <<= 1;
        if (words[bit >> 5] & (1 << (bit & 31)))
            result |= 1;
    }
    return result;
}

static inline void RecordArea(SPFAreaInfo_packed*& info, unsigned char kind,
                              const unsigned short& index, int level, int* origin)
{
    info->kind = kind;
    info->index = index;
    info->level = (unsigned char)level;
    info->origin[0] = (unsigned short)origin[0];
    info->origin[1] = (unsigned short)origin[1];
    info->origin[2] = (unsigned short)origin[2];
}

int ZPFOctreeNodeFuncGetAreaInfo_packed::Apply(ZPFOctree_packed* tree, unsigned short& index, int* origin, int*, int depth)
{
    int level = tree->LevelAtDepth(depth);
    if (level == m_level)
    {
        RecordArea(m_info, SPFAreaInfo_packed::Node, index, level, origin);
        return 1;
    }
    return 0;
}

ZPFOctreeNodeFuncGetAreaInfo_packed::ZPFOctreeNodeFuncGetAreaInfo_packed(SPFAreaInfo_packed* info, int level)
{
    m_info = info;
    m_level = level;
}

// SLUS retains this debug visitor beside the two area query callbacks.
inline int ZPFOctreeLeafFuncShowExtraEdges_packed::Apply(ZPFOctree_packed* tree, unsigned short& index,
                                                        int* lower, int* upper, int)
{
    if (!index)
        return 0;
    // The extent and component bit count are computed but unused on EE.
    int extent[3] = {upper[0] - lower[0], upper[1] - lower[1], upper[2] - lower[2]};
    unsigned short component = tree->m_leaves[index].component;
    SPFComponentData_packed& data = tree->m_components[component];
    unsigned short first = data.firstConnection;
    unsigned char count = tree->m_connectionCounts[component];
    NumActiveBits_packed(data.count);
    for (int i = 0; i < count; ++i)
    {
        short id = tree->m_connections[first + i].link;
        if (!id)
            continue;
        // VisitNeighborSpecialThin follows the sign. Drawing always uses
        // the stored order of the two endpoints.
        PackedLink& link = tree->m_links[id < 0 ? -id : id];
        float start[3], end[3];
        tree->GetGlobalCoords(start, link.endpoint[0]);
        tree->GetGlobalCoords(end, link.endpoint[1]);
        start[1] += 50.0f;
        end[1] += 50.0f;
        g_pSysInterface->m_engine->m_pRoot->AddLine(start, end, 0xfff0f0f0);
    }
    return 1;
}

int ZPFOctreeLeafFuncGetAreaInfo_packed::Apply(ZPFOctree_packed* tree, unsigned short& index, int* origin, int*, int depth)
{
    int level = tree->LevelAtDepth(depth);
    if (level == m_level)
    {
        RecordArea(m_info, SPFAreaInfo_packed::Leaf, index, level, origin);
        return 1;
    }
    return 0;
}

ZPFOctreeLeafFuncGetAreaInfo_packed::ZPFOctreeLeafFuncGetAreaInfo_packed(SPFAreaInfo_packed* info, int level)
{
    m_info = info;
    m_level = level;
}

int ZPFOctreeElementFuncGetAreaInfo_packed::Apply(ZPFOctree_packed* tree, int& element, int, int* origin, int*, int depth, unsigned short index)
{
    int level = tree->LevelAtDepth(depth);
    if (level != m_level || !element)
        return 0;
    RecordArea(m_info, SPFAreaInfo_packed::Element, index, level, origin);
    return 1;
}

ZPFOctreeElementFuncGetAreaInfo_packed::ZPFOctreeElementFuncGetAreaInfo_packed(SPFAreaInfo_packed* info, int level)
{
    m_info = info;
    m_level = level;
}

unsigned short ZPFOctreeIterator_packed::SetPosQuick(const unsigned short* pos, unsigned short index, int level)
{
    vcpy(m_area.origin, pos);
    vcpy(m_pos, pos);
    m_area.index = index;
    m_level = level;
    m_area.level = (unsigned char)level;
    return index;
}

void ZPFOctreeIterator_packed::CalcMissingInfo()
{
    GetLevelBlockSize(m_blockSize);
    const int levels = m_tree->m_levels;
    if (m_level == levels)
        m_area.kind = SPFAreaInfo_packed::Element;
    if (m_level == levels - 1)
        m_area.kind = SPFAreaInfo_packed::Leaf;
    if (m_level <= levels - 2)
        m_area.kind = SPFAreaInfo_packed::Node;
}

static inline void LevelShift(short* shift, int level)
{
    shift[0] = shift[1] = level + 2;
    shift[2] = level - 1;
}

static inline void AddStep(unsigned short* next, const unsigned short* pos, const short* delta)
{
    next[0] = pos[0] + delta[0];
    next[1] = pos[1] + delta[1];
    next[2] = pos[2] + delta[2];
}

static inline int ChildNumber(int x, int y, int z)
{
    return (x & 1) | (y & 2) | (z & 4);
}

// Move from the current parent to the common ancestor, then descend
// through the aligned X/Y/Z bits of the destination. An inline function
// changes VC6 register allocation in both iterator methods.
#define MOVE_AREA_INDEX(node, change, next, depth) \
do \
{ \
    while (change) \
    { \
        node = &m_tree->m_nodes[node->parent]; \
        change >>= 1; \
        ++depth; \
    } \
    while (depth) \
    { \
        int child = ChildNumber(next[0] >> depth, next[1] >> depth, next[2] >> depth); \
        node = &m_tree->m_nodes[node->children[child]]; \
        --depth; \
    } \
    int child = ChildNumber(next[0], next[1], next[2]); \
    m_area.index = node->children[child]; \
} while (0)

unsigned short ZPFOctreeIterator_packed::ElementMove(const short* delta)
{
    unsigned short* origin = m_area.origin;
    unsigned short next[3];
    AddStep(next, origin, delta);
    // A leaf spans eight X and Y cells but only one Z layer.
    unsigned short change = (((origin[0] ^ next[0]) | (origin[1] ^ next[1])) >> 3)
                          | (origin[2] ^ next[2]);
    if (change)
    {
        PackedNode* node = &m_tree->m_nodes[m_tree->m_leaves[m_area.index].parent];
        int depth = 0;
        // Align leaf coordinates with the three bits of each child number.
        next[0] >>= 3;
        next[1] >>= 2;
        next[2] <<= 2;
        change >>= 1;
        MOVE_AREA_INDEX(node, change, next, depth);
    }

    AddStep(origin, origin, delta);
    PackedLeaf* leaf = &m_tree->m_leaves[m_area.index];
    if (!leaf->block)
    {
        m_area.index = 0;
        return 0;
    }
    int value;
    int pos = PackedLeaf::CellIndex(origin);
    m_tree->GetBitArrayData(value,
        m_tree->m_leafBits + leaf->block * m_tree->m_wordsPerBlock, pos);
    if (!value)
        m_area.index = 0;
    return m_area.index;
}

unsigned short ZPFOctreeIterator_packed::NodeMove(const short* delta)
{
    unsigned short pos[3], next[3];
    short shift[3];
    vcpy(pos, m_area.origin);
    int level = m_tree->m_levels - m_level;
    LevelShift(shift, level);
    pos[0] >>= shift[0];
    pos[1] >>= shift[1];
    pos[2] >>= shift[2];
    AddStep(next, pos, delta);
    unsigned short change = (pos[0] ^ next[0]) | (pos[1] ^ next[1]) | (pos[2] ^ next[2]);
    // The parent already accounts for the lowest octant bit.
    change >>= 1;

    PackedNode* node = 0;
    if (m_area.kind == SPFAreaInfo_packed::Node)
        node = &m_tree->m_nodes[m_tree->m_nodes[m_area.index].parent];
    if (m_area.kind == SPFAreaInfo_packed::Leaf)
        node = &m_tree->m_nodes[m_tree->m_leaves[m_area.index].parent];

    // Align the XYZ bits with the three bits of each child number.
    next[1] <<= 1;
    next[2] <<= 2;
    int depth = 0;
    MOVE_AREA_INDEX(node, change, next, depth);

    m_area.origin[0] += delta[0] * m_blockSize[0];
    m_area.origin[1] += delta[1] * m_blockSize[1];
    m_area.origin[2] += delta[2] * m_blockSize[2];
    return m_area.index;
}

#undef MOVE_AREA_INDEX

int ZPFOctreeIterator_packed::GetLocalProjPos2(unsigned short* local, float* point, bool& flag)
{
    flag = true;
    unsigned short origin[3];
    m_tree->GetLocalCoords(origin, point);
    return m_tree->GetNearestElementInBox(local, origin, 10, 1, 1.0f);
}

void ZPFOctree_packed::GetLocalCoords(unsigned short* local, float* global)
{
    float pos[3];
    GetLocalCoords(pos, global);
    local[0] = (unsigned short)pos[0];
    local[1] = (unsigned short)pos[1];
    local[2] = (unsigned short)pos[2];
}

void ZPFOctree_packed::GetLocalCoords(float* local, float* global)
{
    float size[3];
    vsub(size, m_max, m_min);
    const double width = m_dimensions[0];
    local[0] = (global[0] - m_min[0]) / size[0] * width;
    const double height = m_dimensions[2];
    local[2] = (global[1] - m_min[1]) / size[1] * height;
    const double length = m_dimensions[1];
    local[1] = (global[2] - m_min[2]) / size[2] * length;
}

void ZPFOctree_packed::GetGlobalCoords(float* global, unsigned short* local)
{
    float pos[3];
    pos[0] = (float)local[0];
    pos[1] = (float)local[1];
    pos[2] = (float)local[2];
    GetGlobalCoords(global, pos);
}

static inline void SubtractPosition(int* delta, const int* point, const int* origin)
{
    delta[0] = point[0] - origin[0];
    delta[1] = point[1] - origin[1];
    delta[2] = point[2] - origin[2];
}

int ZPFOctree_packed::GetNearestElementInBox(unsigned short* result, unsigned short* origin,
                                             short depth, short radius, float weight)
{
    int lower[3], upper[3], point[3], pos[3];
    point[0] = origin[0];
    point[1] = origin[1];
    point[2] = origin[2];
    lower[0] = point[0] - radius;
    lower[1] = point[1] - radius;
    lower[2] = point[2] - depth;
    upper[0] = point[0] + radius;
    upper[1] = point[1] + radius;
    upper[2] = point[2];

    ZPFOctreeNodeCheckBox_packed box(lower, upper);
    ZPFOctreeElementFuncGetNearest_packed nearest(point, weight);
    ApplyFuncRecur(&box, 0, 0, &nearest, false);
    nearest.GetNearestPos(pos);
    result[0] = (unsigned short)pos[0];
    result[1] = (unsigned short)pos[1];
    result[2] = (unsigned short)pos[2];
    return nearest.GetStatus();
}

int ZPFOctreeElementFuncGetNearest_packed::Apply(ZPFOctree_packed*, int& element, int,
                                                 int* point, int*, int, unsigned short)
{
    if (!element)
        return 0;
    int delta[3];
    SubtractPosition(delta, point, m_origin);
    float distance = fast_sqr((float)delta[0] * delta[0] + delta[1] * delta[1])
                   + abs(delta[2]) * m_weight;
    if (distance < m_distance)
    {
        m_distance = distance;
        const int x = point[0], y = point[2], z = point[1];
        m_nearest[0] = x;
        m_nearest[2] = y;
        m_nearest[1] = z;
        return 1;
    }
    return 0;
}

bool ZPFOctreeElementFuncGetNearest_packed::GetStatus()
{
    return m_distance <= 999999.0f;
}

void ZPFOctreeElementFuncGetNearest_packed::GetNearestPos(int* result)
{
    vcpy(result, m_nearest);
}

ZPFOctreeElementFuncGetNearest_packed::ZPFOctreeElementFuncGetNearest_packed(int* origin, float weight)
{
    for (int i = 0; i < 3; ++i)
        m_nearest[i] = 0;
    vcpy(m_origin, origin);
    m_distance = 1000000.0f;
    m_weight = weight;
}

// Only refinement restricts expansion to the previous coarse path.
enum PackedPathMode { InitialSearch = 1, RefineSearch = 2 };

CChkPntLst* ZPFOctree_packed::FindPath3(float* from, float* to,
    CFindPath3Context_packed* ctx, CHelpers* helpers)
{
    ctx->Begin();
    // The search runs from the destination to the origin. Following the
    // parent chain then emits points in travel order.
    float* start = ctx->m_start;
    float* end = ctx->m_end;
    unsigned short* localStart = ctx->m_startPos;
    unsigned short* localEnd = ctx->m_endPos;
    bool& startInside = ctx->m_startInside;
    bool& endInside = ctx->m_endInside;
    CFindPathTwoContext_packed& two = ctx->m_two;
    bool& completed = ctx->m_two.m_done;

    if (ctx->BeginTimeSlice())
    {
        vcpy(start, to);
        vcpy(end, from);
        start[1] += 30.0f;
        end[1] += 30.0f;
        ResetExtraDataQuick();
        if (ctx->Yield())
            return 0;
    }

    if (ctx->BeginTimeSlice())
    {
        ResetAStarData(false, true);
        m_data.count = 2;
        if (ctx->Yield())
            return 0;
    }

    if (ctx->BeginTimeSlice())
    {
        ZPFOctreeIterator_packed it(this);
        int valid = it.GetLocalProjPos(localStart, start, startInside);
        if (!valid)
        {
            ctx->Abort();
            return 0;
        }
        valid = it.GetLocalProjPos(localEnd, end, endInside);
        if (!valid)
        {
            ctx->Abort();
            return 0;
        }
        if (ctx->Yield())
            return 0;
    }

    if (ctx->BeginTimeSlice())
    {
        if (FindPathCoarse(localStart, localEnd,
                           FirstSearchLevel(), InitialSearch, helpers) == SearchFull)
        {
            ctx->Abort();
            return 0;
        }
        if (ctx->Yield())
            return 0;
    }
    for (int i = 1; i < m_coarseLevels; ++i)
    {
        if (ctx->BeginTimeSlice())
        {
            if (FindPathCoarse(localStart, localEnd,
                               FirstSearchLevel() + i, RefineSearch, helpers) == SearchFull)
            {
                ctx->Abort();
                return 0;
            }
            if (ctx->EndTimeSlice())
                return 0;
        }
    }

    if (ctx->BeginTimeSlice())
    {
        ctx->m_index = FindPath(localStart, localEnd, RefineSearch, &two, 0);
        if (!completed)
            return 0;
        if (ctx->m_index == SearchFull)
        {
            ctx->End();
            return 0;
        }
        if (ctx->m_index == 0)
        {
            ctx->End();
            return 0;
        }
        if (ctx->EndTimeSlice())
            return 0;
    }

    int cells = 0;
    unsigned short index = ctx->m_index;
    while (index)
    {
        SPFAStarData_packed* entry = &m_data.entries[index];
        ++cells;
        index = ConvParent(entry->parent, entry->flags);
    }

    int capacity = cells;
    if (!startInside)
        ++capacity;
    if (!endInside)
        ++capacity;
    CChkPntLst* list = new CChkPntLst(capacity);
    int count = 0;
    float length = 0.0f;
    float previous[3];
    if (!endInside)
    {
        float point[3];
        vcpy(point, end);
        AddPoint(list, count, length, previous, point, capacity, helpers, 0);
    }
    index = ctx->m_index;
    unsigned char flags = 0;
    for (int j = 0; j < cells; ++j)
    {
        SPFAStarData_packed* entry = &m_data.entries[ConvParent(index, flags)];
        float local[3], point[3];
        local[0] = (float)(entry->pos[0] + 0.5f);
        local[1] = (float)(entry->pos[1] + 0.5f);
        local[2] = (float)(entry->pos[2] + 0.5f);
        GetGlobalCoords(point, local);
        point[1] += 30.0f;
        if (j == 0 && endInside)
        {
            point[0] = end[0];
            point[2] = end[2];
        }
        if (j == cells - 1 && startInside)
        {
            point[0] = start[0];
            point[2] = start[2];
        }
        unsigned short extra = 0;
        if (flags & SPFAStarData_packed::IndirectParent)
            extra = m_parents[index].extra;
        AddPoint(list, count, length, previous, point, capacity, helpers, extra);
        index = entry->parent;
        flags = entry->flags;
    }
    // The destination required a wider search. Check the last segment
    // before appending the original endpoint.
    if (!startInside)
    {
        float point[3];
        vcpy(point, start);
        COLI coli;
        vcpy(coli.lp, previous);
        vsub(coli.ln, point, previous);
        if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(&coli,
            GT_StdObjs, GeomCollision::Background | GeomCollision::Hero, GeomType::StdObj, true, false))
        {
            delete list;
            ctx->End();
            return 0;
        }
        AddPoint(list, count, length, previous, point, capacity, helpers, 0);
    }
    list->m_count = count;
    list->m_length = length;
    ctx->End();
    return list;
}

void ZPFOctree_packed::ResetExtraDataQuick()
{
    PackedLeaf* leaf = m_leaves;
    for (unsigned short i = 0; i < m_leafCount; ++leaf, ++i)
    {
        leaf->componentBase = 0;
        leaf->cellBase = 0;
    }

    PackedNode* node = m_nodes;
    for (unsigned short j = 0; j < m_nodeCount; ++node, ++j)
        node->componentBase = 0;
}

void ZPFOctree_packed::ResetAStarData(bool all, bool)
{
    unsigned short count = m_data.count;
    if (all)
        count = m_capacity;
    SPFAStarData_packed* entry = m_data.entries;
    for (unsigned short i = 0; i < count; ++i, ++entry)
    {
        if (all || entry->distance != 100000.0f)
        {
            entry->index = 0;
            entry->distance = 100000.0f;
            entry->flags = 0;
            entry->next = 0;
            entry->previous = 0;
            entry->parent = 0;
        }
    }
}

int ZPFOctreeIterator_packed::GetLocalProjPos(unsigned short* local, float* point, bool& flag)
{
    flag = true;
    unsigned short origin[3];
    m_tree->GetLocalCoords(origin, point);
    if (m_tree->GetNearestElementInBox(local, origin, 10, 3, 1.0f))
        return 1;
    flag = false;
    return m_tree->GetNearestElementInBox(local, origin, 10, 15, 0.1f) != 0;
}

static inline int ManhattanDistance(const unsigned short* a, const unsigned short* b)
{
    int delta[3];
    delta[0] = a[0] - b[0];
    delta[1] = a[1] - b[1];
    delta[2] = a[2] - b[2];
    return abs(delta[0]) + abs(delta[1]) + abs(delta[2]);
}

// Local wrapper for the SetPos and GetExtraDataCreate pair in the coarse search.
static inline unsigned short ReserveAt(ZPFOctreeIterator_packed& it, const unsigned short* pos,
                                       const int& level, int component)
{
    it.GetIndexAt(pos, level);
    return it.GetExtraDataCreate() + component - 1;
}

// SLUS stores g_bUseLooseOctree_packed in a word. Windows tests one byte.
bool g_bUseLooseOctree_packed;

unsigned short ZPFOctree_packed::FindPathCoarse(unsigned short* start, unsigned short* end,
    int level, int mode, CHelpers*)
{
    ZPFOctreeIterator_packed it(this);
    unsigned short from[3], to[3];
    vcpy(from, start);
    vcpy(to, end);
    int fromComponent = GetComponent(from, level);
    int toComponent = GetComponent(to, level);
    Quantify(from, level);
    Quantify(to, level);
    if (!fromComponent || !toComponent)
        return 1;
    unsigned short index = ReserveAt(it, from, level, fromComponent);
    if (!index)
        return SearchFull;

    SPFAStarData_packed* entry = &m_data.entries[index];
    // The distance field is cleared before the two input positions are read.
    entry->distance = 0;
    int distance = ManhattanDistance(start, end);
    entry->distance = (float)distance;
    entry->next = 0;
    entry->previous = 0;
    vcpy(entry->pos, it.GetPos());
    entry->index = it.GetIndex();
    entry->component = fromComponent;
    while (index)
    {
        if (entry->pos[0] == to[0] && entry->pos[1] == to[1] && entry->pos[2] == to[2]
            && entry->component == toComponent)
            break;

        if (mode != RefineSearch || isInCoarserPath(entry->pos, entry->index, level))
        {
#define VISIT_COARSE(direction) \
            it.RestorePosition(entry->pos, entry->index); \
            if (VisitNeighborFloodFillCoarse(index, level, &it, direction, to) == SearchFull) \
                return SearchFull
            VISIT_COARSE(PF_POSITIVE_X);
            VISIT_COARSE(PF_NEGATIVE_X);
            VISIT_COARSE(PF_POSITIVE_Y);
            VISIT_COARSE(PF_NEGATIVE_Y);
            VISIT_COARSE(PF_POSITIVE_Z);
            VISIT_COARSE(PF_NEGATIVE_Z);
            VISIT_COARSE(PF_SPECIAL);
#undef VISIT_COARSE
        }
        index = entry->next;
        entry->next = 0;
        entry = &m_data.entries[index];
        entry->previous = 0;
    }
    // Mark the parent chain for the next, finer search.
    if (mode == InitialSearch || mode == RefineSearch)
    {
        while (index)
        {
            entry = &m_data.entries[index];
            index = ConvParent(entry->parent, entry->flags);
            bool leaf = level == m_levels - 1;
            short delta[3] = { 0, 0, 0 };
            if (!g_bUseLooseOctree_packed && leaf)
                m_leaves[entry->index].componentBase = CoarsePath;
            else
            {
                for (delta[2] = -1; delta[2] < 2; ++delta[2])
                for (delta[1] = -1; delta[1] < 2; ++delta[1])
                for (delta[0] = -1; delta[0] < 2; ++delta[0])
                {
                    it.RestorePosition(entry->pos, entry->index);
                    unsigned short next = it.Move(delta);
                    if (next)
                    {
                        if (leaf)
                            m_leaves[next].componentBase = CoarsePath;
                        else
                            m_nodes[next].componentBase = CoarsePath;
                    }
                }
            }
        }
    }
    return 1;
}

unsigned short ZPFOctree_packed::FindPath(unsigned short* start, unsigned short* end,
    int mode, CFindPathTwoContext_packed* ctx, CHelpers*)
{
    ctx->Begin();
    unsigned short* from = ctx->m_start;
    ZPFOctreeIterator_packed& it = ctx->m_iterator;

    if (ctx->BeginTimeSlice())
    {
        m_parentCount = 1;
        it.Init(this);
        vcpy(from, start);
        vcpy(ctx->m_end, end);
        ctx->SeekStart(this);
        if (ctx->Yield())
            return 0;
    }

    if (ctx->BeginTimeSlice())
    {
        int startIndex = it.GetExtraDataCreate();
        ctx->m_index = startIndex;
        if (!ctx->m_index)
        {
            ctx->Abort();
            return SearchFull;
        }
        if (ctx->Yield())
            return 0;
    }

    if (ctx->BeginTimeSlice())
    {
        ctx->m_entry = &m_data.entries[ctx->m_index];
        ctx->m_entry->distance = (float)ManhattanDistance(start, end);
        ctx->m_entry->parent = 0;
        ctx->m_entry->next = 0;
        ctx->m_entry->previous = 0;
        ctx->m_entry->index = it.GetIndex();
        vcpy(ctx->m_entry->pos, it.GetPos());
        if (ctx->Yield())
            return 0;
    }

    if (ctx->BeginTimeSlice())
    {
        unsigned short& maxIndex = ctx->m_maxIndex;
        maxIndex = 0;
        while (ctx->m_index)
        {
            if (ctx->m_index > maxIndex)
                maxIndex = ctx->m_index;
            if (ctx->m_entry->pos[0] == ctx->m_end[0] &&
                ctx->m_entry->pos[1] == ctx->m_end[1] &&
                ctx->m_entry->pos[2] == ctx->m_end[2])
                break;
            if (mode != RefineSearch || isInCoarserPath(ctx->m_entry->pos, ctx->m_entry->index, m_levels))
            {
                short delta[3];
                int status;
                // The four directions are expanded in this order on both
                // platforms. Each failed side tries above, then below.
#define RESTORE_CELL() ctx->Restore(it)
#define VISIT_CELL(direction) VisitNeighbor(ctx->m_index, &it, direction, 1.0f, ctx->m_end)
#define VISIT_SIDE(direction, x, y) \
                RESTORE_CELL(); \
                status = VISIT_CELL(direction); \
                if (status == SearchFull) goto full; \
                RESTORE_CELL(); \
                if (!status) \
                { \
                    delta[0] = x; delta[1] = y; delta[2] = 1; \
                    it.Move(delta); \
                    status = VISIT_CELL(PF_CURRENT); \
                    if (status == SearchFull) goto full; \
                    RESTORE_CELL(); \
                    if (!status) \
                    { \
                        delta[0] = x; delta[1] = y; delta[2] = -1; \
                        it.Move(delta); \
                        if (VISIT_CELL(PF_CURRENT) == SearchFull) goto full; \
                    } \
                }
                VISIT_SIDE(PF_POSITIVE_Y, 0, 1)
                VISIT_SIDE(PF_NEGATIVE_Y, 0, -1)
                VISIT_SIDE(PF_POSITIVE_X, 1, 0)
                VISIT_SIDE(PF_NEGATIVE_X, -1, 0)
                RESTORE_CELL();
                if (VISIT_CELL(PF_SPECIAL) == SearchFull)
                {
full:
                    ctx->Abort();
                    return SearchFull;
                }
#undef VISIT_SIDE
#undef VISIT_CELL
#undef RESTORE_CELL
            }
            unsigned short& index = ctx->m_index;
            int next = ctx->m_entry->next;
            index = next;
            ctx->m_entry->next = 0;
            ctx->m_entry = &m_data.entries[index];
            ctx->m_entry->previous = 0;
            // Resume this same search step after yielding inside the loop.
            --ctx->m_step;
            if (ctx->Yield())
                return 0;
        }
        if (ctx->Yield())
            return 0;
    }

    if (ctx->BeginTimeSlice())
    {
        StraightenPath(ctx->m_index);
        if (ctx->Yield())
            return 0;
    }

    // Both targets still walk the parent chain and convert each segment
    // to world space. No draw call survives in this Windows build.
    {
        unsigned short result = ctx->m_index;
        bool first = true;
        unsigned short previous[3];
        while (ctx->m_index)
        {
            ctx->m_entry = &m_data.entries[ctx->m_index];
            unsigned short current[3];
            vcpy(current, ctx->m_entry->pos);
            ctx->m_index = ConvParent(ctx->m_entry->parent, ctx->m_entry->flags);
            if (first)
            {
                first = false;
                float local[3], global[3];
                local[0] = current[0] + 0.5f;
                local[1] = current[1] + 0.5f;
                local[2] = current[2] + 0.5f;
                GetGlobalCoords(global, local);
                global[1] += 150.0f;
            }
            else
            {
                float a[3], b[3], x[3], y[3];
                a[0] = current[0] + 0.5f;
                a[1] = current[1] + 0.5f;
                a[2] = current[2] + 0.5f;
                b[0] = previous[0] + 0.5f;
                b[1] = previous[1] + 0.5f;
                b[2] = previous[2] + 0.5f;
                GetGlobalCoords(y, b);
                GetGlobalCoords(x, a);
                y[1] += 150.0f;
                x[1] += 150.0f;
                if (!ctx->m_index)
                    y[1] = x[1] - 150.0f;
            }
            vcpy(previous, current);
        }
        ctx->End();
        return result;
    }
}

unsigned short ZPFOctree_packed::ConvParent(unsigned short index, unsigned char flags)
{
    if (!(flags & SPFAStarData_packed::IndirectParent))
        return index;
    return m_parents[index].index;
}

void ZPFOctree_packed::AddPoint(CChkPntLst* list, int& count, float& length,
                               float* previous, float* point, int, CHelpers*, unsigned short index)
{
    if (count)
        length += vdist(previous, point);
    vcpy(previous, point);
    list->m_vertices[count].length = length;
    list->m_flags[count] = 0;
    list->m_indices[count] = index;
    vcpy(list->m_vertices[count].pos, point);
    ++count;
}

static inline unsigned short ParentComponent(const ZPFOctree_packed* tree,
    unsigned short index, unsigned short component)
{
    const SPFComponentData_packed* data = &tree->m_components[index];
    return tree->m_parentComponents[data->parentOffset + component - 1];
}

int ZPFOctree_packed::GetComponent(unsigned short* pos, int level)
{
    ZPFOctreeIterator_packed it(this);
    unsigned short component = it.SetPosGetElementSuperComponent(pos);
    int depth = m_levels - level;
    if (depth >= 2)
    {
        PackedLeaf* leaf = &m_leaves[it.GetIndexAt(pos, LeafLevel())];
        component = ParentComponent(this, leaf->component, component);
    }
    for (int i = 2; i < depth; ++i)
    {
        it.SetPos(pos, m_levels - i);
        PackedNode* node = &m_nodes[it.GetIndex()];
        component = ParentComponent(this, node->component, component);
    }
    return component;
}

void ZPFOctree_packed::Quantify(unsigned short* pos, int level)
{
    int size[3];
    GetLevelBlockSize(size, level);
    pos[0] = pos[0] / size[0] * size[0];
    pos[1] = pos[1] / size[1] * size[1];
    pos[2] = pos[2] / size[2] * size[2];
}

bool ZPFOctree_packed::isInCoarserPath(unsigned short*, unsigned short index, int level)
{
    unsigned short extra;
    if (level == m_levels)
        extra = m_leaves[index].componentBase;
    else if (level == LeafLevel())
        extra = m_nodes[m_leaves[index].parent].componentBase;
    else
        extra = m_nodes[m_nodes[index].parent].componentBase;
    return extra == CoarsePath;
}

unsigned short ZPFOctree_packed::VisitNeighborFloodFillCoarse(unsigned short parent, int level,
    ZPFOctreeIterator_packed* it, PFDirection direction, const unsigned short* goal)
{
    if (direction == PF_SPECIAL)
        return VisitNeighborSpecialFloodFillCoarse(parent, level, it, goal);

    SPFAStarData_packed* entry = &m_data.entries[parent];
    unsigned short pos[3];
    vcpy(pos, entry->pos);
    bool leaf = level == LeafLevel();
    SPFComponentData_packed* from;
    if (leaf)
        from = &m_components[m_leaves[entry->index].component];
    else
        from = &m_components[m_nodes[entry->index].component];

    if (!it->Move(direction))
        return 0;
    const SPFAreaInfo_packed* area = it->GetArea();
    if (!area->index)
        return 0;

    SPFComponentData_packed* to;
    if (leaf)
        to = &m_components[m_leaves[area->index].component];
    else
        to = &m_components[m_nodes[area->index].component];
    vcpy(pos, area->origin);
    unsigned short first;
    if (!it->TryReserveComponents(first))
        return SearchFull;

    int fromCount = from->count;
    int toCount = to->count;
    bool forward = true;
    float cost = 1.0f;
    // Only the six axis directions have defined offsets.
    int offset;
    switch (direction)
    {
    case PF_POSITIVE_Y:
        offset = from->YBitOffset();
        break;
    case PF_POSITIVE_Z:
        offset = from->ZBitOffset();
        cost = 0.125f;
        break;
    case PF_NEGATIVE_X:
        forward = false;
        // Fall through. Both X directions start at the first bit.
    case PF_POSITIVE_X:
        offset = 0;
        break;
    case PF_NEGATIVE_Y:
        forward = false;
        offset = to->YBitOffset();
        break;
    case PF_NEGATIVE_Z:
        forward = false;
        offset = to->ZBitOffset();
        cost = 0.125f;
        break;
    default:
        ModuleDebugBreak();
    }
    return VisitNeighborFloodFillCoarseSplit(area, parent, goal, direction, cost, pos, first,
                                              to, from, entry, fromCount, toCount, forward, offset);
}

static inline bool TestConnection(const int* words, int bit)
{
    return (words[bit >> 5] & (1u << (bit & 31))) != 0;
}

// Visitor labels are one-based. Both special visitors test the final
// index for zero after this adjustment, even when the reservation fails.
static inline unsigned short ComponentIndex(unsigned short first, int label)
{
    return first + label - 1;
}

static inline bool ComponentsConnected(const int* words, const SPFComponentData_packed* data,
    int source, int dest, int count, int offset)
{
    int bit = (dest - 1) * count + source + offset - 1;
    return TestConnection(words + data->bitOffset, bit);
}

static inline void CoarseDistances(const unsigned short* goal, const unsigned short* pos,
    const SPFAStarData_packed* entry, float& newDist, float& oldDist, float& cost)
{
    if (g_bEnableRealAStar_packed && goal)
    {
        unsigned short a[3], b[3];
        vcpy(a, pos);
        vcpy(b, entry->pos);
        newDist = (float)ManhattanDistance(goal, a);
        oldDist = (float)ManhattanDistance(goal, b);
        cost = (float)ManhattanDistance(b, a);
    }
}

unsigned short ZPFOctree_packed::VisitNeighborFloodFillCoarseSplit(const SPFAreaInfo_packed* area,
    unsigned short parent, const unsigned short* goal, PFDirection direction, float cost,
    const unsigned short* pos, unsigned short first, const SPFComponentData_packed* to,
    const SPFComponentData_packed* from, const SPFAStarData_packed* entry,
    int fromCount, int toCount, bool forward, int offset)
{
    for (int i = 1; i < toCount + 1; ++i)
    {
        bool connected;
        if (forward)
            connected = ComponentsConnected(m_connectionWords, from, entry->component, i, fromCount, offset);
        else
            connected = ComponentsConnected(m_connectionWords, to, i, entry->component, toCount, offset);
        if (!connected)
            continue;

        unsigned short index = ComponentIndex(first, i);
        SPFAStarData_packed* next = &m_data.entries[index];
        float newDist = 0.0f;
        float oldDist = 0.0f;
        // Windows resets the incoming cost for each connected component.
        cost = 1.0f;
        CoarseDistances(goal, pos, entry, newDist, oldDist, cost);
        float distance = entry->distance + cost + newDist - oldDist + 0.0001f;
        if (distance + 0.1f < next->distance)
        {
            next->distance = distance;
            next->parent = parent;
            next->flags &= ~SPFAStarData_packed::IndirectParent;
            vcpy(next->pos, pos);
            next->component = (unsigned char)i;
            next->index = area->index;
            AddToPrioQueue(parent, index);
        }
    }
    return 1;
}

unsigned short ZPFOctree_packed::VisitNeighbor(unsigned short parent, ZPFOctreeIterator_packed* it,
                                              PFDirection direction, float, const unsigned short* goal)
{
    if (direction == PF_SPECIAL)
        return VisitNeighborSpecialThin(parent, goal);
    if (!it->Move(direction))
        return 0;

    unsigned short index = it->GetExtraDataCreate();
    if (!index)
        return SearchFull;

    SPFAStarData_packed* entry = &m_data.entries[index];
    float distance = m_data.entries[parent].distance + 1.0001f;
    if (distance + 0.1f < entry->distance)
    {
        entry->distance = distance;
        entry->parent = parent;
        entry->flags &= ~SPFAStarData_packed::IndirectParent;
        entry->index = it->GetIndex();
        vcpy(entry->pos, it->GetOrigin());
        AddToPrioQueue(parent, index);
    }
    return 1;
}

static inline SPFAStarData_packed* AdvanceParent(SPFAStarData_packed* entries, unsigned short& parent,
                                               unsigned char& flags, int stride)
{
    SPFAStarData_packed* candidate = &entries[parent];
    for (int i = 0; i < stride; ++i)
    {
        parent = candidate->parent;
        flags = candidate->flags;
        if (parent <= 0 || (flags & SPFAStarData_packed::IndirectParent))
            break;
        candidate = &entries[parent];
    }
    return candidate;
}

static inline bool CanStraighten(unsigned char currentFlags, unsigned char flags)
{
    return !(currentFlags & SPFAStarData_packed::IndirectParent)
        && !(flags & SPFAStarData_packed::IndirectParent);
}

void ZPFOctree_packed::StraightenPath(unsigned short index)
{
    unsigned short current = index;
    unsigned char currentFlags = 0;
    while (current)
    {
        SPFAStarData_packed* point = &m_data.entries[ConvParent(current, currentFlags)];
        unsigned short parent = point->parent;
        unsigned char flags = point->flags;
        if (!parent)
            break;

        // Double the number of links until the shortcut fails.
        int stride = 1;
        unsigned short best = parent;
        unsigned char bestFlags = flags;
        while (parent > 0 && current > 0 && CanStraighten(currentFlags, flags))
        {
            SPFAStarData_packed* candidate = AdvanceParent(m_data.entries, parent, flags, stride);
            if ((flags & SPFAStarData_packed::IndirectParent) || parent <= 0 || !CheckLine(candidate, point, 0))
                break;
            best = parent;
            bestFlags = flags;
            stride *= 2;
        }

        // Refine from the last successful link without crossing a flagged parent.
        parent = best;
        flags = bestFlags;
        if (parent > 0 && current > 0 && CanStraighten(currentFlags, flags))
        {
            while (stride > 1)
            {
                stride /= 2;
                SPFAStarData_packed* candidate = AdvanceParent(m_data.entries, parent, flags, stride);
                if (parent > 0 && !(flags & SPFAStarData_packed::IndirectParent) && CheckLine(candidate, point, 0))
                {
                    best = parent;
                    bestFlags = flags;
                }
                else
                {
                    parent = best;
                    flags = bestFlags;
                }
            }
        }
        if (CanStraighten(currentFlags, flags))
            point->parent = best;
        current = point->parent;
        currentFlags = point->flags;
    }
}

static inline unsigned short CellComponent(ZPFOctree_packed* tree, const PackedLeaf* leaf,
    const unsigned short* pos, int bits)
{
    unsigned short cell = PackedLeaf::CellIndex(pos);
    return (unsigned short)tree->GetBitArrayData2(tree->m_cellComponentBits + leaf->bitOffset, cell, bits);
}

unsigned short ZPFOctreeIterator_packed::SetPosGetElementSuperComponent(unsigned short* pos)
{
    if (!SetPos(pos, m_tree->LeafLevel()))
        return 0;

    PackedLeaf* leaf = &m_tree->m_leaves[m_area.index];
    int count = NumActiveBits_packed(m_tree->m_components[leaf->component].count);
    return CellComponent(m_tree, leaf, pos, count);
}

void ZPFOctree_packed::GetLevelBlockSize(int* size, int level)
{
    PackedBlockSize(size, m_levels - level);
}

unsigned short ZPFOctree_packed::VisitNeighborSpecialFloodFillCoarse(unsigned short parent, int level,
    ZPFOctreeIterator_packed* it, const unsigned short* goal)
{
    SPFAStarData_packed* entry = &m_data.entries[parent];
    const unsigned short* source;
    if (level == LeafLevel())
        source = &m_leaves[entry->index].component;
    else
        source = &m_nodes[entry->index].component;
    unsigned short component = *source;
    unsigned short first = m_components[component].firstConnection;
    unsigned char count = m_connectionCounts[component];
    if (!count)
        return 1;
    for (int i = 0; i < count; ++i)
    {
        PackedConnection* connection = &m_connections[first + i];
        if (connection->fromComponent != entry->component)
            continue;
        int size[3];
        GetLevelBlockSize(size, level);
        unsigned short pos[3];
        short delta[3];
        vcpy(pos, entry->pos);
        vcpy(delta, connection->delta);
        pos[0] += size[0] * delta[0];
        pos[1] += size[1] * delta[1];
        pos[2] += size[2] * delta[2];
        int target = connection->component;
        ZPFOctreeIterator_packed moved = *it;
        unsigned short area = moved.Move(delta);
        if (!area)
            continue;
        unsigned short index = ComponentIndex(moved.GetExtraDataCreate(), target);
        if (!index)
            return SearchFull;

        SPFAStarData_packed* next = &m_data.entries[index];
        float newDist = 0.0f;
        float oldDist = 0.0f;
        float cost = 1.0f;
        CoarseDistances(goal, pos, entry, newDist, oldDist, cost);
        // The Windows special-connection path adds the heuristic before the step cost.
        float distance = (entry->distance + newDist);
        distance = (distance + cost);
        distance = distance - oldDist + 0.0001f;
        if (distance + 0.1f < next->distance)
        {
            next->distance = distance;
            next->parent = parent;
            pos[0] &= ~(PackedLeaf::Width - 1);
            pos[1] &= ~(PackedLeaf::Width - 1);
            next->flags &= ~SPFAStarData_packed::IndirectParent;
            vcpy(next->pos, pos);
            next->component = (unsigned char)target;
            next->index = area;
            AddToPrioQueue(parent, index);
        }
    }
    return 1;
}

void ZPFOctree_packed::AddToPrioQueue(unsigned short head, unsigned short index)
{
    SPFAStarData_packed* entry = &m_data.entries[index];
    if (entry->previous)
    {
        // A shorter distance can only move an existing entry toward the head.
        m_data.entries[entry->previous].next = entry->next;
        if (entry->next)
            m_data.entries[entry->next].previous = entry->previous;

        unsigned short prev = entry->previous;
        while (prev)
        {
            SPFAStarData_packed* p = &m_data.entries[prev];
            if (entry->distance >= p->distance)
            {
                entry->previous = prev;
                entry->next = p->next;
                m_data.entries[p->next].previous = index;
                p->next = index;
                return;
            }
            prev = p->previous;
        }
    }
    else
    {
        SPFAStarData_packed* p = &m_data.entries[head];
        SPFAStarData_packed* next;
        while (p->next)
        {
            next = &m_data.entries[p->next];
            if (entry->distance <= next->distance)
                break;
            head = p->next;
            p = &m_data.entries[head];
        }
        entry->previous = head;
        entry->next = p->next;
        if (p->next)
            next->previous = index;
        p->next = index;
    }
}

unsigned short ZPFOctree_packed::VisitNeighborSpecialThin(unsigned short parent, const unsigned short*)
{
    SPFAStarData_packed* entry = &m_data.entries[parent];
    PackedLeaf* leaf = &m_leaves[entry->index];
    SPFComponentData_packed* data = &m_components[leaf->component];
    int bits = NumActiveBits_packed(data->count);
    unsigned short first = data->firstConnection;
    unsigned char count = m_connectionCounts[leaf->component];
    if (!count)
        return 1;
    for (int i = 0; i < count; ++i)
    {
        PackedConnection* connection = &m_connections[first + i];
        if (!connection->link)
            continue;
        unsigned short id = connection->link;
        int from = 0;
        int to = 1;
        if (connection->link < 0)
        {
            id = -id;
            from = 1;
            to = 0;
        }
        PackedLink* link = &m_links[id];
        unsigned short* start = link->endpoint[from];
        if (entry->pos[0] != start[0] || entry->pos[1] != start[1] || entry->pos[2] != start[2])
            continue;

        // SLUS reads the source cell here. VC6 eliminates the unused result.
        unsigned short currentComponent = CellComponent(this, leaf, entry->pos, bits);
        unsigned short* end = link->endpoint[to];
        unsigned short pos[3];
        vcpy(pos, end);
        ZPFOctreeIterator_packed it(this);
        unsigned short area = it.SetPos(pos, m_levels);
        if (!area)
            continue;
        unsigned short index = ComponentIndex(it.GetExtraDataCreate(), connection->component);
        if (!index)
            return SearchFull;

        SPFAStarData_packed* next = &m_data.entries[index];
        float distance = entry->distance + 1.0001f;
        if (distance + 0.1f < next->distance)
        {
            next->distance = distance;
            PackedParent* prev = &m_parents[m_parentCount];
            prev->index = parent;
            prev->extra = 0;
            if (m_hasExtra)
                prev->extra = m_extra[id * 2 + from];
            next->parent = m_parentCount;
            next->flags |= SPFAStarData_packed::IndirectParent;
            ++m_parentCount;
            next->index = area;
            next->component = connection->component;
            vcpy(next->pos, end);
            AddToPrioQueue(parent, index);
        }
    }
    return 1;
}

template<class T>
static inline void ReadPackedValue(char*& data, T& value)
{
    memcpy(&value, data, sizeof(T));
    data += sizeof(T);
}

template<class T>
static inline void ReadPackedArray(char*& data, int mode, unsigned short& count, T*& array)
{
    memcpy(&count, data, sizeof(count));
    data += sizeof(count);
    if (mode == 1)
        array = new T[count];
    memcpy(array, data, sizeof(T) * count);
    data += sizeof(T) * count;
}

int ZPFOctree_packed::SerializeData(char* buffer, int mode)
{
    // This Windows routine reads from the buffer in all modes.
    // Mode 1 also allocates the destination arrays.
    char* data = buffer;
    ReadPackedValue(data, m_bitCount);
    ReadPackedValue(data, m_wordsPerBlock);

    ReadPackedArray(data, mode, m_nodeCount, m_nodes);
    ReadPackedArray(data, mode, m_leafCount, m_leaves);

    ReadPackedValue(data, m_blockCount);
    if (mode == 1)
        m_leafBits = new int[m_blockCount * m_wordsPerBlock];
    memcpy(m_leafBits, data, sizeof(int) * m_blockCount * m_wordsPerBlock);
    data += sizeof(int) * m_blockCount * m_wordsPerBlock;

    ReadPackedArray(data, mode, m_connectionWordCount, m_connectionWords);
    ReadPackedArray(data, mode, m_connectionCount, m_connections);

    ReadPackedValue(data, m_linkCount);
    if (mode == 1)
        m_links = new PackedLink[m_linkCount];
    memcpy(m_links, data, sizeof(PackedLink) * m_linkCount);
    data += sizeof(PackedLink) * m_linkCount;
    if (m_hasExtra)
    {
        if (mode == 1)
            m_extra = new unsigned short[m_linkCount * 2];
        memcpy(m_extra, data, sizeof(unsigned short) * m_linkCount * 2);
        data += sizeof(unsigned short) * m_linkCount * 2;
    }

    ReadPackedArray(data, mode, m_cellComponentWordCount, m_cellComponentBits);

    ReadPackedValue(data, m_componentCount);
    if (mode == 1)
    {
        m_components = new SPFComponentData_packed[m_componentCount];
        m_connectionCounts = new unsigned char[m_componentCount];
    }
    memcpy(m_components, data, sizeof(SPFComponentData_packed) * m_componentCount);
    data += sizeof(SPFComponentData_packed) * m_componentCount;
    memcpy(m_connectionCounts, data, m_componentCount);
    data += m_componentCount;

    ReadPackedArray(data, mode, m_parentComponentCount, m_parentComponents);

    ReadPackedValue(data, m_leafDimensions);
    ReadPackedValue(data, m_dimensions);
    ReadPackedValue(data, m_min);
    ReadPackedValue(data, m_max);
    ReadPackedValue(data, m_cellSize);
    ReadPackedValue(data, m_levels);
    ReadPackedValue(data, m_coarseLevels);
    return data - buffer;
}

bool ZPFOctree_packed::CheckPosition(float* point)
{
    ZPFOctreeIterator_packed it(this);
    unsigned short local[3];
    float raised[3];
    raised[0] = point[0];
    raised[1] = point[1] + 30.0f;
    raised[2] = point[2];
    bool flag;
    if (!it.GetLocalProjPos2(local, raised, flag))
        return false;
    return true;
}

CFindPath3Context_packed::CFindPath3Context_packed(STimeSliceControl* control)
    : CContext(control), m_two(control)
{
    strcpy(m_name, "CFindPath3Context_packed");
}

CFindPathTwoContext_packed::CFindPathTwoContext_packed(STimeSliceControl* control)
    : CContext(control), m_iterator(0)
{
    strcpy(m_name, "CFindPathTwoContext_packed");
}

// FindPath calls the out-of-line specialization for its iterator positions.
template void __fastcall vcpy<unsigned short, unsigned short>(unsigned short*, const unsigned short*);
