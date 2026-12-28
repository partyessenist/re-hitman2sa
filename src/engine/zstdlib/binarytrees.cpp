#include "binarytrees.h"
#include "staticreftab.h"
#include "engine/system/module_new.h"
#include "engine/system/module_debug.h"

// The earlier Windows base constructor stores NIL before m_pTopNode.
// SLUS also places both base constructors before Insert in binarytrees.cpp.
inline ZBinTree::ZBinTree()
{
    m_pTopNode = NIL = 0;
}

void ZBinTree::Insert(SBinTreeNode* z)
{
    z->m_pLeft = NIL;
    z->m_pRight = NIL;
    z->m_pParent = NIL;
    SBinTreeNode* y = NIL;
    SBinTreeNode* x = m_pTopNode;
    while (x != NIL)
    {
        y = x;
        if (z->m_lKey < x->m_lKey)
            x = x->m_pLeft;
        else
            x = x->m_pRight;
    }
    z->m_pParent = y;
    if (y == NIL)
        m_pTopNode = z;
    else if (z->m_lKey < y->m_lKey)
        y->m_pLeft = z;
    else
        y->m_pRight = z;
}

inline void ZBinTree::ReplaceChild(SBinTreeNode* y, SBinTreeNode* x)
{
    if (y->m_pParent == NIL)
        m_pTopNode = x;
    else if (y == y->m_pParent->m_pLeft)
        y->m_pParent->m_pLeft = x;
    else
        y->m_pParent->m_pRight = x;
}

inline void ZBinTree::ReplaceValue(SBinTreeNode* z, SBinTreeNode* y)
{
    if (y != z)
    {
        z->m_lKey = y->m_lKey;
        CopyData(z, y);
    }
}

inline SBinTreeNode* ZBinTree::Delete(SBinTreeNode* z)
{
    SBinTreeNode* y;
    if (z->m_pLeft == NIL || z->m_pRight == NIL)
        y = z;
    else
        y = Successor(z);
    SBinTreeNode* x = y->m_pLeft != NIL ? y->m_pLeft : y->m_pRight;
    // The plain tree uses null leaves. The red-black variant updates
    // the sentinel parent even when there is no replacement child.
    if (x != NIL)
        x->m_pParent = y->m_pParent;
    ReplaceChild(y, x);
    ReplaceValue(z, y);
    return y == NIL ? 0 : y;
}

SBinTreeNode* ZBinTree::Search(int k, SBinTreeNode* x) const
{
    if (!x)
        x = m_pTopNode;
    while (x != NIL && k != x->m_lKey)
    {
        if (k < x->m_lKey)
            x = x->m_pLeft;
        else
            x = x->m_pRight;
    }
    return x == NIL ? 0 : x;
}

SBinTreeNode* ZBinTree::SearchLargerOrSame(int k, SBinTreeNode* x) const
{
    if (!x)
    {
        x = m_pTopNode;
        if (!x)
            return 0;
    }
    if (x->m_lKey > k)
    {
        if (x->m_pLeft)
        {
            SBinTreeNode* y = SearchLargerOrSame(k, x->m_pLeft);
            if (y && k <= y->m_lKey)
                return y;
        }
    }
    else if (x->m_lKey < k)
    {
        if (x->m_pRight)
        {
            SBinTreeNode* y = SearchLargerOrSame(k, x->m_pRight);
            if (y && k <= y->m_lKey)
                return y;
        }
        return 0;
    }
    return x == NIL ? 0 : x;
}

SBinTreeNode* ZBinTree::Minimum(SBinTreeNode* x)
{
    while (x->m_pLeft != NIL)
        x = x->m_pLeft;
    return x;
}

SBinTreeNode* ZBinTree::Maximum(SBinTreeNode* x)
{
    while (x->m_pRight != NIL)
        x = x->m_pRight;
    return x;
}

SBinTreeNode* ZBinTree::Successor(SBinTreeNode* x)
{
    if (x->m_pRight != NIL)
        return Minimum(x->m_pRight);
    SBinTreeNode* y = x->m_pParent;
    while (y != NIL && x == y->m_pRight)
    {
        x = y;
        y = y->m_pParent;
    }
    return y;
}

void ZBinTree::CopyData(SBinTreeNode* pDst, SBinTreeNode* pSrc)
{
}

long ZBinTree::Depth(SBinTreeNode* x)
{
    if (!x)
        x = m_pTopNode;
    long l1 = 1, l2 = 1;
    if (x->m_pLeft != NIL)
        l1 += Depth(x->m_pLeft);
    if (x->m_pRight != NIL)
        l2 += Depth(x->m_pRight);
    return l1 < l2 ? l2 : l1;
}

void ZBinTree::CheckLinks(SBinTreeNode* x)
{
    if (!x)
    {
        x = m_pTopNode;
        if (!x)
            ModuleDebugBreak();
    }
    if (x == NIL)
        return;
    if (x->m_pLeft != NIL)
    {
        if (x->m_pLeft->m_pParent != x)
            ModuleDebugBreak();
        CheckLinks(x->m_pLeft);
    }
    if (x->m_pRight != NIL)
    {
        if (x->m_pRight->m_pParent != x)
            ModuleDebugBreak();
        CheckLinks(x->m_pRight);
    }
}

SBinTreeNode* ZBinTree::Next(SBinTreeNode* pCurrent)
{
    if (pCurrent->m_pLeft != NIL)
        return pCurrent->m_pLeft;
    if (pCurrent->m_pRight != NIL)
        return pCurrent->m_pRight;
    while (pCurrent->m_pParent != NIL)
    {
        if (pCurrent->m_pParent->m_pRight != NIL && pCurrent->m_pParent->m_pRight != pCurrent)
            return pCurrent->m_pParent->m_pRight;
        pCurrent = pCurrent->m_pParent;
    }
    return 0;
}

ZRBTree::ZRBTree()
{
    // The sentinel is black and both children are null.
    m_NILT->m_bColor = false;
    m_NILT->m_lKey = 0;
    m_NILT->m_pLeft = 0;
    m_NILT->m_pRight = 0;
    m_NILT->m_pParent = 0;
    NIL = m_NILT;
    m_pTopNode = NIL;
}

inline void ZRBTree::LeftRotate(SBinTreeNode* x)
{
    SBinTreeNode* y = x->m_pRight;
    x->m_pRight = y->m_pLeft;
    if (y->m_pLeft != NIL)
        y->m_pLeft->m_pParent = x;
    y->m_pParent = x->m_pParent;
    if (x->m_pParent == NIL)
        m_pTopNode = y;
    else if (x == x->m_pParent->m_pLeft)
        x->m_pParent->m_pLeft = y;
    else
        x->m_pParent->m_pRight = y;
    y->m_pLeft = x;
    x->m_pParent = y;
}

inline void ZRBTree::RightRotate(SBinTreeNode* y)
{
    SBinTreeNode* x = y->m_pLeft;
    y->m_pLeft = x->m_pRight;
    if (x->m_pRight != NIL)
        x->m_pRight->m_pParent = y;
    x->m_pParent = y->m_pParent;
    if (y->m_pParent == NIL)
        m_pTopNode = x;
    else if (y == y->m_pParent->m_pRight)
        y->m_pParent->m_pRight = x;
    else
        y->m_pParent->m_pLeft = x;
    x->m_pRight = y;
    y->m_pParent = x;
}

void ZRBTree::Insert(SBinTreeNode* x)
{
    ZBinTree::Insert(x);
    x->m_bColor = true;
    while (x != m_pTopNode && x->m_pParent->m_bColor == true)
    {
        if (x->m_pParent == x->m_pParent->m_pParent->m_pLeft)
        {
            SBinTreeNode* y = x->m_pParent->m_pParent->m_pRight;
            if (y->m_bColor == true)
            {
                x->m_pParent->m_bColor = false;
                y->m_bColor = false;
                x->m_pParent->m_pParent->m_bColor = true;
                x = x->m_pParent->m_pParent;
            }
            else
            {
                if (x == x->m_pParent->m_pRight)
                {
                    x = x->m_pParent;
                    LeftRotate(x);
                }
                x->m_pParent->m_bColor = false;
                x->m_pParent->m_pParent->m_bColor = true;
                RightRotate(x->m_pParent->m_pParent);
            }
        }
        else
        {
            SBinTreeNode* y = x->m_pParent->m_pParent->m_pLeft;
            if (y->m_bColor == true)
            {
                x->m_pParent->m_bColor = false;
                y->m_bColor = false;
                x->m_pParent->m_pParent->m_bColor = true;
                x = x->m_pParent->m_pParent;
            }
            else
            {
                if (x == x->m_pParent->m_pLeft)
                {
                    x = x->m_pParent;
                    RightRotate(x);
                }
                x->m_pParent->m_bColor = false;
                x->m_pParent->m_pParent->m_bColor = true;
                LeftRotate(x->m_pParent->m_pParent);
            }
        }
    }
    m_pTopNode->m_bColor = false;
}

void ZRBTree::RBDeleteFixup(SBinTreeNode* x)
{
    while (x != m_pTopNode && !x->m_bColor)
    {
        if (x == x->m_pParent->m_pLeft)
        {
            SBinTreeNode* w = x->m_pParent->m_pRight;
            if (w->m_bColor == true)
            {
                w->m_bColor = false;
                x->m_pParent->m_bColor = true;
                LeftRotate(x->m_pParent);
                w = x->m_pParent->m_pRight;
            }
            if (!w->m_pLeft->m_bColor && !w->m_pRight->m_bColor)
            {
                w->m_bColor = true;
                x = x->m_pParent;
            }
            else
            {
                if (!w->m_pRight->m_bColor)
                {
                    w->m_pLeft->m_bColor = false;
                    w->m_bColor = true;
                    RightRotate(w);
                    w = x->m_pParent->m_pRight;
                }
                w->m_bColor = x->m_pParent->m_bColor;
                x->m_pParent->m_bColor = false;
                w->m_pRight->m_bColor = false;
                LeftRotate(x->m_pParent);
                x = m_pTopNode;
            }
        }
        else
        {
            SBinTreeNode* w = x->m_pParent->m_pLeft;
            if (w->m_bColor == true)
            {
                w->m_bColor = false;
                x->m_pParent->m_bColor = true;
                RightRotate(x->m_pParent);
                w = x->m_pParent->m_pLeft;
            }
            if (!w->m_pRight->m_bColor && !w->m_pLeft->m_bColor)
            {
                w->m_bColor = true;
                x = x->m_pParent;
            }
            else
            {
                if (!w->m_pLeft->m_bColor)
                {
                    w->m_pRight->m_bColor = false;
                    w->m_bColor = true;
                    LeftRotate(w);
                    w = x->m_pParent->m_pLeft;
                }
                w->m_bColor = x->m_pParent->m_bColor;
                x->m_pParent->m_bColor = false;
                w->m_pLeft->m_bColor = false;
                RightRotate(x->m_pParent);
                x = m_pTopNode;
            }
        }
    }
    x->m_bColor = false;
}

SBinTreeNode* ZRBTree::Delete(SBinTreeNode* z)
{
    SBinTreeNode* y;
    if (z->m_pLeft == NIL || z->m_pRight == NIL)
        y = z;
    else
        y = Successor(z);
    SBinTreeNode* x = y->m_pLeft != NIL ? y->m_pLeft : y->m_pRight;
    x->m_pParent = y->m_pParent;
    ReplaceChild(y, x);
    ReplaceValue(z, y);
    if (!y->m_bColor)
        RBDeleteFixup(x);
    return y == NIL ? 0 : y;
}

ZValTree::ZValTree(long lReftabSize)
{
    // The first word is the reference itself. The remaining 17 bytes
    // occupy five words of payload including the final partial word.
    m_pNodesList = new STATICREFTAB(lReftabSize, (sizeof(SValNode) - 1) / sizeof(REF));
}

ZValTree::~ZValTree()
{
    while (GetTopNode())
        Delete(m_pTopNode);
    delete m_pNodesList;
}

SBinTreeNode* ZValTree::Delete(SBinTreeNode* z)
{
    m_pNodesList->DelRefPtr(reinterpret_cast<REF*>(ZRBTree::Delete(z)));
    return 0;
}

void ZValTree::CopyData(SBinTreeNode* pDst, SBinTreeNode* pSrc)
{
    static_cast<SValNode*>(pDst)->m_lVal = static_cast<SValNode*>(pSrc)->m_lVal;
}

void ZValTree::InsertKey(int lKey, int lVal)
{
    SValNode* p = reinterpret_cast<SValNode*>(m_pNodesList->Add(0) - 1);
    p->m_lKey = lKey;
    p->m_lVal = lVal;
    Insert(p);
}

void ZValTree::DeleteKey(int lKey)
{
    SBinTreeNode* p = Search(lKey);
    if (p)
        ZValTree::Delete(p);
}

int ZValTree::GetKeyVal(int lKey) const
{
    SValNode* p = static_cast<SValNode*>(Search(lKey));
    return p ? p->m_lVal : 0;
}
