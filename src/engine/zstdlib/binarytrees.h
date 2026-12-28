#ifndef REH2_BINARYTREES_H
#define REH2_BINARYTREES_H

class STATICREFTAB;

// PS2 binarytrees.cpp, descriptor 1786. VC6 packs the color into one byte.
#pragma pack(push, 1)
struct SBinTreeNode
{
    SBinTreeNode* m_pParent;
    SBinTreeNode* m_pLeft;
    SBinTreeNode* m_pRight;
    int m_lKey;
    bool m_bColor;
};

struct SValNode : SBinTreeNode
{
    int m_lVal;
};

class ZBinTree
{
public:
    ZBinTree();
    virtual void Insert(SBinTreeNode* z);
    virtual SBinTreeNode* Delete(SBinTreeNode* z);
    virtual SBinTreeNode* Search(int k, SBinTreeNode* x = 0) const;
    virtual SBinTreeNode* SearchLargerOrSame(int k, SBinTreeNode* x = 0) const;
    virtual SBinTreeNode* Minimum(SBinTreeNode* x);
    virtual SBinTreeNode* Maximum(SBinTreeNode* x);
    virtual SBinTreeNode* Successor(SBinTreeNode* x);
    virtual long Depth(SBinTreeNode* x = 0);
    virtual void CheckLinks(SBinTreeNode* x = 0);
    virtual SBinTreeNode* Next(SBinTreeNode* pCurrent);
    SBinTreeNode* GetTopNode() { return m_pTopNode == NIL ? 0 : m_pTopNode; }

protected:
    // Inferred helpers shared by the two deletion paths.
    void ReplaceChild(SBinTreeNode*, SBinTreeNode*);
    void ReplaceValue(SBinTreeNode*, SBinTreeNode*);
    virtual void CopyData(SBinTreeNode* pDst, SBinTreeNode* pSrc);
    SBinTreeNode* m_pTopNode;
    SBinTreeNode* NIL;
};

class ZRBTree : public ZBinTree
{
public:
    ZRBTree();
    virtual void Insert(SBinTreeNode* x);
    virtual SBinTreeNode* Delete(SBinTreeNode* z);

    void LeftRotate(SBinTreeNode* x);
    void RightRotate(SBinTreeNode* y);
    void RBDeleteFixup(SBinTreeNode* x);
    SBinTreeNode m_NILT[1];
};

class ZValTree : public ZRBTree
{
public:
    explicit ZValTree(long lReftabSize);
    ~ZValTree();
    virtual SBinTreeNode* Delete(SBinTreeNode* z);
    virtual void InsertKey(int lKey, int lVal);
    virtual void DeleteKey(int lKey);
    virtual int GetKeyVal(int lKey) const;

protected:
    virtual void CopyData(SBinTreeNode* pDst, SBinTreeNode* pSrc);

    STATICREFTAB* m_pNodesList;
};
#pragma pack(pop)

#endif
