#ifndef REH2_REFTAB_RUN_H
#define REH2_REFTAB_RUN_H

#include "engine/zstdlib/reftab.h"

// A zero REF can be a live entry. Only _RunPtr signals exhaustion.
// Re-read the table at each virtual call because the owner may replace it.
#define REH2_FOR_EACH_REF(table, it, ref) \
    for (REF ref = ((table)->RunInitNxtRef(&(it)), (table)->RunNxtRef(&(it))); \
         (it)._RunPtr; ref = (table)->RunNxtRef(&(it)))

// The pointer overload uses a null pointer to mark the end of the run.
#define REH2_FOR_EACH_REF_PTR(table, it, ref) \
    for (REF* ref = ((table)->RunInitNxtRef(&(it)), (table)->RunNxtRefPtr(&(it))); \
         ref; ref = (table)->RunNxtRefPtr(&(it)))

#endif
