#ifndef REH2_ENGINEDATADLL_H
#define REH2_ENGINEDATADLL_H

#include "engine/zstdlib/dllbase.h"

// The engine-data module has no additional fields. Its class name is provisional.
class CEngineDataObject : public ZDllBase
{
public:
    virtual bool CleanupBeforeCloseDown();
    virtual void Init();
    virtual void End();
};

#endif
