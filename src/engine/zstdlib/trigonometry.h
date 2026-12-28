#ifndef REH2_TRIGONOMETRY_H
#define REH2_TRIGONOMETRY_H

// Keep the intermediate casts. VC6 folds constant angles separately
// from the two multiplies used for a variable angle.
#define REH2_RADIANS(x) ((float)((float)(x) * (1.0f / 180.0f)) * 3.14159265f)
#define REH2_DEGREES(x) ((float)((float)((x) * 0.318309873f) * 180.0f))

float __stdcall fast_sin(float value);
float __stdcall fast_cos(float value);
float __stdcall RenderTan(float value);
float __stdcall RenderAtan(float value);

float __stdcall fast_sqr(float value);

#endif
