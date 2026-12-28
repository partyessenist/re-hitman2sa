#ifndef REH2_STARTUP_MODULES_H
#define REH2_STARTUP_MODULES_H

// Windows startup owns the executable handle shared by registration and
// source lookup. The file and the three names remain provisional.
struct HINSTANCE__;
extern HINSTANCE__* g_moduleInstance;

void RegisterEngineModules();
void RegisterGameModules();
void InitializeProjectInterfaces();
void DestroyProjectInterfaces();

#endif
