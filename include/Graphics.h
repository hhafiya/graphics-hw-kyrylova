#ifndef GRAPHICS_H
#define GRAPHICS_H
#include <d3d11.h>

extern IDXGISwapChain* swapChain;
extern ID3D11Device* dev;
extern ID3D11DeviceContext* deviceContext;
extern ID3D11RenderTargetView* backbuffer;

void InitD3D(HWND hWnd);
void RenderFrame();
void CleanD3D();

#endif //GRAPHICS_H
