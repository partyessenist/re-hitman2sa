#include "engine/classinfo.h"
#include "engine/geomsbase/zpathgroup.h"
#include "engine/geomsbase/geomrefs.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"

__declspec(dllexport) ZGEOMCLASSINFO ZPATHGROUP_ClassInfo("ZPATHGROUP", sizeof(ZPATHGROUP), "ZGROUP", ZPATHGROUP::TypeID, 0, 0,
    ZGEOMAllocator<ZPATHGROUP>::AllocOne);

ZPATHGROUP::ZPATHGROUP(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base)
{
    m_path = new REFTAB;
}

ZPATHGROUP::~ZPATHGROUP()
{
    DeleteGeomRefTable(m_path);
}

void ZPATHGROUP::ClassInit()
{
    Hide(true);
}

void ZPATHGROUP::CreatePath()
{
    int count = 0;
    bool first = true;
    V3 previous, current;
    const ZBaseGeom* node;
    for (node = m_pBaseGeom; node; RecurGetNext(&node))
    {
        if (node != m_pBaseGeom)
        {
            ++count;
            if (first)
            {
                OriginInRoot(previous, node);
                first = false;
            }
            else
            {
                OriginInRoot(current, node);
                vcpy(previous, current);
            }
        }
    }

    if (count == 1)
    {
        for (node = m_pBaseGeom; node; RecurGetNext(&node))
        {
            if (node != m_pBaseGeom)
            {
                M33 matrix;
                V3 position, size;
                node->GetRootTM(matrix, position);
                vset(size, 100, 0, 100);
                AddSphere(matrix, position, size, 0xc08080, CalcTotalName(false));
                break;
            }
        }
    }
}

void ZPATHGROUP::RemovePath()
{
    DeleteReferencedGeoms(m_path);
    m_path->Clear();
}
