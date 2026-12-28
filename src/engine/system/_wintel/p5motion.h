#ifndef REH2_P5MOTION_H
#define REH2_P5MOTION_H

class CP5DLL;

extern int g_p5Position[3];
extern float g_p5Delta[3];
extern float g_p5RotationDirection[3];
extern float g_p5Direction[3];
extern float g_p5YawAbs;
extern float g_p5PitchAbs;
extern float g_p5RollAbs;
extern float g_p5YawRel;
extern float g_p5PitchRel;
extern float g_p5RollRel;

extern void __fastcall P5InitMotion(CP5DLL* glove, int index);
extern void __fastcall P5SetAxis(int x, int y, int z);
extern void __fastcall P5SetBounds(int minX, int maxX, int minY, int maxY, int minZ, int maxZ);
extern void __fastcall P5UpdateMotion();

#endif
