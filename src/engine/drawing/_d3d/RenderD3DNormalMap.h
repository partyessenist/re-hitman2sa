#ifndef RENDER_D3D_NORMAL_MAP_H
#define RENDER_D3D_NORMAL_MAP_H
unsigned int __fastcall PixelBrightness(unsigned int color);
void __fastcall PixelGradient(int* dx, int* dy, unsigned int* alpha, unsigned int topLeft, unsigned int topRight, unsigned int bottomLeft, unsigned int bottomRight);
void __fastcall ConvertNormalPixels(void* destination, void* source, unsigned int width, unsigned int height, unsigned int format);
#endif
