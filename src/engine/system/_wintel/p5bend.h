#ifndef REH2_P5BEND_H
#define REH2_P5BEND_H

class CP5DLL;

extern int g_p5FingerChange[5];
extern bool g_p5Bent[5];
extern unsigned char g_p5Sensitivity[5];

extern void __fastcall P5InitBend(CP5DLL* glove, int index);
extern void __fastcall P5SetSensitivity(int finger, unsigned char value);
extern void __fastcall P5UpdateBend();

#endif
