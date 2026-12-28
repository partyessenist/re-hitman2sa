#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zbasegeom.h"
#include "hitman2/namedlist_inline.h"
#include "engine/camera/autoaim.h"

// The earlier Windows export names CTargetList. The source path remains provisional.
class CTargetList : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_TargetList_ClassInfo(
    "ZGEOM_TargetList", sizeof(CTargetList), 0, "TargetList", "ZGEOM",
    0, EventType::Init,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CTargetList>::AllocOne);

void CTargetList::Init(ZGEOM* geom, DBREAD& input)
{
    // The earlier parameter descriptor reads "enum Type={Enemy,Other};".
    enum Type { Enemy, Other };
    const char* name = static_cast<int>(input) == Enemy ? g_szTargetListEnemy : g_szTargetListOther;
    AddToNamedList(geom, name);
    Remove();
}
