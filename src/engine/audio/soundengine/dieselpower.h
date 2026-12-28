#ifndef REH2_DIESELPOWER_H
#define REH2_DIESELPOWER_H

class CDieselVoiceHandle;
class CDieselListenerHandle;

// Provisional names for the Level One DLL's Windows interface.
class CDieselPowerEngine
{
public:
    virtual void Slot00();
    virtual void Slot04();
    virtual void Slot08();
    virtual void Slot0C();
    virtual void Slot10();
    virtual void Slot14();
    virtual void Slot18();
    virtual void Slot1C();
    virtual void Slot20();
    virtual void Slot24();
    virtual void Slot28();
    virtual void Slot2C();
    virtual void Slot30();
    virtual void Slot34();
    virtual CDieselVoiceHandle* CreateBuffer(unsigned int, unsigned int, unsigned int, unsigned int);
    virtual void Slot3C();
    virtual void Slot40();
    virtual void Slot44();
    virtual void Slot48();
    virtual CDieselVoiceHandle* Create3DBuffer(unsigned int, unsigned int, unsigned int, unsigned int);
    virtual void Slot50();
    virtual void Slot54();
    virtual CDieselListenerHandle* GetListener();
    virtual void Slot5C();
    virtual void Slot60(int);
    virtual void Slot64(int);
    virtual void Slot68();
    virtual void Slot6C();
    virtual void Slot70();
    virtual void Slot74();
    virtual void Slot78();
    virtual void Slot7C();
    virtual void Flush();
    virtual void Slot84();
    virtual void Slot88();
    virtual void Slot8C();
    virtual void Slot90();
    virtual void Slot94();
    virtual ~CDieselPowerEngine();
};

CDieselPowerEngine* __cdecl OpenDieselPower(int, int, int, float, void*, bool, int, int);
int __cdecl CloseDieselPower(CDieselPowerEngine*);
int __cdecl DieselStatus();
const char* __cdecl DieselMessage();

#endif
