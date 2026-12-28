#ifndef REH2_HOSTDEIF_H
#define REH2_HOSTDEIF_H

#include "engine/SDL_Shared/runtime_typelib.h"

class ZGEOM;

// Ten export accessors precede the deleting destructor. VC6 reverses the
// four setExportSymbol overloads relative to the order in the PS2 table.
class SdlHostDataExchange_t
{
public:
    virtual int getExportSymbolInt(const char*) = 0;
    virtual float getExportSymbolFloat(const char*) = 0;
    virtual char* getExportSymbolCharPtr(const char*) = 0;
    virtual void* getExportSymbolNifHandle(const istring&, const istring&) = 0;
    virtual void* getExportSymbolOpaqueNif(const char*, const istring&, OpaqueFactory_t*) = 0;
    virtual ZGEOM* getExportSymbolRef(const char*) = 0;
    virtual void setExportSymbol(const char*, int) = 0;
    virtual void setExportSymbol(const char*, float) = 0;
    virtual void setExportSymbol(const char*, const char*) = 0;
    virtual void setExportSymbol(const char*, void*, const char*) = 0;
    virtual ~SdlHostDataExchange_t() {}
};

#endif
