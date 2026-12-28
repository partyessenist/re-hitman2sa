#include "classinfo.h"

ZROUTCLASSINFO::ZROUTCLASSINFO(const char* name, unsigned int size, const char*, const char* routName,
                               const char* geomName, int prio, unsigned int cases, EVENT method,
                               const char* resource, pAllocOneRout alloc)
    : ZNonResourceClassInfo(name, CIT_RoutClass, size, resource), m_szRoutName(routName), m_szGeomName(geomName),
      m_lPrio(prio), m_lRoutCases(cases), m_pDoEvent(method), m_pOneInstance(0),
      m_lInstanceCount(0), m_pAllocOne(alloc)
{
}
