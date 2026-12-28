#ifndef REH2_SAVE_TABLES_H
#define REH2_SAVE_TABLES_H

// SSaveTables from six SLUS units, including type 2025 in FDR 1752.
// SetBufferNr and SetBufferRange take unsigned int on both platforms.
enum SSaveTables
{
    ST_VERSIONANDSCENENAME = 0,
    ST_INFOBLOCK = 1,
    ST_SYSIF = 2,
    ST_COMVALS = 3,
    ST_MESSAGES = 4,
    ST_DELETEDNONRUNTIMEGENGEOMS = 5,
    ST_NEWGEOMS = 6,
    ST_BASEGEOMS = 7,
    ST_EXTRAGEOMS = 8,
    ST_GEOMREFS = 9,
    ST_ATTACHTABLE = 10,
    ST_GEOMSDATAINFO = 11,
    ST_GEOMSDATA = 12,
    ST_EVENTSINFO = 13,
    ST_RESOURCEINFO = 14,
    ST_DELETEDNONRUNTIMEEVENTS = 15,
    ST_NEWRUNTIMEEVENTS = 16,
    ST_EVENTSDATA = 17,
    ST_SCRIPTS = 18,
    ST_RENDER = 19,
    ST_SOUNDDLL = 20
};

#endif
